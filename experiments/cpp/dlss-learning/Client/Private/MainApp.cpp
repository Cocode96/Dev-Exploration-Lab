#include "MainApp.h"
#include "ApplicationContext.h"
#include "DebugUiManager.h"
#ifndef DLSS_MUSEUM
#include "DlssManager.h"
#endif
#include "Renderer.h"
#include "define_render.h"

#include <backends/imgui_impl_win32.h>
#include <filesystem>
#include <fstream>
#include <string_view>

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
#ifdef DLSS_MUSEUM
    if (wstring_view(GetCommandLineW()).find(L"--verify") != wstring_view::npos) show_command = SW_HIDE;
#endif
    if (!create_main_window(instance, show_command)) return false;
    wchar_t executable_path[32768]{};
    const auto length = GetModuleFileNameW(nullptr, executable_path, 32768);
    if (!length || length >= 32768) return false;
    const auto directory = filesystem::path(executable_path).parent_path();
    m_context = make_unique<Engine::ApplicationContext>();
    if (!m_context->initialize(m_window, RenderConfig::window_width, RenderConfig::window_height, directory))
        return false;
#ifdef DLSS_MUSEUM
    m_debug_panel.initialize(directory);
#endif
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
#ifdef DLSS_MUSEUM
    const wchar_t* title = L"DLSS Museum - 원리 전시관";
#else
    const wchar_t* title = L"DLSS - Render Targets";
#endif
    m_window = CreateWindowExW(0, window_class.lpszClassName, title,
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
#ifdef DLSS_MUSEUM
    const bool verify = wstring_view(GetCommandLineW()).find(L"--verify") != wstring_view::npos;
    unsigned int frame = 0;
#endif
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
#ifdef DLSS_MUSEUM
        if (verify && frame % 4 == 0)
        {
            if (!m_debug_panel.set_verification_case(frame / 4)) return 1;
            m_context->renderer().request_resize(frame % 8 ? 1280 : 960, frame % 8 ? 720 : 540);
        }
#endif
        if (!render()) return 1;
#ifdef DLSS_MUSEUM
        if (m_debug_panel.exit_requested()) PostQuitMessage(0);
        if (verify && frame == 279 && !m_debug_panel.verify_village(*m_context)) return 1;
        if (verify && ++frame == 308)
        {
            wchar_t executable_path[32768]{};
            if (!GetModuleFileNameW(nullptr, executable_path, 32768)) return 1;
            ofstream report(filesystem::path(executable_path).parent_path() / "museum-verification.txt");
            report << "PASS: title, guide, 14 lessons x 4 steps, 12 village settings, GPU depth/motion readback, Catmull-Rom loop, code popup, return, 308 DX11 frames, resize\n";
            report << "PASS: GPU motion diagnostic, 3 resolutions, alternating jitter removed at 0.1/8 px ranges, raw vectors preserved, temporal output stable\n";
            report << "PASS: same-scene jitter A/B, 3 resolutions, off equality, alternating samples, stable reference, first-frame/history-zero equality, frozen UI, lesson transitions\n";
            return report ? 0 : 1;
        }
#endif
    }
    return static_cast<int>(message.wParam);
}

void MainApp::update()
{
    auto& ui = m_context->debug_ui_manager();
    ui.begin_frame();
#ifdef DLSS_MUSEUM
    // Museum uses a dedicated tutorial layout.
#else
    ui.render_workspace();
#endif
}

bool MainApp::render()
{
    auto& renderer = m_context->renderer();
    auto& ui = m_context->debug_ui_manager();
    if (!renderer.render_input()) return false;
#ifndef DLSS_MUSEUM
    m_context->dlss_manager().render();
#endif
#ifdef DLSS_MUSEUM

    if (!m_debug_panel.render(*m_context))
    {
        ui.end_frame();
        return false;
    }
#else
    m_debug_panel.render(*m_context);
    ui.render_log_panel();
#endif
    ui.end_frame();
    return renderer.present();
}
}
