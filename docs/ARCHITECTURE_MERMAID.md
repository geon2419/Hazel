# Hazel Game Engine - Architecture (Mermaid Diagrams)

## 1. 전체 프로젝트 구조

```mermaid
graph TB
    subgraph "Hazel Project"
        Sandbox[Sandbox<br/>ConsoleApp]
        Hazel[Hazel Engine<br/>StaticLib]
        Tests[Hazel-Test<br/>ConsoleApp]
    end
    
    subgraph "Third Party Libraries"
        GLFW[GLFW<br/>Window Management]
        Glad[Glad<br/>OpenGL Loader]
        ImGui[ImGui<br/>GUI Framework]
        glm[glm<br/>Math Library]
        spdlog[spdlog<br/>Logging]
    end
    
    subgraph "System"
        OpenGL[OpenGL<br/>Graphics API]
        OS[Operating System<br/>Windows / macOS]
    end
    
    Sandbox -->|Links to| Hazel
    Tests -->|Links to| Hazel
    Hazel -->|Uses| GLFW
    Hazel -->|Uses| Glad
    Hazel -->|Uses| ImGui
    Hazel -->|Uses| glm
    Hazel -->|Uses| spdlog
    Glad -->|Loads| OpenGL
    GLFW -->|Binds to| OpenGL
    GLFW -->|Platform| OS
```

## 2. Hazel 엔진 코어 아키텍처

```mermaid
graph TB
    subgraph "Entry & Core"
        Entry[EntryPoint.h<br/>Main Entry Point]
        App[Application<br/>Core Engine Class]
        Core[Core.h<br/>Macros & Defines]
    end
    
    subgraph "Layer System"
        LayerStack[LayerStack<br/>Layer Manager]
        Layer[Layer<br/>Base Class]
        ImGuiLayer[ImGuiLayer<br/>Debug UI Layer]
    end
    
    subgraph "Window System"
        WindowInt[Window<br/>Interface]
        GLFWWindow[GLFWWindow]
    end

    subgraph "Renderer"
        ContextInt[GraphicsContext<br/>Interface]
        GLContext[OpenGLContext<br/>Implementation]
    end
    
    subgraph "Event System"
        Event[Event<br/>Base Class]
        AppEvent[ApplicationEvent]
        KeyEvent[KeyEvent]
        MouseEvent[MouseEvent]
        WindowEvent[WindowEvent]
    end
    
    subgraph "Input System"
        Input[Input<br/>Interface]
        GLFWInput[GLFWInput]
        KeyCodes[KeyCodes]
        MouseCodes[MouseButtonCodes]
    end
    
    subgraph "Logging"
        Log[Log<br/>spdlog wrapper]
    end
    
    Entry -->|Creates & Runs| App
    App -->|Manages| LayerStack
    App -->|Owns| WindowInt
    App -->|Uses| Log
    LayerStack -->|Contains| Layer
    ImGuiLayer -.->|Inherits| Layer
    GLFWWindow -.->|Implements| WindowInt
    GLFWWindow -->|Owns| ContextInt
    GLContext -.->|Implements| ContextInt
    GLFWInput -.->|Implements| Input
    Input -->|Uses| KeyCodes
    Input -->|Uses| MouseCodes
    
    Event <-.->|Inherits| AppEvent
    Event <-.->|Inherits| KeyEvent
    Event <-.->|Inherits| MouseEvent
    Event <-.->|Inherits| WindowEvent
    
    GLFWWindow -->|Generates| Event
    App -->|Dispatches| Event
    LayerStack -->|Propagates| Event
```

## 3. 이벤트 처리 흐름

```mermaid
sequenceDiagram
    participant OS as Operating System
    participant GLFW as GLFW Library
    participant Win as GLFWWindow
    participant App as Application
    participant Stack as LayerStack
    participant L1 as Layer 1
    participant L2 as Layer N
    
    OS->>GLFW: System Event
    GLFW->>Win: GLFW Callback
    Win->>Win: Create Hazel Event
    Win->>App: OnEvent(event)
    App->>Stack: OnEvent(event)
    
    Note over Stack: Propagate in reverse order
    Stack->>L2: OnEvent(event)
    alt Event Not Handled
        L2-->>Stack: Continue
        Stack->>L1: OnEvent(event)
        L1-->>Stack: Event Handled
    else Event Handled
        L2-->>Stack: Stop Propagation
    end
```

## 4. 애플리케이션 생명주기

```mermaid
stateDiagram-v2
    [*] --> Initialize
    Initialize --> CreateWindow
    CreateWindow --> SetupLayers
    SetupLayers --> GameLoop
    
    state GameLoop {
        [*] --> UpdateLayers
        UpdateLayers --> RenderImGui
        RenderImGui --> PollEvents
        PollEvents --> SwapBuffers
        SwapBuffers --> CheckClose
        CheckClose --> UpdateLayers: Continue
        CheckClose --> [*]: Should Close
    }
    
    GameLoop --> Shutdown
    Shutdown --> [*]
```

## 5. 렌더링 파이프라인

```mermaid
flowchart TD
    Start([Application Run Loop]) --> A{Window Should Close?}
    A -->|No| B[Update All Layers]
    A -->|Yes| End([Shutdown])
    
    B --> C[Begin ImGui Frame]
    C --> D[Render ImGui for Each Layer]
    D --> E[End ImGui Frame]
    E --> F[Render ImGui Draw Data]
    F --> G[Poll Input Events]
    G --> H[Swap Window Buffers]
    H --> A
```

### 셰이더와 그리기 명령

`Shader::Create`가 현재 백엔드에 맞는 `OpenGLShader`를 생성합니다. Sandbox와 Renderer는 구체 타입을 참조하지 않고 `Shader`에 값을 전달합니다. `Sandbox2D`는 `SetFloat4`로 색을 설정하고, `ExampleLayer`는 `SetFloat3`로 색을, `SetInt`로 텍스처 슬롯을 설정합니다.

```mermaid
sequenceDiagram
    participant S as Sandbox2D
    participant R as Renderer
    participant U as Shader
    participant V as VertexArray
    participant C as RenderCommand
    S->>R: BeginScene(camera)
    R->>R: Store view projection in SceneData
    S->>U: Bind()
    S->>U: SetFloat4(u_Color, color)
    S->>R: Submit(shader, vertexArray, transform)
    R->>R: BindSceneShader(shader, transform)
    R->>U: Bind()
    R->>U: SetMat4(u_ViewProjection, viewProjection)
    R->>U: SetMat4(u_Transform, transform)
    R->>V: Bind()
    R->>C: DrawIndexed(vertexArray)
    S->>R: EndScene()
```

## 6. 빌드 시스템

```mermaid
graph LR
    Premake[premake5.lua] -->|vs2022| VS[Visual Studio solution]
    Premake -->|xcode4| Xcode[Xcode workspace]
    VS -->|Windows| Library[Hazel StaticLib<br/>Hazel.lib / libHazel.a]
    Xcode -->|macOS| Library
    Library -->|Linked into| Sandbox[Sandbox ConsoleApp]
    Library -->|Linked into| Tests[Hazel-Test ConsoleApp]
```

## 7. 의존성 그래프

```mermaid
graph TD
    Sandbox[Sandbox Application]
    Hazel[Hazel Engine Library]
    
    subgraph "Rendering"
        GLFW[GLFW]
        Glad[Glad]
        OpenGL[OpenGL]
    end
    
    subgraph "UI"
        ImGui[ImGui]
    end
    
    subgraph "Utilities"
        glm[glm - Math]
        spdlog[spdlog - Logging]
    end
    
    Sandbox -->|links| Hazel
    Hazel -->|uses| GLFW
    Hazel -->|uses| Glad
    Hazel -->|uses| ImGui
    Hazel -->|uses| glm
    Hazel -->|uses| spdlog
    
    GLFW -->|binds| OpenGL
    Glad -->|loads| OpenGL
```

## 8. 클래스 다이어그램 - Core

```mermaid
classDiagram
    class Application {
        -m_Window: unique_ptr~Window~
        -m_Running: bool
        -m_LayerStack: LayerStack
        -m_ImGuiLayer: ImGuiLayer*
        +Run() void
        +OnEvent(Event&) void
        +PushLayer(Scope~Layer~) void
        +PushOverlay(Scope~Layer~) void
        +GetWindow() Window&
        +Get() Application&
    }
    
    class Window {
        <<interface>>
        +OnUpdate() void
        +GetWidth() unsigned int
        +GetHeight() unsigned int
        +SetEventCallback(EventCallbackFn) void
        +SetVSync(bool) void
        +IsVSync() bool
        +GetNativeWindow() void*
        +Create(WindowProps&) unique_ptr~Window~
    }
    
    class GLFWWindow {
        -m_Window: GLFWwindow*
        -m_Data: WindowData
        -m_Context: unique_ptr~GraphicsContext~
        +OnUpdate() void
        +GetWidth() unsigned int
        +GetHeight() unsigned int
        +SetEventCallback(EventCallbackFn) void
        +SetVSync(bool) void
        -Init(WindowProps&) void
        -Shutdown() void
    }

    class GraphicsContext {
        <<interface>>
        +Init() void
        +SwapBuffers() void
    }

    class OpenGLContext {
        -m_WindowHandle: GLFWwindow*
        +Init() void
        +SwapBuffers() void
    }
    
    class Layer {
        <<abstract>>
        #m_DebugName: string
        +OnAttach() void
        +OnDetach() void
        +OnUpdate() void
        +OnImGuiRender() void
        +OnEvent(Event&) void
    }
    
    class LayerStack {
        -m_Layers: Layers
        -m_LayerInsertIndex: size_t
        +PushLayer(Scope~Layer~) Layer*
        +PushOverlay(Scope~Layer~) Layer*
        +PopLayer(Layer*) Scope~Layer~
        +PopOverlay(Layer*) Scope~Layer~
        +begin() iterator
        +end() iterator
    }
    
    class ImGuiLayer {
        +OnAttach() void
        +OnDetach() void
        +OnImGuiRender() void
        +Begin() void
        +End() void
    }
    
    Application --> Window : owns
    Application --> LayerStack : manages
    Window <|.. GLFWWindow : implements
    GLFWWindow *-- GraphicsContext : owns
    Input <|.. GLFWInput : implements
    Shader <|.. OpenGLShader : implements
    Renderer ..> Shader : binds and sets uniforms
    Sandbox2D ..> Shader : sets color
    GraphicsContext <|.. OpenGLContext : implements
    Layer <|-- ImGuiLayer : extends
    LayerStack --> Layer : contains
```

## 9. 클래스 다이어그램 - Event System

```mermaid
classDiagram
    class Event {
        <<abstract>>
        #m_Handled: bool
        +GetEventType() EventType
        +GetName() string
        +GetCategoryFlags() int
        +IsInCategory(EventCategory) bool
        +ToString() string
    }
    
    class WindowCloseEvent {
        +GetEventType() EventType
        +GetName() string
    }
    
    class WindowResizeEvent {
        -m_Width: unsigned int
        -m_Height: unsigned int
        +GetWidth() unsigned int
        +GetHeight() unsigned int
    }
    
    class KeyEvent {
        <<abstract>>
        #m_KeyCode: int
        +GetKeyCode() int
    }
    
    class KeyPressedEvent {
        -m_RepeatCount: int
        +GetRepeatCount() int
    }
    
    class KeyReleasedEvent {
    }
    
    class MouseMovedEvent {
        -m_MouseX: float
        -m_MouseY: float
        +GetX() float
        +GetY() float
    }
    
    class MouseButtonEvent {
        <<abstract>>
        #m_Button: int
        +GetMouseButton() int
    }
    
    class MouseButtonPressedEvent {
    }
    
    class MouseButtonReleasedEvent {
    }
    
    Event <|-- WindowCloseEvent
    Event <|-- WindowResizeEvent
    Event <|-- KeyEvent
    Event <|-- MouseMovedEvent
    Event <|-- MouseButtonEvent
    KeyEvent <|-- KeyPressedEvent
    KeyEvent <|-- KeyReleasedEvent
    MouseButtonEvent <|-- MouseButtonPressedEvent
    MouseButtonEvent <|-- MouseButtonReleasedEvent
```

## 10. 디렉토리 구조

```mermaid
graph TB
    Root[Hazel/]
    
    HazelDir[Hazel/]
    SandboxDir[Sandbox/]
    VendorDir[vendor/]
    BinDir[bin/]
    BinIntDir[bin-int/]
    
    HazelSrc[src/]
    HazelVendor[vendor/]
    
    HazelCore[Hazel/]
    Platform[Platform/]
    
    GLFWDir[GLFW/]
    OpenGLDir[OpenGL/]
    RendererDir[Renderer/]
    Events[Events/]
    ImGuiDir[ImGui/]
    
    Root --> HazelDir
    Root --> SandboxDir
    Root --> VendorDir
    Root --> BinDir
    Root --> BinIntDir
    
    HazelDir --> HazelSrc
    HazelDir --> HazelVendor
    
    HazelSrc --> HazelCore
    HazelSrc --> Platform
    
    HazelCore --> Events
    HazelCore --> ImGuiDir
    HazelCore --> RendererDir
    Platform --> GLFWDir
    Platform --> OpenGLDir
    
    style Root fill:#f9f,stroke:#333,stroke-width:4px
    style HazelDir fill:#bbf,stroke:#333,stroke-width:2px
    style SandboxDir fill:#bfb,stroke:#333,stroke-width:2px
```

## 주요 컴포넌트 상세 설명

### Application (엔진 핵심)
- 엔진의 메인 클래스로 게임 루프를 관리합니다
- 싱글톤 패턴으로 전역 액세스를 제공합니다
- Window, LayerStack, Event System을 통합 관리합니다

### Layer System (계층 시스템)
- 게임 로직을 논리적 계층으로 분리합니다
- 업데이트와 렌더링을 계층별로 관리합니다
- Overlay는 일반 Layer보다 항상 위에 렌더링됩니다

### Event System (이벤트 시스템)
- 이벤트 기반 아키텍처를 구현합니다
- 다양한 입력 및 시스템 이벤트를 처리합니다
- 이벤트는 LayerStack을 통해 역순으로 전파됩니다

### Platform Layer (플랫폼 레이어)
- Windows와 macOS에서 `Platform/GLFW`의 `GLFWWindow`와 `GLFWInput`을 함께 사용합니다.
- `GLFWWindow`가 소유한 `OpenGLContext`는 컨텍스트를 현재 스레드에 연결한 후 GLAD로 함수를 불러옵니다.

### Build System (빌드 시스템)
- Premake5를 사용하여 빌드 설정을 관리합니다
- Debug, Release, Dist 세 가지 빌드 구성을 지원합니다
- Hazel은 정적 라이브러리로 빌드하고 Sandbox와 Hazel-Test에 링크합니다.
