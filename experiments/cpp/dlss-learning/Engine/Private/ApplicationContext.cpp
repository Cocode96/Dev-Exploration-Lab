#include "ApplicationContext.h"
#include "Renderer.h"
#include "DebugUiManager.h"
#include "DlssManager.h"

namespace Engine
{
ApplicationContext::ApplicationContext() = default;
ApplicationContext::~ApplicationContext() = default;

bool ApplicationContext::initialize(HWND window, unsigned int width, unsigned int height,
    const filesystem::path& directory)
{
    // WBOIT와 같은 Context 조립 방식. 역순으로 DLSS, UI, Renderer가 종료된다.
    m_renderer = make_unique<Renderer>();
    m_debug_ui_manager = make_unique<DebugUiManager>();
    m_dlss_manager = make_unique<DlssManager>();
    if (!m_renderer->initialize(*this, window, width, height))
        return false;
    if (!m_debug_ui_manager->initialize(window, m_renderer->device(), m_renderer->device_context()))
        return false;
    m_debug_ui_manager->toggle_language();
    // UI 준비 이후의 셰이더/NGX 오류는 ImGui 로그에 남기고 창을 유지한다.
    if (!m_renderer->create_scene(directory / "Scene.hlsl"))
        return true;
    m_dlss_manager->initialize(*this, directory);
    return true;
}

Renderer& ApplicationContext::renderer() { return *m_renderer; }
DebugUiManager& ApplicationContext::debug_ui_manager() { return *m_debug_ui_manager; }
DlssManager& ApplicationContext::dlss_manager() { return *m_dlss_manager; }
}
