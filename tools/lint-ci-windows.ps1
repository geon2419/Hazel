[CmdletBinding()]
param(
    [ValidateSet("format", "warnings", "all")]
    [string]$Mode = "format",

    [ValidateSet("advisory", "blocking")]
    [string]$Enforcement = "blocking",

    [switch]$Fix
)

$target = Join-Path $PSScriptRoot "lint.ps1"
& $target -Mode $Mode -Enforcement $Enforcement -Fix:$Fix
exit $LASTEXITCODE
