[CmdletBinding()]
param(
    [ValidateSet("format", "warnings", "all", "staged", "test")]
    [string]$Mode = "format",

    [ValidateSet("advisory", "blocking")]
    [string]$Enforcement = "blocking",

    [switch]$Fix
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

function Get-CIFormatBin {
    $version = (Get-Content -LiteralPath (Join-Path $PSScriptRoot 'llvm-version.txt') -Raw).Trim()
    if ($version -notmatch '^\d+\.\d+\.\d+$') { throw "Invalid clang-format version." }
    if (!$env:RUNNER_TEMP) { throw "Missing RUNNER_TEMP." }

    $venv = Join-Path $env:RUNNER_TEMP ("hazel-format-" + [Guid]::NewGuid().ToString('N'))
    Write-Host "[lint] Preparing clang-format $version in runner temp."
    & python -I -m venv $venv | Out-Host
    if ($LASTEXITCODE -ne 0) { throw "Failed to create clang-format environment." }
    $python = Join-Path $venv 'Scripts\python.exe'
    & $python -I -m pip install --only-binary=:all: --no-deps "clang-format==$version" | Out-Host
    if ($LASTEXITCODE -ne 0) { throw "Failed to install clang-format $version." }

    # Git Bash needs the native binary, not the Python entry point in Scripts.
    $bin = Join-Path $venv 'Lib\site-packages\clang_format\data\bin'
    if (!(Test-Path -LiteralPath (Join-Path $bin 'clang-format.exe') -PathType Leaf)) {
        throw "Missing native clang-format executable."
    }
    return $bin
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
    $originalPath = $env:PATH
    try {
        if ($env:OS -eq 'Windows_NT' -and $env:GITHUB_ACTIONS -eq 'true' -and $Script -eq 'lint.sh') {
            & $bash --noprofile --norc -c './tools/format-version.sh >/dev/null 2>&1'
            if ($LASTEXITCODE -ne 0) {
                $env:PATH = "$(Get-CIFormatBin);$originalPath"
            }
        }
        & $bash --noprofile --norc "./tools/$Script" @Options
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    } finally {
        $env:PATH = $originalPath
    }
}

function Invoke-FormatLint {
    param([bool]$ApplyFixes)
    $option = if ($ApplyFixes) { '--fix' } else { '--check' }
    Invoke-LintScript -Script 'lint.sh' -Options @($option)
}

function Invoke-WarningsLint {
    Write-Section "Warning lint"

    $msbuildCommand = Get-Command msbuild -ErrorAction SilentlyContinue
    if (-not $msbuildCommand) {
        Report-LintIssue "msbuild not found on PATH."
        return
    }

    $solutionPath = Join-Path $script:RepoRoot "Hazel.sln"
    if (-not (Test-Path -Path $solutionPath)) {
        Report-LintIssue "Solution file not found: $solutionPath"
        return
    }

    $logPath = Join-Path ([System.IO.Path]::GetTempPath()) ("hazel-lint-msbuild-{0}.log" -f [Guid]::NewGuid().ToString("N"))
    Write-Host "[lint] msbuild log: $logPath"

    $buildArgs = @(
        $solutionPath,
        "/m",
        "/t:Hazel-Test",
        "/p:Configuration=Debug",
        "/p:Platform=x64",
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
        "warnings" {
            Invoke-WarningsLint
        }
        "all" {
            Invoke-FormatLint -ApplyFixes:$Fix
            Invoke-WarningsLint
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
