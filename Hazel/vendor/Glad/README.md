# GLAD 2.0.8

[GLAD v2.0.8](https://github.com/Dav1dde/glad/tree/v2.0.8)의 내장 Khronos 사양으로 C 코드를 생성했습니다. 생성 파일을 저장소에 포함하므로 Hazel을 빌드할 때는 Python이 필요하지 않습니다. [원본 라이선스](https://raw.githubusercontent.com/Dav1dde/glad/v2.0.8/LICENSE)는 이 디렉터리의 `LICENSE`에 보존합니다. 생성 파일에는 각 파일의 라이선스 표기가 적용됩니다.

## 재생성

저장소 루트에서 새 출력 디렉터리 두 개를 사용합니다. 아래 명령은 macOS arm64, Python 3.15.3에서 확인했습니다.

```bash
python3 -m venv build/glad2/venv
source build/glad2/venv/bin/activate
python3 -m pip install glad2==2.0.8 Jinja2==3.1.6 MarkupSafe==3.0.4
for dir in build/glad2/a build/glad2/b; do
    python3 -m glad --quiet --reproducible --api gl:compatibility=4.6 --extensions '' --out-path "$dir" c
done
diff -qr build/glad2/a build/glad2/b
for file in include/glad/gl.h include/KHR/khrplatform.h src/gl.c; do
    cmp "build/glad2/a/$file" "Hazel/vendor/Glad/$file"
done
shasum -a 256 Hazel/vendor/Glad/{include/glad/gl.h,include/KHR/khrplatform.h,src/gl.c,LICENSE}
```

`--reproducible`은 외부 최신 사양을 내려받지 않습니다. 빈 `--extensions ''`는 확장을 포함하지 않으며, 인자를 생략하면 의미가 달라집니다. 내장 로더 옵션 `--loader`는 사용하지 않습니다. 생성기 변경 시 세 파일을 함께 교체하고 공백을 포함해 생성 결과를 직접 수정하지 않습니다.

| 파일 | SHA-256 |
| --- | --- |
| `include/glad/gl.h` | `94e6f23e497762e744f731de3f483634d1a03033031349d0c03f5542f3c64937` |
| `include/KHR/khrplatform.h` | `7b1e01aaa7ad8f6fc34b5c7bdf79ebf5189bb09e2c4d2e79fc5d350623d11e83` |
| `src/gl.c` | `c3ac4696a4d37a25228bc6055a49b918c19e6ad5727c30186d01c57d8c038978` |
| `LICENSE` | `cbb325cd4ac5bd06717ffa34a322b984f9d285e4c67c8ca1b7380d6ef08c2a77` |

## 실행 시점의 OpenGL 버전

OpenGL 4.6 compatibility는 생성할 선언의 범위입니다. macOS에서는 여전히 4.1 core 컨텍스트를 요청합니다. GLFW가 해당 컨텍스트를 현재 스레드에 연결했는지 확인한 뒤 `gladLoadGL(glfwGetProcAddress)`로 함수를 불러옵니다. 버퍼, 정점 배열, 텍스처는 4.5 이상이고 필요한 함수 포인터가 모두 있을 때만 DSA를 사용합니다. 그 외에는 `glGen*`과 바인딩 경로를 사용합니다. ImGui의 OpenGL3 백엔드는 별도 번역 단위에서 자체 로더를 사용합니다.

## 이전 시 검증한 범위

macOS arm64의 별도 CGL 오프스크린 테스트에서 Debug와 Release 모두 `4.1 Metal - 91.7`로 확인했습니다. GLAD가 보고한 버전은 4.1이고 DSA는 비활성 상태였습니다. 엔진의 버퍼와 정점 배열을 사용해 `FlatColor.glsl`로 사각형을 그렸을 때 중앙은 빨강, 외곽은 파랑이었습니다. `Texture.glsl`로 그린 `Checkerboard.png`의 중앙 픽셀은 원본과 같은 RGBA(228, 228, 228, 255)였고 `glGetError()`는 0이었습니다.

4.5 이상에서는 모의 함수로 DSA 선택 조건과 함수 누락 시 대체 경로만 확인했습니다. 실제 4.5 하드웨어 렌더링, Windows와 GLFW 창을 통한 화면 출력은 이 검증에 포함되지 않습니다.
