#include "MainApp.h"
#include "ApplicationContext.h"
#include "DebugUiManager.h"
#include "DlssManager.h"
#include "Renderer.h"
#include "define_render.h"

#include <backends/imgui_impl_win32.h>
#include <filesystem>

namespace Client
{
unique_ptr<MainApp> MainApp::create(HINSTANCE instance, int show_command)
{
    unique_ptr<MainApp> app(new MainApp());
    if (!app->initialize(instance, show_command)) return nullptr;
    return app;
}

MainApp::~MainApp()
{
    m_initialized = false;
    m_context.reset();
    if (m_window) DestroyWindow(m_window);
    if (m_instance) UnregisterClassW(RenderConfig::window_class_name, m_instance);
}

bool MainApp::initialize(HINSTANCE instance, int show_command)
{
    if (!create_main_window(instance, show_command)) return false;
    wchar_t executable_path[32768]{};
    const auto length = GetModuleFileNameW(nullptr, executable_path, 32768);
    if (!length || length >= 32768) return false;
    const auto directory = filesystem::path(executable_path).parent_path();
    m_context = make_unique<Engine::ApplicationContext>();
    if (!m_context->initialize(m_window, RenderConfig::window_width, RenderConfig::window_height, directory))
        return false;
    m_initialized = true;
    return true;
}

bool MainApp::create_main_window(HINSTANCE instance, int show_command)
{
    m_instance = instance;
    ImGui_ImplWin32_EnableDpiAwareness();
    WNDCLASSEXW window_class{};
    window_class.cbSize = sizeof(window_class);
    window_class.lpfnWndProc = window_proc;
    window_class.hInstance = instance;
    window_class.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    window_class.lpszClassName = RenderConfig::window_class_name;
    if (!RegisterClassExW(&window_class) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return false;
    RECT rect{0, 0, static_cast<LONG>(RenderConfig::window_width), static_cast<LONG>(RenderConfig::window_height)};
    AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);
    m_window = CreateWindowExW(0, window_class.lpszClassName, L"DLSS - Render Targets",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, rect.right - rect.left, rect.bottom - rect.top,
        nullptr, nullptr, instance, this);
    if (!m_window) return false;
    ShowWindow(m_window, show_command);
    return true;
}

LRESULT CALLBACK MainApp::window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    auto* app = reinterpret_cast<MainApp*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (message == WM_NCCREATE)
    {
        app = static_cast<MainApp*>(reinterpret_cast<CREATESTRUCTW*>(lparam)->lpCreateParams);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
    }
    if (app && app->m_initialized)
    {
        if (app->m_context->debug_ui_manager().handle_window_message(window, message, wparam, lparam)) return 1;
        if (message == WM_SIZE && wparam != SIZE_MINIMIZED)
            app->m_context->renderer().request_resize(LOWORD(lparam), HIWORD(lparam));
    }
    if (message == WM_CLOSE)
    {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

int MainApp::run()
{
    MSG message{};
    while (message.message != WM_QUIT)
    {
        if (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&message);
            DispatchMessageW(&message);
            continue;
        }
        if (IsIconic(m_window))
        {
            WaitMessage();
            continue;
        }
        update();
        if (!render()) return 1;
    }
    return static_cast<int>(message.wParam);
}

void MainApp::update()
{
    auto& ui = m_context->debug_ui_manager();
    ui.begin_frame();
    ui.render_workspace();
}

bool MainApp::render()
{
    auto& renderer = m_context->renderer();
    auto& ui = m_context->debug_ui_manager();
    if (!renderer.render_input()) return false;
    m_context->dlss_manager().render();
    m_debug_panel.render(*m_context);
    ui.render_log_panel();
    ui.end_frame();
    return renderer.present();
}
}
