#!/usr/bin/env bash
set -euo pipefail

usage() {
    printf '%s\n' \
        'Usage: tools/build-parallels.sh [--arch x64|arm64] [--config Debug|Release]' \
        '                                [--test] [--report-status] [--vm NAME] [--keep]' \
        'Defaults: x64, Debug, Windows 11. Builds the entire solution.' \
        '  --test           Run Hazel-Test after building.' \
        '  --report-status  Report the result as a GitHub Commit Status (requires --test).' \
        '  --keep           Keep the Windows build directory and print its path.' \
        'The VM must have a signed-in user with Z:\Downloads mapped to ~/Downloads.'
}

vm='Windows 11'
arch=x64
config=Debug
test_build=0
keep=0
report_status=0
while (( $# )); do
    case "$1" in
        --arch|--config|--vm)
            [[ $# -ge 2 && -n "$2" && "$2" != -* ]] || { usage >&2; exit 2; }
            case "$1" in
                --arch) arch=$2 ;;
                --config) config=$2 ;;
                --vm) vm=$2 ;;
            esac
            shift 2 ;;
        --test) test_build=1; shift ;;
        --keep) keep=1; shift ;;
        --report-status) report_status=1; shift ;;
        -h|--help) usage; exit 0 ;;
        *) usage >&2; exit 2 ;;
    esac
done
if (( report_status && ! test_build )); then
    echo "Hazel: --report-status requires --test." >&2
    exit 2
fi
case "$arch" in
    x64|X64) arch=x64; platform=x64; suffix=x86_64; machine=0x8664 ;;
    arm64|ARM64) arch=arm64; platform=ARM64; suffix=AARCH64; machine=0xAA64 ;;
    *) usage >&2; exit 2 ;;
esac
case "$config" in
    debug|Debug) config=Debug ;;
    release|Release) config=Release ;;
    *) usage >&2; exit 2 ;;
esac

cd "$(dirname "$0")/.."
for tool in prlctl premake5; do
    command -v "$tool" >/dev/null || { echo "Missing: $tool" >&2; exit 1; }
done

status_context="local/windows-$arch"
status_sha=""
status_reported=0
status_pending_sent=0
stage=""

cleanup() {
    local rc=$?
    if [[ -n "$stage" ]]; then
        rm -rf -- "$stage"
    fi
    if (( report_status && status_pending_sent && ! status_reported )); then
        status_reported=1
        if (( rc != 0 )); then
            ./tools/report-status.sh --sha "$status_sha" --context "$status_context" \
                --state failure --description "$config $platform check failed (exit $rc)" || true
        fi
    fi
    return "$rc"
}
trap cleanup EXIT

if (( report_status )); then
    status_sha="$(git rev-parse HEAD)"
    ./tools/report-status.sh --verify-only --sha "$status_sha" --context "$status_context"
    ./tools/report-status.sh --sha "$status_sha" --context "$status_context" \
        --state pending --description "Running Windows $platform $config build and tests..."
    status_pending_sent=1
fi

guest() { prlctl exec "$vm" --current-user "$@"; }
case "$(prlctl status "$vm")" in
    *' running') ;;
    *' suspended'|*' paused') prlctl resume "$vm" ;;
    *' stopped') prlctl start "$vm" ;;
    *) echo "Cannot access VM: $vm" >&2; exit 1 ;;
esac

stage=$(mktemp -d "$HOME/Downloads/HazelBuildXXXXXXXX")
id=${stage##*/}
mkdir "$stage/src"
touch "$stage/ready"
for attempt in {1..15}; do
    if guest cmd.exe /d /c "if exist Z:\\Downloads\\$id\\ready echo READY" 2>/dev/null | grep -q READY; then
        break
    fi
    if (( attempt == 15 )); then
        echo "Check Parallels Tools, Windows sign-in and Z:\Downloads sharing." >&2
        exit 1
    fi
    sleep 2
done

echo "[$vm] Generating VS 2026 solution: $config | $platform"
export COPYFILE_DISABLE=1
sources=(premake5.lua .clang-format tools/lint.ps1 Hazel Sandbox Hazel-Test)
if [[ -d build-scripts ]]; then
    sources+=(build-scripts)
fi
tar -cf - --exclude=.git --exclude='*.xcodeproj' --exclude='*.vcxproj*' \
    --exclude='*.xcworkspace' --exclude=.vs --exclude=.DS_Store \
    "${sources[@]}" |
    tar -xf - -C "$stage/src"
(
    cd "$stage/src"
    premake5 --windows-arch="$arch" vs2026
    grep -q "Platform Name=\"$platform\"" Hazel.slnx
    tar -czf ../source.tgz .
)

# Feed a single script block over stdin to avoid prlctl command length limits.
{
    printf '& {\n'
    printf "\$id='%s'; \$cfg='%s'; \$platform='%s'; \$suffix='%s'; \$machine=%s; \$testBuild=%s; \$keep=%s;\n" \
    "$id" "$config" "$platform" "$suffix" "$machine" "$test_build" "$keep"
    cat <<'POWERSHELL'
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$msbuild = & $vswhere -latest -products * -version '[18.0,19.0)' -find 'MSBuild\Current\Bin\MSBuild.exe' | Select-Object -First 1
if (!$msbuild) { throw 'Visual Studio 2026 MSBuild not found' }
$dir = Join-Path $env:LOCALAPPDATA $id
New-Item -ItemType Directory -Path $dir | Out-Null
try {
    Push-Location $dir
    try {
        tar.exe -xf "Z:\Downloads\$id\source.tgz"
        if ($LASTEXITCODE) { throw 'Source extraction failed' }
        & $msbuild Hazel.slnx /m:4 "/p:Configuration=$cfg" "/p:Platform=$platform" /v:minimal /nologo
        if ($LASTEXITCODE) { throw "MSBuild failed: $LASTEXITCODE" }
        $bin = "$dir\bin\$cfg-windows-$suffix"
        foreach ($name in 'Sandbox','Hazel-Test') {
            $exe = "$bin\$name\$name.exe"
            $bytes = [IO.File]::ReadAllBytes($exe)
            $offset = [BitConverter]::ToInt32($bytes,60) + 4
            if ([BitConverter]::ToUInt16($bytes,$offset) -ne $machine) { throw "Wrong architecture: $exe" }
            Write-Output "Verified $name.exe ($platform)"
        }
        if ($testBuild) {
            & "$bin\Hazel-Test\Hazel-Test.exe"
            if ($LASTEXITCODE) { throw "Hazel-Test failed: $LASTEXITCODE" }
        }
    } finally { Pop-Location }
} catch {
    Write-Output "ERROR: $_"
    exit 1
} finally {
    if ($keep) { Write-Output "Build directory: $dir" }
    else {
        # Windows can briefly retain a handle to the test executable after exit.
        for ($attempt = 1; $attempt -le 6; $attempt++) {
            try {
                Remove-Item -LiteralPath $dir -Recurse -Force
                break
            } catch {
                if ($attempt -eq 6) { throw }
                Start-Sleep -Milliseconds (250 * $attempt)
            }
        }
    }
}
Write-Output "HAZEL_OK_$id"
}

POWERSHELL
} > "$stage/build.txt"
guest cmd.exe /d /c "powershell.exe -NoProfile -NonInteractive -Command - < Z:\\Downloads\\$id\\build.txt" |
    tee "$stage/result.log"
grep -q "HAZEL_OK_$id" "$stage/result.log" || { echo 'Incomplete VM build.' >&2; exit 1; }

if (( report_status )); then
    summary="$(tr -d '\r' < "$stage/result.log" | grep -E '^All tests passed \([1-9][0-9]* assertions? in [1-9][0-9]* test cases?\)$' | tail -n 1 || true)"
    [[ -n "$summary" ]] || { echo 'Hazel: No passing Catch2 test summary found; refusing to report success.' >&2; exit 1; }
    status_reported=1
    ./tools/report-status.sh --sha "$status_sha" --context "$status_context" \
        --state success --description "$config $platform: $summary"
fi
