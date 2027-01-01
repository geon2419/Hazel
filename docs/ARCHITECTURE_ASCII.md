# Hazel Game Engine - Architecture (ASCII Diagram)

## 전체 프로젝트 구조

```
┌─────────────────────────────────────────────────────────────────┐
│                         Hazel Project                            │
└─────────────────────────────────────────────────────────────────┘
                              │
                ┌─────────────┴─────────────┐
                │                           │
        ┌───────▼────────┐         ┌───────▼────────┐
        │  Hazel Engine  │         │    Sandbox     │
        │  (StaticLib)   │◄────────│  (ConsoleApp)  │
        └───────┬────────┘         └────────────────┘
                │
                │ Uses
                │
    ┌───────────┼───────────┬──────────────┐
    │           │           │              │
┌───▼───┐  ┌───▼───┐  ┌────▼────┐   ┌────▼────┐
│ GLFW  │  │ Glad  │  │  ImGui  │   │   glm   │
│(Window│  │(OpenGL│  │  (GUI)  │   │ (Math)  │
│ Mgmt) │  │Loader)│  │         │   │         │
└───────┘  └───────┘  └─────────┘   └─────────┘
                │
                │ Binds to
                ▼
        ┌──────────────┐
        │   OpenGL     │
        │  (Graphics)  │
        └──────────────┘
```

## Hazel 엔진 내부 아키텍처

```
┌──────────────────────────────────────────────────────────────────┐
│                        Hazel Engine Core                          │
├──────────────────────────────────────────────────────────────────┤
│                                                                   │
│  ┌────────────────┐                  ┌──────────────────┐        │
│  │  EntryPoint.h  │──────────────────►   Application    │        │
│  │ (Entry Macro)  │  Creates & Runs  │   (Main Loop)    │        │
│  └────────────────┘                  └─────────┬────────┘        │
│                                                 │                 │
│                          ┌──────────────────────┼──────────┐      │
│                          │                      │          │      │
│                    ┌─────▼──────┐      ┌────────▼────┐  ┌─▼────┐ │
│                    │ LayerStack │      │   Window    │  │ Log  │ │
│                    │  (Layers)  │      │ (Abstract)  │  │(spdlog)│
│                    └─────┬──────┘      └────────┬────┘  └──────┘ │
│                          │                      │                 │
│                  ┌───────┴───────┐       ┌──────▼──────────┐      │
│                  │               │       │ GraphicsContext │      │
│            ┌─────▼─────┐  ┌──────▼──────┐│   (Interface)   │      │
│            │   Layer   │  │ ImGuiLayer  │└──────┬──────────┘      │
│            │ (Base)    │  │    (GUI)    │       │                 │
│            └───────────┘  └─────────────┘       │                 │
│                                                 │                 │
├─────────────────────────────────────────────────┼─────────────────┤
│                    Event System                 │                 │
├─────────────────────────────────────────────────┘                 │
│                                                                   │
│  ┌──────────┐     ┌─────────────┐     ┌──────────────┐          │
│  │  Event   │◄────┤WindowEvent  │     │ KeyEvent     │          │
│  │ (Base)   │     │(Close,Resize)     │ (Key Press)  │          │
│  └────▲─────┘     └─────────────┘     └──────────────┘          │
│       │                                                           │
│       └────────┬─────────────────┐                               │
│                │                 │                               │
│       ┌────────▼───────┐  ┌──────▼──────┐                       │
│       │  MouseEvent    │  │ApplicationEv│                       │
│       │(Click,Move,    │  │(Tick,Update,│                       │
│       │ Scroll)        │  │ Render)     │                       │
│       └────────────────┘  └─────────────┘                       │
│                                                                   │
├──────────────────────────────────────────────────────────────────┤
│           Platform Layer & Renderer Implementation               │
├──────────────────────────────────────────────────────────────────┤
│                                                                   │
│   Hazel interface          Implementation         Directory      │
│   Window           ◄────── GLFWWindow             Platform/GLFW  │
│   Input            ◄────── GLFWInput              Platform/GLFW  │
│   GraphicsContext  ◄────── OpenGLContext        Platform/OpenGL  │
│   Shader           ◄────── OpenGLShader         Platform/OpenGL  │
│                                                                   │
└──────────────────────────────────────────────────────────────────┘
```

## 데이터 흐름

```
    ┌──────────┐
    │ OS Event │
    └─────┬────┘
          │
          ▼
    ┌──────────────┐         ┌──────────────┐
    │ GLFW Callback│────────►│ Hazel Event  │
    │              │  Creates│   Object     │
    └──────────────┘         └──────┬───────┘
                                    │
                                    │ Dispatches
                                    ▼
                            ┌────────────────┐
                            │  Application   │
                            │  OnEvent()     │
                            └────────┬───────┘
                                    │
                                    │ Propagates
                                    ▼
                            ┌────────────────┐
                            │  LayerStack    │
                            │ (Reverse order)│
                            └────────┬───────┘
                                    │
                        ┌───────────┼───────────┐
                        │           │           │
                    ┌───▼───┐   ┌───▼───┐   ┌──▼────┐
                    │Layer 1│   │Layer 2│   │Layer N│
                    │OnEvent│   │OnEvent│   │OnEvent│
                    └───────┘   └───────┘   └───────┘
```

## 렌더링 흐름

`Renderer::BeginScene`은 카메라의 뷰 투영 행렬을 `SceneData`에 값으로 저장합니다. Sandbox는 `Shader`를 바인딩한 뒤 색이나 텍스처 슬롯을 설정합니다. `Renderer::Submit`은 그릴 셰이더를 다시 바인딩하고 두 행렬을 전달한 다음 그리기 명령을 보냅니다.

```text
Sandbox2D    -> Shader::Bind -> SetFloat4("u_Color", ...)
ExampleLayer -> Shader::Bind -> SetFloat3("u_Color", ...) or SetInt("u_Texture", 0)

Renderer::Submit
  +-- BindSceneShader
  |     +-- Shader::Bind
  |     +-- Shader::SetMat4("u_ViewProjection", ...)
  |     +-- Shader::SetMat4("u_Transform", ...)
  +-- VertexArray::Bind
  +-- RenderCommand::DrawIndexed
```

```
    ┌──────────────┐
    │ Application  │
    │   Run()      │
    └──────┬───────┘
           │ Game Loop
           │
    ┌──────▼────────────────────────────┐
    │  while (m_Running)                │
    │  {                                │
    │    ┌──────────────────────┐      │
    │    │ If not minimized:    │      │
    │    │   layer->OnUpdate()  │      │
    │    └──────────┬───────────┘      │
    │               │                   │
    │    ┌──────────▼───────────┐      │
    │    │ ImGui Rendering:     │      │
    │    │   Begin()            │      │
    │    │   For Each Layer:    │      │
    │    │ OnImGuiRender()      │      │
    │    │   End()              │      │
    │    └──────────┬───────────┘      │
    │               │                   │
    │    ┌──────────▼───────────┐      │
    │    │ window->OnUpdate()   │      │
    │    │   (Poll events,      │      │
    │    │    Swap buffers)     │      │
    │    └──────────────────────┘      │
    │  }                                │
    └───────────────────────────────────┘
```

## 빌드 시스템

```
premake5.lua
  +-- Windows: Visual Studio 2022 -> Hazel.lib
  +-- macOS:   Xcode             -> libHazel.a

Sandbox    (ConsoleApp) --links--> Hazel (StaticLib)
Hazel-Test (ConsoleApp) --links--> Hazel (StaticLib)
```

## 의존성 그래프

```
                    Sandbox Application
                           │
                           │ Links to
                           ▼
                    ┌──────────────┐
                    │ Hazel Engine │
                    └──────┬───────┘
                           │
         ┌─────────────────┼─────────────────┬──────────┐
         │                 │                 │          │
    ┌────▼────┐      ┌─────▼─────┐    ┌─────▼─────┐  ┌▼──┐
    │  GLFW   │      │   Glad    │    │  ImGui    │  │glm│
    │         │      │           │    │           │  │   │
    └────┬────┘      └─────┬─────┘    └───────────┘  └───┘
         │                 │
         └────────┬────────┘
                  │
                  ▼
            ┌──────────┐
            │ OpenGL   │
            │ (System) │
            └──────────┘
```

## 주요 컴포넌트 설명

### Core Components
- **Application**: 엔진의 핵심 클래스, 메인 루프 관리
- **EntryPoint**: 플랫폼별 엔트리 포인트 제공 (main 함수)
- **Window**: 플랫폼 독립적인 윈도우 인터페이스
- **Log**: spdlog 기반 로깅 시스템

### Layer System
- **Layer**: 게임 로직을 계층화하여 관리
- **LayerStack**: 레이어들의 스택 관리, 이벤트 전파
- **ImGuiLayer**: 디버그 UI 레이어

### Event System
- **Event**: 이벤트 베이스 클래스
- **ApplicationEvent**: 앱 라이프사이클 이벤트
- **KeyEvent**: 키보드 입력 이벤트
- **MouseEvent**: 마우스 입력 이벤트
- **WindowEvent**: 윈도우 이벤트 (리사이즈, 종료 등)

### Platform Layer & Renderer
- **GraphicsContext**: 그래픽스 컨텍스트 추상화 인터페이스 (Init, SwapBuffers)
- **OpenGLContext**: OpenGL용 그래픽스 컨텍스트 구현
- **GLFWWindow**: Windows와 macOS에서 창과 그래픽스 컨텍스트를 소유하며 GLFW 콜백을 Hazel 이벤트로 변환
- **GLFWInput**: 같은 GLFW 창에서 키보드와 마우스 상태를 조회
- **Shader**: Sandbox와 Renderer가 사용하는 공통 인터페이스. `Shader::Create`가 OpenGL 백엔드에서 `OpenGLShader`를 생성
- **Input**: 플랫폼 독립적인 입력 인터페이스

### External Dependencies
- **GLFW**: 크로스플랫폼 윈도우 및 입력 관리
- **Glad**: OpenGL 함수 로더
- **ImGui**: 즉시모드 GUI 라이브러리
- **glm**: OpenGL Mathematics 라이브러리
- **spdlog**: 빠른 C++ 로깅 라이브러리
