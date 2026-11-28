$ErrorActionPreference = 'Stop'
$project = Split-Path -Parent $PSScriptRoot
& (Join-Path $project 'build.bat')
if ($LASTEXITCODE -ne 0) { throw 'Build failed.' }

$exe = Join-Path $project 'build/uvm.exe'
$build = Join-Path $project 'build'
$encodingSource = Join-Path $PSScriptRoot 'encoding.csv'
$encodingBinary = Join-Path $build 'encoding.bin'

function Invoke-Uvm([string[]]$Command) {
    $output = & $exe @Command
    if ($LASTEXITCODE -ne 0) { throw "uvm failed: $($Command -join ' ')" }
    return $output
}

function Assert-Text([string[]]$Actual, [string[]]$Expected, [string]$Label) {
    if (($Actual -join "`n") -cne ($Expected -join "`n")) {
        throw "$Label differs. Expected [$($Expected -join '; ')], got [$($Actual -join '; ')]."
    }
}

function Assert-UvmError([string[]]$Command, [string]$Message) {
    $ErrorActionPreference = 'Continue'
    $output = & $exe @Command 2>&1
    if ($LASTEXITCODE -ne 1 -or -not (($output -join [Environment]::NewLine).Contains($Message))) {
        throw "Expected error '$Message', got '$output'."
    }
}

function Test-Memory([string]$Fixture, [uint32]$First, [uint32[]]$Expected) {
    $name = [IO.Path]::GetFileNameWithoutExtension($Fixture)
    $source = Join-Path $PSScriptRoot $Fixture
    $binary = Join-Path $build "$name.bin"
    $dump = Join-Path $build "$name.xml"
    $last = [uint64]$First + $Expected.Length - 1
    $null = Invoke-Uvm @('assemble', $source, $binary)
    $null = Invoke-Uvm @('interpret', $binary, $dump, "$First", "$last")

    [xml]$document = [IO.File]::ReadAllText($dump)
    $cells = $document.SelectNodes('/memory/*')
    if ($cells.Count -ne $Expected.Length) { throw "Invalid XML dump size in $dump." }
    for ($index = 0; $index -lt $Expected.Length; $index++) {
        $address = [uint64]$First + $index
        $cell = $cells[$index]
        if ($cell.Name -cne 'cell' -or $cell.GetAttribute('address') -cne "$address") {
            throw "Expected XML cell for address $address in $dump."
        }
        Assert-Text $cell.InnerText $Expected[$index].ToString() "Memory at address $address"
    }
    Write-Host "PASS: $name ($First..$last)"
}

function Test-InstructionFields {
    $expected = @('A=44, B=930', 'A=107', 'A=163', 'A=182, B=27', 'Binary size: 7 bytes')
    $actual = Invoke-Uvm @('assemble', $encodingSource, $encodingBinary, '--test-fields')
    Assert-Text $actual $expected 'Instruction fields'
    Write-Host 'PASS: instruction fields'
}

function Test-MachineCode {
    $expected = @('0x2C, 0xA2, 0x03', '0x6B', '0xA3', '0xB6, 0x1B', 'Binary size: 7 bytes')
    $actual = Invoke-Uvm @('assemble', $encodingSource, $encodingBinary, '--test')
    Assert-Text $actual $expected 'Displayed machine code'
    $actualHex = [BitConverter]::ToString([IO.File]::ReadAllBytes($encodingBinary))
    Assert-Text $actualHex '2C-A2-03-6B-A3-B6-1B' 'Binary file'
    Assert-Text (Invoke-Uvm @('assemble', $encodingSource, $encodingBinary)) 'Binary size: 7 bytes' 'Normal mode'
    Write-Host 'PASS: machine code and file size'
}

function Test-MemoryCopy {
    Test-Memory 'copy.csv' 19 @(0, 7, 930, 2047, 0, 0, 0, 0, 0, 0, 0, 7, 930, 2047, 0)
}

function Test-ByteSwap {
    Test-Memory 'bswap.csv' 42 @(0, 2718105600, 930, 16777216, 0)
    Test-Memory 'bswap.csv' 16777343 @(4278648832)
    Test-Memory 'bswap.csv' 4294967295 @(0)
}

function Test-Vectors {
    Test-Memory 'vector-small.csv' 99 @(
        0, 0, 16777216, 33554432, 50331648, 67108864, 83886080, 100663296, 117440512, 134217728, 150994944, 0
    )
    Test-Memory 'vector-mixed.csv' 99 @(
        0, 4278190080, 65536, 16842752, 33619968, 4278255616, 131072, 16908288, 2718105600, 262144, 4278648832, 0
    )
    Test-Memory 'vector-patterns.csv' 99 @(
        0, 0, 0, 16777216, 4278648832, 16777216, 4278648832, 4278386688, 262144, 1426391040, 2852519936, 0
    )
}

function Test-InvalidInput {
    $source = Join-Path $build 'invalid.csv'
    $binary = Join-Path $build 'invalid.bin'
    $dump = Join-Path $build 'invalid-dump.xml'
    [IO.File]::WriteAllLines($source, [string[]]@('', 'push,2048'))
    Assert-UvmError @('assemble', $source, $binary) ':2: expected an integer in 0..2047'
    [IO.File]::WriteAllLines($source, [string[]]@('bswap,128'))
    Assert-UvmError @('assemble', $source, $binary) 'expected an integer in 0..127'
    [IO.File]::WriteAllLines($source, [string[]]@('load,1'))
    Assert-UvmError @('assemble', $source, $binary) 'load requires an empty operand'
    [IO.File]::WriteAllBytes($binary, [byte[]]@(0x2C, 0x01))
    Assert-UvmError @('interpret', $binary, $dump, '0', '1') 'at byte 0: truncated instruction'
    [IO.File]::WriteAllBytes($binary, [byte[]]@(0x2C, 0x00, 0x08))
    Assert-UvmError @('interpret', $binary, $dump, '0', '1') 'at byte 0: nonzero reserved bits'
    [IO.File]::WriteAllBytes($binary, [byte[]]@(0x2C, 0x00, 0x00, 0x00))
    Assert-UvmError @('interpret', $binary, $dump, '0', '1') 'at byte 3: unknown opcode 0'
    [IO.File]::WriteAllBytes($binary, [byte[]]@(0x6B))
    Assert-UvmError @('interpret', $binary, $dump, '0', '1') 'at byte 0: stack underflow'
    [IO.File]::WriteAllBytes($binary, [byte[]]@(0x2C, 0x01, 0x00, 0xB6, 0x00))
    Assert-UvmError @('interpret', $binary, $dump, '0', '1') 'at byte 3: stack underflow'
    [IO.File]::WriteAllBytes($binary, [byte[]]@(0xB6, 0x80))
    Assert-UvmError @('interpret', $binary, $dump, '0', '1') 'at byte 0: nonzero reserved bits'
    Assert-UvmError @('interpret', $binary, $dump, '1', '0') 'expected an increasing or single-address range'
    Assert-UvmError @('interpret', $binary, $dump, '0', '4294967296') 'invalid memory address'
    Write-Host 'PASS: invalid source, machine code, stack and dump range'
}

Test-InstructionFields
Test-MachineCode
Test-MemoryCopy
Test-ByteSwap
Test-Vectors
Test-InvalidInput
