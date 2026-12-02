$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path -Parent $PSScriptRoot
$dbcPath = Join-Path $PSScriptRoot 'BYU_Racing_CAN.dbc'
$outputPath = Join-Path $repoRoot 'app/can/generated'

python -m cantools generate_c_source `
    --database-name byu_racing_can `
    -o "$outputPath" "$dbcPath"

exit $LASTEXITCODE