# Hazel - A Modern 3D Engine

## Development

### Common Setup

저장소를 클론한 뒤 루트 디렉터리로 이동합니다. macOS에서는 아래의 `./tools/setup.sh`로, Windows에서는 `git submodule update --init --recursive`로 서브모듈을 준비합니다.

### Windows Setup/Build (x64)

1. Visual Studio 2026(Desktop development with C++) 및 MSBuild, LLVM를 설치합니다.
2. `premake5`를 준비합니다.
`GenerateProjects.bat`는 `vendor\bin\premake\premake5.exe` 경로를 사용합니다.
3. Visual Studio 솔루션을 생성합니다: `.\GenerateProjects.bat` (또는 `premake5 vs2026`)
4. 테스트를 빌드합니다:
`msbuild .\Hazel.sln /m /t:Hazel-Test /p:Configuration=Debug /p:Platform=x64`
5. 샌드박스를 빌드합니다:
`msbuild .\Hazel.sln /m /t:Sandbox /p:Configuration=Debug /p:Platform=x64`
6. 실행 파일:
`.\bin\Debug-windows-x64\Hazel-Test\Hazel-Test.exe`
`.\bin\Debug-windows-x64\Sandbox\Sandbox.exe`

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

Xcode와 Command Line Tools를 설치하고 Xcode의 초기 설정을 마칩니다. 터미널에서 Git, `xcodebuild`, `xcrun`, `premake5`, `clang-format`을 실행할 수 있어야 합니다. macOS 기본 Bash 3.2와 Premake 5.0.0에서 확인했습니다.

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
./tools/build.sh Debug       # Hazel-Test와 Sandbox 빌드
./tools/test.sh Debug        # Hazel-Test 빌드 후 테스트
```

`build.sh`와 `test.sh`는 프로젝트 생성부터 시작하므로 따로 `generate.sh`를 실행할 필요가 없습니다. 두 명령 모두 `Debug` 대신 `Release`를 지정할 수 있습니다. 각 명령의 인자는 `--help`로 확인합니다.

생성 스크립트는 기존 `GenerateProjects.sh`를 별도 디렉터리에서 실행합니다. 루트에서 직접 실행하면 서브모듈이 추적하는 `ImGui.xcodeproj`를 덮어쓸 수 있으므로 Xcode에서는 `build/local-macos/Hazel.xcworkspace`를 엽니다.

실행 파일은 아래 경로에 있습니다. Sandbox가 `Sandbox/assets`를 찾을 수 있도록 저장소 루트에서 실행합니다.

```bash
./build/local-macos/bin/Debug-macosx-AARCH64/Hazel-Test/Hazel-Test
./build/local-macos/bin/Debug-macosx-AARCH64/Sandbox/Sandbox
```

#### 검증에 실패하면

- 도구를 찾지 못하면 `PATH`와 `xcode-select -p`가 가리키는 Xcode 경로를 확인합니다.
- 서브모듈이 없으면 `./tools/setup.sh`를 실행합니다. 커밋이 다르면 자동으로 변경하지 않으므로 `git submodule status`와 해당 모듈의 로컬 변경을 먼저 확인합니다.
- 포맷 오류는 `./tools/format.sh --fix`로 고친 뒤 `git diff`로 검토합니다. 빌드나 테스트 오류는 실패한 구성으로 개별 명령을 다시 실행해 확인합니다.

### Lint

#### macOS/Linux (Bash)

- Lint(Check only): `./tools/lint.sh --check`
- Lint(Auto format): `./tools/lint.sh --fix`
- Pre-Commit(Check staged changes only): `./tools/lint-precommit.sh`

#### Windows (PowerShell)

- Lint(Check only): `pwsh ./tools/lint.ps1 -Mode format -Enforcement blocking`
- Lint(Auto format): `pwsh ./tools/lint.ps1 -Mode format -Fix -Enforcement blocking`
- Lint(Format + warnings): `pwsh ./tools/lint.ps1 -Mode all -Enforcement advisory`
- Pre-Commit(Check staged changes only): `pwsh ./tools/lint-precommit.ps1`

## Reference

The Cherno [Game Engine series](https://www.youtube.com/playlist?list=PLlrATfBNZ98dC-V-N3m0Go4deliWHPFwT)

## License

이 프로젝트는 학습 목적으로 만들어졌으며, 상업적 용도로 사용되지 않습니다.
