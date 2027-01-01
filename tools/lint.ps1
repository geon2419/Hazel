[CmdletBinding()]
param(
    [ValidateSet("format", "warnings", "all", "staged", "test")]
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

$ErrorActionPreference = "Stop"
$script:HasBlockingFailures = $false
$script:RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$script:FirstPartyWarningRegex = '(?i)(Hazel[\\/]+src|Hazel-Test[\\/]+src|Sandbox[\\/]+src)[\\/]'

function Write-Section {
    param([string]$Title)
    Write-Host ""
    Write-Host "== $Title =="
}

function Report-LintIssue {
    param([string]$Message)
    if ($Enforcement -eq "blocking") {
        Write-Host "[lint][error] $Message"
        $script:HasBlockingFailures = $true
    } else {
        Write-Warning $Message
    }
}

function Invoke-LintScript {
    param([string]$Script, [string[]]$Options = @())

    # Pass Git's byte streams directly to Bash, never through PowerShell text pipes.
    if ($env:OS -eq 'Windows_NT') {
        $gitExec = git --exec-path
        if ($LASTEXITCODE -ne 0) { throw "Git for Windows is required." }
        $candidate = Join-Path $gitExec '..\..\..\bin\bash.exe'
        if (!(Test-Path -LiteralPath $candidate -PathType Leaf)) { throw "Git Bash not found: $candidate" }
        $bash = (Resolve-Path -LiteralPath $candidate).Path
    } else {
        $bash = (Get-Command bash -CommandType Application).Source
    }
    & $bash --noprofile --norc "./tools/$Script" @Options
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

function Invoke-FormatLint {
    param([bool]$ApplyFixes)
    $option = if ($ApplyFixes) { '--fix' } else { '--check' }
    Invoke-LintScript -Script 'lint.sh' -Options @($option)
}

function Invoke-WarningsLint([string]$Config) {
    Write-Section "Warning lint: $Config | $Platform"

    $msbuildCommand = Get-Command msbuild -ErrorAction SilentlyContinue
    if (-not $msbuildCommand) {
        Report-LintIssue "msbuild not found on PATH."
        return
    }

    $name = $Solution
    if (!$name) {
        $available = @('Hazel.sln', 'Hazel.slnx' | Where-Object { Test-Path -LiteralPath $_ -PathType Leaf })
        if ($available.Count -ne 1) {
            Report-LintIssue "Generate one solution or specify -Solution Hazel.sln or Hazel.slnx."
            return
        }
        $name = $available[0]
    }
    $solutionPath = Join-Path $script:RepoRoot $name
    if (-not (Test-Path -Path $solutionPath)) {
        Report-LintIssue "Solution file not found: $solutionPath"
        return
    }

    $logPath = Join-Path ([System.IO.Path]::GetTempPath()) ("hazel-lint-msbuild-{0}.log" -f [Guid]::NewGuid().ToString("N"))
    Write-Host "[lint] msbuild log: $logPath"

    $buildArgs = @(
        $solutionPath,
        "/m",
        "/t:Build",
        "/p:Configuration=$Config",
        "/p:Platform=$Platform",
        "/nologo",
        "/verbosity:minimal"
    )

    & $msbuildCommand.Source @buildArgs *> $logPath
    $buildExitCode = $LASTEXITCODE

    $buildOutput = @()
    if (Test-Path -Path $logPath) {
        $buildOutput = @(Get-Content -Path $logPath)
    }

    $firstPartyWarnings = @(
        $buildOutput |
        Where-Object { $_ -match '(?i)\bwarning\b' -and $_ -match $script:FirstPartyWarningRegex } |
        Select-Object -Unique
    )

    if ($firstPartyWarnings.Count -gt 0) {
        Report-LintIssue "First-party compiler warnings detected: $($firstPartyWarnings.Count)"
        $firstPartyWarnings | ForEach-Object { Write-Host "  - $_" }
    } else {
        Write-Host "[lint] No first-party compiler warnings found."
    }

    if ($buildExitCode -ne 0) {
        $buildOutput | Select-Object -Last 20 | ForEach-Object { Write-Host $_ }
        Report-LintIssue "msbuild exited with code $buildExitCode. Inspect log: $logPath"
    }
}

Write-Section "Hazel lint"
Write-Host "[lint] mode: $Mode"
Write-Host "[lint] enforcement: $Enforcement"
Write-Host "[lint] fix: $Fix"

if ($Fix -and $Mode -eq "warnings") {
    Write-Warning "-Fix has no effect in warnings mode."
}

Push-Location $script:RepoRoot
try {
    switch ($Mode) {
        "staged" {
            Invoke-LintScript -Script 'lint-precommit.sh'
        }
        "test" {
            Invoke-LintScript -Script 'test-lint.sh'
        }
        "format" {
            Invoke-FormatLint -ApplyFixes:$Fix
        }
        { $_ -in 'warnings', 'all' } {
            if ($Mode -eq 'all') { Invoke-FormatLint -ApplyFixes:$Fix }
            $configs = if ($Configuration -eq 'Both') { 'Debug', 'Release' } else { $Configuration }
            foreach ($config in $configs) { Invoke-WarningsLint $config }
        }
    }
}
finally {
    Pop-Location
}

if ($script:HasBlockingFailures) {
    Write-Host ""
    Write-Host "[lint] Completed with blocking failures."
    exit 1
}

Write-Host ""
Write-Host "[lint] Completed."
exit 0
