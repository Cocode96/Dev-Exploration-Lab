#pragma once

#ifdef DLSS_MUSEUM
#include "DlssMuseumPanel.h"
#else
#include "DlssDebugPanel.h"
#endif
#include <Windows.h>
#include <memory>

namespace Engine { class ApplicationContext; }

namespace Client
{
using namespace std;

class MainApp final
{
public:
    static unique_ptr<MainApp> create(HINSTANCE instance, int show_command);
    ~MainApp();
    MainApp(const MainApp&) = delete;
    MainApp& operator=(const MainApp&) = delete;
    int run();

private:
    MainApp() = default;
    bool initialize(HINSTANCE instance, int show_command);
    bool create_main_window(HINSTANCE instance, int show_command);
    void update();
    bool render();
    static LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

    HWND m_window{};
    HINSTANCE m_instance{};
    bool m_initialized{};
    unique_ptr<Engine::ApplicationContext> m_context;
#ifdef DLSS_MUSEUM
    DlssMuseumPanel m_debug_panel;
#else
    DlssDebugPanel m_debug_panel;
#endif
};
}
