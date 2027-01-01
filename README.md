# Hazel - A Modern 3D Engine

## Development

### Common Setup

1. 저장소 클론 후 Root 경로로 이동합니다.
2. 서브모듈을 초기화합니다: `git submodule update --init --recursive`
3. pre-commit 훅 경로를 설정합니다: `git config core.hooksPath .githooks`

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

### macOS Setup/Build (arm64, dev scope)

1. Xcode 및 Command Line Tools를 설치합니다.
2. `premake5`를 설치합니다.
3. Xcode 프로젝트를 생성합니다: `./GenerateProjects.sh` (또는 `premake5 xcode4`)
4. 테스트를 빌드합니다:
`xcodebuild -workspace Hazel.xcworkspace -scheme Hazel-Test -configuration Debug -derivedDataPath build/xcode build`
5. 샌드박스를 빌드합니다:
`xcodebuild -workspace Hazel.xcworkspace -scheme Sandbox -configuration Debug -derivedDataPath build/xcode build`
6. 실행 파일:
`./bin/Debug-macosx-AARCH64/Hazel-Test/Hazel-Test`
`./bin/Debug-macosx-AARCH64/Sandbox/Sandbox`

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
