# Usage: .\tests\run_unit_tests.ps1 [ctest options]
$ErrorActionPreference = 'Stop'
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vs) { throw 'Install Visual Studio C++ Build Tools.' }

Push-Location $PSScriptRoot
try {
    & "$vs\Common7\Tools\Launch-VsDevShell.ps1" -Arch amd64 -HostArch amd64 -SkipAutomaticLocation
    cmake --preset Unit_Tests
    if ($LASTEXITCODE) { exit $LASTEXITCODE }
    cmake --build --preset Unit_Tests --parallel
    if ($LASTEXITCODE) { exit $LASTEXITCODE }
    ctest --test-dir ../build/HostTests --output-on-failure --no-tests=error @args
    exit $LASTEXITCODE
} finally {
    Pop-Location
}
