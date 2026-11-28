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

Test-InstructionFields
Test-MachineCode
