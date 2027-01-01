[CmdletBinding()]
param(
    [ValidateSet("format", "warnings", "all")]
    [string]$Mode = "format",

    [ValidateSet("advisory", "blocking")]
    [string]$Enforcement = "blocking",

    [switch]$Fix,

    [ValidateSet("x64", "ARM64")]
    [string]$Platform = "x64",

    [ValidateSet("Debug", "Release", "Both")]
    [string]$Configuration = "Both",

    [ValidateSet("Hazel.sln", "Hazel.slnx")]
    [string]$Solution
)

$target = Join-Path $PSScriptRoot "lint.ps1"
& $target @PSBoundParameters
exit $LASTEXITCODE
