# Usage: .\tests\run_sitl_sim.ps1 [scenario|all] [--live]
$ErrorActionPreference = 'Stop'
$source = Join-Path $PSScriptRoot 'sitl_sim'
$build = Join-Path $source 'build/native'

cmake -S $source -B $build -G 'Visual Studio 17 2022' -A x64
if ($LASTEXITCODE) { exit $LASTEXITCODE }
cmake --build $build --config Release --parallel
if ($LASTEXITCODE) { exit $LASTEXITCODE }

$dashboard = [uri](Join-Path $source 'index.html')
Write-Host "SITL dashboard: $($dashboard.AbsoluteUri)"
& "$build/Release/sitl.exe" @args
exit $LASTEXITCODE
