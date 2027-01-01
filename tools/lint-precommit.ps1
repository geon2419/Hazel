$ErrorActionPreference = 'Stop'
& (Join-Path $PSScriptRoot 'lint.ps1') -Mode staged
exit $LASTEXITCODE
