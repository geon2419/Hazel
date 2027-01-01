param(
    [switch]$Download,
    [ValidateSet('vs2022', 'vs2026', 'compilecommands')]
    [string]$Action
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$version = '5.0.0'
$asset = "premake-$version-windows.zip"
$archiveHash = '15e63506eed5dfd526b96c8e957a7feff2be6cfe70f46e353bfe4813b82e2fdc'
$binaryHash = '47526875051de294f4ac5bef975c97cef50699c6537a7ebd9e20743090510b04'
$cache = Join-Path $root "build\premake\$version\windows-x64"
$exe = Join-Path $cache 'premake5.exe'

function Assert-Hash($Path, $Expected) {
    if ((Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash -ne $Expected) {
        throw "SHA-256 mismatch: $Path"
    }
}

if ($Download -and !(Test-Path -LiteralPath $exe)) {
    $temp = Join-Path $cache ([guid]::NewGuid().ToString())
    New-Item -ItemType Directory -Path $temp -Force | Out-Null
    try {
        $archive = Join-Path $temp $asset
        $url = "https://github.com/premake/premake-core/releases/download/v$version/$asset"
        Invoke-WebRequest -UseBasicParsing -Uri $url -OutFile $archive
        Assert-Hash $archive $archiveHash
        Expand-Archive -LiteralPath $archive -DestinationPath $temp
        $candidate = Join-Path $temp 'premake5.exe'
        Assert-Hash $candidate $binaryHash
        Move-Item -LiteralPath $candidate -Destination $exe
    } finally {
        Remove-Item -LiteralPath $temp -Recurse
    }
}

if (Test-Path -LiteralPath $exe) {
    Assert-Hash $exe $binaryHash
} else {
    $exe = (Get-Command premake5.exe -CommandType Application -ErrorAction SilentlyContinue).Source
    if (!$exe) { throw "Install Premake $version or run .\tools\setup-premake.ps1 -Download." }
}

Push-Location -LiteralPath $PSScriptRoot
try {
    $actual = & $exe --version
    if ($LASTEXITCODE -ne 0 -or "$actual" -ne "premake5 (Premake Build Script Generator) $version") {
        throw "Expected Premake $version, got '$actual'. Run .\tools\setup-premake.ps1 -Download."
    }
    Write-Host $actual
    if ($Action) {
        Set-Location -LiteralPath $root
        & $exe $Action
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    }
} finally {
    Pop-Location
}
