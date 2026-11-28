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
    $expected = @('A=44, B=930', 'A=107', 'A=163', 'A=182, B=27')
    $actual = Invoke-Uvm @('assemble', $encodingSource, $encodingBinary, '--test-fields')
    Assert-Text $actual $expected 'Instruction fields'
    Write-Host 'PASS: instruction fields'
}

Test-InstructionFields
