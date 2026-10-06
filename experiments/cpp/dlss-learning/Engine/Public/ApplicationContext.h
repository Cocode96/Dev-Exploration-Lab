#pragma once

#include <Windows.h>
#include <filesystem>
#include <memory>

namespace Engine
{
using namespace std;

class Renderer;
class DebugUiManager;
class DlssManager;

class ApplicationContext final
{
public:
    ApplicationContext();
    ~ApplicationContext();
    ApplicationContext(const ApplicationContext&) = delete;
    ApplicationContext& operator=(const ApplicationContext&) = delete;

    bool initialize(HWND window, unsigned int width, unsigned int height, const filesystem::path& directory);
    Renderer& renderer();
    DebugUiManager& debug_ui_manager();
#ifndef DLSS_MUSEUM
    DlssManager& dlss_manager();
#endif

private:
    unique_ptr<Renderer> m_renderer;
    unique_ptr<DebugUiManager> m_debug_ui_manager;
#ifndef DLSS_MUSEUM
    unique_ptr<DlssManager> m_dlss_manager;
#endif
};
}
