#pragma once
#include "Simulation.h"
#include <Windows.h>
#include <d3d11.h>

namespace Lifecycle
{
class MainApp final
{
public:
    ~MainApp();
    int run();
private:
    void reset();
    void advance();
    void draw();
    void draw_controls();
    void draw_comparison();
    void draw_performance();
    void draw_popups();
    void open_help(int topic);
    void create_target();
    static LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM w_param, LPARAM l_param);
    HWND m_window = nullptr;
    ID3D11Device* m_device = nullptr;
    ID3D11DeviceContext* m_context = nullptr;
    IDXGISwapChain* m_swap_chain = nullptr;
    ID3D11RenderTargetView* m_target = nullptr;
    bool m_platform_ready = false, m_renderer_ready = false;
    UINT m_resize_width = 0, m_resize_height = 0;
    float m_scale = 1.0f, m_step_seconds = 1.2f;
    double m_last_step = 0.0;
    std::array<Simulation, 3> m_worlds{
        Simulation{Simulation::Mode::immediate, 48, 48},
        Simulation{Simulation::Mode::deferred, 48, 48},
        Simulation{Simulation::Mode::pool, 48, 48}};
    std::array<Simulation::Counters, 3> m_before{};
    std::array<size_t, 3> m_updated{};
    size_t m_phase = 0, m_frame = 0, m_selected_slot = 0;
    int m_help_topic = 0;
    bool m_playing = false, m_burst = false, m_has_requests = false;
    bool m_open_help = false, m_open_slot = false;
};
}
