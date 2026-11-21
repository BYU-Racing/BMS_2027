param(
    [Alias('fw')]
    [ValidateSet('blinky', 'bms', 'peripheral_test')]
    [string]$Firmware = 'blinky',

    [Alias('b')]
    [ValidateSet('master', 'nucleo', 'nucleo_g474re')]
    [string]$Board = 'master',

    [ValidateSet('Debug', 'Release')]
    [string]$Configuration = 'Debug'
)

$ErrorActionPreference = 'Stop'

if ($Board -eq 'nucleo') {
    $Board = 'nucleo_g474re'
}

$buildDir = Join-Path $PSScriptRoot `
    "build/$Board/$Firmware/$Configuration"

# Reuse the existing Debug/Release preset for generator and toolchain.
cmake --preset $Configuration `
    -S "$PSScriptRoot" `
    -B "$buildDir" `
    "-DFIRMWARE=$Firmware" `
    "-DBOARD=$Board"

if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

cmake --build "$buildDir" --parallel
exit $LASTEXITCODE