$ErrorActionPreference = 'Stop'
& (Join-Path $PSScriptRoot 'lint.ps1') -Mode test
exit $LASTEXITCODE
