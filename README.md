# Hazel - A Modern 3D Engine

## Development

### Common Setup

저장소를 클론한 뒤 루트 디렉터리로 이동합니다. macOS와 Ubuntu에서는 아래의 `./tools/setup.sh`로, Windows에서는 `git submodule update --init --recursive`로 서브모듈을 준비합니다.

### GLFW와 Dear ImGui

엔진의 빌드 설정은 `build-scripts/GLFW.lua`와 `build-scripts/ImGui.lua`에서 관리합니다. 서브모듈 안에 Premake 파일이나 IDE 프로젝트를 만들 필요가 없습니다. 버전은 다음 공식 저장소의 커밋으로 고정합니다.

- [GLFW 3.5.1](https://github.com/glfw/glfw/tree/d9d6f0f1f967807ffade6598ea9a631ebaf37a56): `d9d6f0f1f967807ffade6598ea9a631ebaf37a56`
- [Dear ImGui v1.93.0-docking](https://github.com/ocornut/imgui/tree/b916186e66aa3c02b72c6ca17455516512ed8049): `b916186e66aa3c02b72c6ca17455516512ed8049`

기존 포크를 사용하던 작업 폴더라면 먼저 `git submodule foreach --recursive 'git status --short'`로 로컬 변경을 확인합니다. 변경이 있거나 다른 작업 트리와 설정을 공유한다면 기존 폴더를 그대로 두고 새 폴더에 `git clone --recurse-submodules <저장소 URL>`로 복제하는 편이 안전합니다. macOS와 Ubuntu의 `setup.sh`는 누락된 두 모듈만 현재 `.gitmodules`의 URL로 초기화하며, 이미 체크아웃한 커밋이 다르면 자동으로 전환하지 않습니다.

ImGui 타깃에서 데모와 GLFW, OpenGL3 백엔드를 각각 한 번만 빌드합니다. 창 크기와 Retina 프레임버퍼 배율은 GLFW 백엔드가 매 프레임 계산합니다. ImGui는 모니터별로 글꼴과 분리된 창의 배율을 조정하고, 스타일의 여백은 시작할 때 한 번만 조정합니다.

### C++ 표준과 컴파일러 경고

Hazel, Sandbox, Hazel-Test는 C++20을 사용합니다. macOS에서는 Xcode의 Apple Clang을, Ubuntu에서는 GCC를, Windows에서는 Visual Studio 2022 또는 2026의 MSVC를 사용합니다.

- Apple Clang, GCC: `-Wall -Wextra -Wpedantic`
- MSVC: `/W4 /permissive- /Zc:__cplusplus`

세 타깃의 외부 헤더는 시스템 헤더 경로로 구분합니다. GLFW, Glad, ImGui는 자체 빌드 설정을 유지하며, 프로젝트 전체에 `-Werror`나 `/WX`를 적용하지 않습니다.

### Premake 5.0.0 준비

로컬 생성 스크립트는 Premake 5.0.0만 사용합니다. `PATH`에 이 버전이 있으면 별도 다운로드가 필요 없습니다. 다른 버전을 사용 중이거나 Premake가 없다면 다음 중 해당하는 명령으로 [공식 배포본](https://github.com/premake/premake-core/releases/tag/v5.0.0)을 저장소 안에 내려받습니다.

- macOS arm64: `./tools/setup-premake.sh --download`
- Ubuntu x64 / arm64: 아래 Ubuntu 절차에 따라 빌드 도구 설치 후 `./tools/setup-premake.sh --download`
- Windows x64 PowerShell: `.\tools\setup-premake.ps1 -Download`

다운로드 시 압축 파일과 실행 파일의 SHA-256을 검사합니다. 이후에는 `build/premake/5.0.0/` 아래의 플랫폼별 캐시를 우선 사용하며 매번 실행 파일의 해시와 버전을 확인합니다. 캐시 검증에 실패하면 해당 파일을 확인하고 별도로 옮긴 뒤 다시 내려받습니다. 일반 빌드 명령은 Premake를 설치하거나 시스템 설정을 바꾸지 않습니다.

프로젝트 설정은 `premake5.lua`에서 수정하고 IDE 파일은 다시 생성합니다. 생성된 솔루션, 프로젝트, `compile_commands.json`은 커밋하지 않습니다.

### Ubuntu 24.04 LTS 빌드와 테스트 (x64 / arm64)

저장소의 GLFW를 X11 백엔드로 빌드합니다. 시스템 GLFW는 설치하지 않아도 됩니다. Ubuntu x64에서는 Premake 배포본을 내려받고, arm64에서는 SHA-256을 확인한 동일 버전의 소스를 로컬에서 빌드한 뒤 캐시 검사용 해시를 기록합니다. `uuid-dev`는 arm64에서 Premake를 빌드할 때 필요합니다.

```bash
sudo apt update
sudo apt install build-essential git curl ca-certificates pkg-config uuid-dev \
    libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libxext-dev libgl-dev
./tools/setup-premake.sh --download
./tools/setup.sh
./tools/build.sh Debug       # Hazel-Test와 Sandbox 빌드
./tools/test.sh Debug        # Hazel-Test 빌드 및 실행 (화면 불필요)
```

Release는 `Debug` 대신 `Release`를 지정합니다. 기본 병렬 작업 수는 2이며 `HAZEL_JOBS=4 ./tools/build.sh Release`처럼 조정할 수 있습니다. Makefile만 생성하려면 `./GenerateProjects.sh` 또는 `./tools/generate.sh gmake`를, 컴파일 데이터베이스는 `./tools/generate.sh compilecommands`를 사용합니다. 생성 결과는 `build/local-linux/`에 모입니다.

Sandbox 실행에는 OpenGL 4.1 Core 이상과 X11 디스플레이가 필요합니다. Wayland 세션에서는 XWayland를 사용하며 네이티브 Wayland 백엔드는 빌드하지 않습니다. 데스크톱 터미널에서 아키텍처에 맞는 실행 파일을 선택합니다.

```bash
# x64
./build/local-linux/bin/Debug-linux-x86_64/Sandbox/Sandbox
# arm64
./build/local-linux/bin/Debug-linux-AARCH64/Sandbox/Sandbox
```

포맷 검사까지 포함하려면 아래의 clang-format 버전을 준비한 뒤 `./tools/check.sh`를 실행합니다. Debug와 Release 모두에서 두 타깃을 빌드하고 테스트하며 Sandbox 창은 열지 않습니다.

### Windows 빌드와 테스트 (x64)

Visual Studio의 C++ 데스크톱 개발 워크로드와 MSBuild를 설치합니다. Visual Studio 2022 개발자 PowerShell에서 다음 명령을 실행합니다.

```powershell
.\GenerateProjects.bat
msbuild .\Hazel.sln /m /t:Hazel-Test /p:Configuration=Debug /p:Platform=x64
msbuild .\Hazel.sln /m /t:Sandbox /p:Configuration=Debug /p:Platform=x64
.\bin\Debug-windows-x86_64\Hazel-Test\Hazel-Test.exe
.\bin\Debug-windows-x86_64\Sandbox\Sandbox.exe
```

Release는 명령과 경로의 `Debug`를 `Release`로 바꿉니다. Visual Studio 2026을 사용하려면 `.\GenerateProjects.bat vs2026`으로 생성하고 MSBuild에 `Hazel.sln` 대신 `Hazel.slnx`를 전달합니다.

### macOS에서 Parallels로 Windows 빌드

Mac에 Parallels CLI(`prlctl`)와 `vs2026`을 지원하는 Premake 5가 필요합니다.
Windows VM에는 Parallels Tools, Visual Studio 2026의 C++ 데스크톱 개발 도구(대상 아키텍처용 MSVC 포함), Windows SDK가 필요합니다.
Windows에 로그인한 사용자가 Mac의 `~/Downloads`를 `Z:\Downloads`로 볼 수 있어야 합니다.

```bash
./tools/build-parallels.sh                                    # Debug x64 전체 빌드
./tools/build-parallels.sh --test                             # 빌드 후 Hazel-Test 실행
./tools/build-parallels.sh --arch arm64 --config Release --test
./tools/build-parallels.sh --vm "Windows 11" --arch x64 --keep
```

기본 VM은 `Windows 11`입니다. 중지되거나 일시 중단된 VM은 시작 또는 재개하며, 작업 후에도 실행 상태로 둡니다.
현재 작업 트리의 소스(미커밋 변경 포함)를 복사하고 Mac에서 솔루션을 생성한 뒤 Windows에서 빌드합니다.
매번 새로 빌드하며 `Sandbox.exe`와 `Hazel-Test.exe`의 아키텍처를 확인합니다. Sandbox는 실행하지 않습니다.
기본적으로 임시 사본과 빌드 결과를 삭제합니다. 실행 파일이 필요하면 `--keep`을 지정하고 출력된 Windows 경로를 확인하세요.

### macOS 로컬 빌드와 테스트 (Apple Silicon)

Xcode와 Command Line Tools를 설치하고 Xcode의 초기 설정을 마칩니다. 위에서 Premake를 준비한 뒤 터미널에서 Git, `xcodebuild`, `xcrun`, `clang-format` 23.1.8을 실행할 수 있는지 확인합니다. macOS 기본 Bash 3.2에서 동작합니다.

처음 한 번 `./tools/setup.sh`를 실행합니다. 도구 버전을 출력하고 누락된 서브모듈만 내려받은 뒤 커밋과 필수 파일을 확인합니다. 도구를 설치하거나 Git 훅 설정을 바꾸지 않습니다.

이후 전체 검증은 다음 한 줄로 실행합니다.

```bash
./tools/check.sh
```

환경과 포맷을 확인하고 Xcode 프로젝트를 생성합니다. Debug와 Release 각각에서 Hazel-Test와 Sandbox를 빌드하고 Catch2 테스트를 실행합니다. 테스트가 하나도 없거나 어느 단계든 실패하면 오류로 종료합니다. Sandbox 창은 열지 않습니다.

#### 필요한 단계만 실행하기

```bash
./tools/format.sh            # 검사만 수행 (--check와 동일)
./tools/format.sh --fix      # 소스 포맷 수정
./tools/generate.sh          # Xcode 프로젝트만 생성
./tools/generate.sh compilecommands  # build/local-macos/compile_commands.json 생성
./tools/build.sh Debug       # Hazel-Test와 Sandbox 빌드
./tools/test.sh Debug        # Hazel-Test 빌드 후 테스트
```

`build.sh`와 `test.sh`는 프로젝트 생성부터 시작하므로 따로 `generate.sh`를 실행할 필요가 없습니다. 두 명령 모두 `Debug` 대신 `Release`를 지정할 수 있습니다. 각 명령의 인자는 `--help`로 확인합니다.

`./GenerateProjects.sh`와 `./tools/generate.sh`는 모두 `build/local-macos`에서 프로젝트를 생성합니다. Xcode에서는 `build/local-macos/Hazel.xcworkspace`를 엽니다.

실행 파일은 아래 경로에 있습니다. Sandbox가 `Sandbox/assets`를 찾을 수 있도록 저장소 루트에서 실행합니다.

```bash
./build/local-macos/bin/Debug-macosx-AARCH64/Hazel-Test/Hazel-Test
./build/local-macos/bin/Debug-macosx-AARCH64/Sandbox/Sandbox
```

#### 검증에 실패하면

- 도구를 찾지 못하면 `PATH`와 `xcode-select -p`가 가리키는 Xcode 경로를 확인합니다.
- 서브모듈이 없으면 `./tools/setup.sh`를 실행합니다. 커밋이 다르면 자동으로 변경하지 않으므로 `git submodule status`와 해당 모듈의 로컬 변경을 먼저 확인합니다.
- 포맷 오류는 `./tools/format.sh --fix`로 고친 뒤 `git diff`로 검토합니다. 빌드나 테스트 오류는 실패한 구성으로 개별 명령을 다시 실행해 확인합니다.

### Catch2 테스트 확인

Hazel-Test는 [Catch2 v3.16.1](Hazel/vendor/Catch2/README.md)을 사용합니다. `catch_amalgamated.cpp`가 테스트 실행 진입점도 제공하므로 Hazel-Test에서만 한 번 빌드합니다. 새 테스트는 `Hazel-Test/src`에 추가하고 `"catch_amalgamated.hpp"`를 포함한 뒤 프로젝트를 다시 생성합니다.

macOS에서 빌드한 실행 파일의 버전, 테스트 이름과 태그를 확인하고 특정 태그만 실행하려면 저장소 루트에서 다음 명령을 사용합니다.

```bash
runner=./build/local-macos/bin/Debug-macosx-AARCH64/Hazel-Test/Hazel-Test
"$runner" --libidentify
"$runner" --list-tests --verbosity quiet --order lex
"$runner" --list-tags
"$runner" '[Timestep]' --colour-mode none
```

Windows 개발자 PowerShell에서는 `.\bin\Debug-windows-x86_64\Hazel-Test\Hazel-Test.exe --libidentify`처럼 같은 옵션을 사용합니다. Release는 경로의 `Debug`를 `Release`로 바꿉니다. 로그에서 `framework: Catch2`와 `version: 3.16.1`을 확인합니다. 태그를 생략하면 전체 테스트를 실행하며, 일치하는 테스트가 없으면 실패합니다.

### 포맷과 커밋 전 검사

모든 운영체제에서 `tools/llvm-version.txt`에 지정한 clang-format **23.1.8**을 사용합니다. 별도 Python 가상환경을 활성화했다면 `python -m pip install clang-format==23.1.8`로 준비할 수 있습니다. `clang-format --version`이 다르면 `PATH`에서 먼저 찾는 실행 파일을 확인합니다.

Windows에서는 `git --exec-path`를 기준으로 Git for Windows에 포함된 Git Bash를 찾아 실행합니다. Git 경로와 파일 내용을 PowerShell 문자열로 변환하지 않습니다. `.gitattributes`는 셸 스크립트와 커밋 전 훅의 줄바꿈을 LF로 유지합니다.

| 작업 | Bash | Windows PowerShell |
| --- | --- | --- |
| 포맷 검사 (기본 동작) | `./tools/lint.sh` | `pwsh -File tools/lint.ps1` |
| 작업 파일 수정 | `./tools/lint.sh --fix` | `pwsh -File tools/lint.ps1 -Fix` |
| 스테이징한 내용만 검사 | `./tools/lint-precommit.sh` | `pwsh -File tools/lint-precommit.ps1` |
| 임시 저장소에서 검사 동작 테스트 | `bash tools/test-lint.sh` | `pwsh -File tools/test-lint.ps1` |

`.githooks/pre-commit`은 작업 파일이 아니라 Git 인덱스에서 커밋할 내용을 읽습니다. 일부만 스테이징한 경우 수정 뒤 `git diff --cached`로 커밋할 부분을 다시 확인합니다. 훅 설정은 자동으로 바꾸지 않습니다. Windows에서 포맷과 MSBuild 경고를 함께 확인하려면 솔루션을 생성한 뒤 `pwsh -File tools/lint.ps1 -Mode all`을 실행합니다.

### 정적 분석 (macOS arm64)

Python 3과 clang-tidy를 준비하고 저장소 루트에서 `./tools/tidy.sh`를 실행합니다. `./tools/check.sh`와 별도이며, Hazel, Hazel-Test, Sandbox의 `src` 아래 C++ 소스만 분석합니다. 코드 개선 경고는 권고 사항입니다. 설정 오류, SDK 확인 실패, 컴파일 명령 누락, 소스 파싱 오류는 실패로 처리합니다.

스크립트는 `./tools/generate.sh compilecommands`로 Premake의 원본 데이터베이스를 생성합니다. 분석용 사본에서는 `-arch arm64`를 두 인자로 나누고 `xcrun`으로 찾은 macOS SDK를 지정합니다. 전체 분석 후 파일 하나만 다시 확인하려면 다음처럼 분석용 경로를 명시합니다.

```bash
clang-tidy --verify-config
clang-tidy -p build/local-macos/tidy Hazel/src/Hazel/Core/Application.cpp
```

### 로컬 검증 결과 GitHub 체크 표시

GitHub Actions 대신 로컬에서 검증한 결과를 커밋/PR의 체크 표시(Commit Status)로 보낼 수 있습니다. `gh` CLI 인증이 필요하며, 기본 실행에서는 아무것도 전송하지 않습니다. `--report-status`를 붙인 경우에만 전송합니다.

```bash
./tools/check.sh --report-status
./tools/build-parallels.sh --arch x64 --config Release --test --report-status
./tools/build-parallels.sh --arch arm64 --config Release --test --report-status
```

- `local/macos-arm64`: `tools/check.sh --report-status` (Debug·Release 빌드 및 테스트)
- `local/windows-x64`: `tools/build-parallels.sh --arch x64 --test --report-status`
- `local/windows-arm64`: `tools/build-parallels.sh --arch arm64 --test --report-status`

작업 트리와 서브모듈에 미커밋 변경이 있으면 전송을 거부합니다. `--report-status`는 원격에 푸시된 커밋 SHA에서 실행해야 하며, 커밋을 수정(amend·rebase)해 SHA가 바뀌면 다시 실행해야 합니다. Windows 스크립트는 `--test`를 함께 지정해야 상태를 전송합니다.

`main` 브랜치 보호 규칙은 `ci/conventions`와 함께 위 세 가지 로컬 상태를 필수 검사로 요구합니다. Ubuntu의 `./tools/check.sh --report-status`는 별도의 선택적 상태인 `local/linux-x64` 또는 `local/linux-arm64`를 전송합니다. 포맷 검사는 `tools/check.sh --report-status` 실행 시 함께 수행됩니다.

## Reference

The Cherno [Game Engine series](https://www.youtube.com/playlist?list=PLlrATfBNZ98dC-V-N3m0Go4deliWHPFwT)

## License

이 프로젝트는 학습 목적으로 만들어졌으며, 상업적 용도로 사용되지 않습니다.
