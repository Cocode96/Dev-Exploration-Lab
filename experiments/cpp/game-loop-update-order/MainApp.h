#pragma once
#include "Simulation.h"
#include <Windows.h>
#include <chrono>
#include <vector>

namespace UpdateOrder
{
class MainApp final
{
public:
    int run();
private:
    void reset();
    void select(const std::string& name);
    void advance_frame();
    void key(WPARAM key_code);
    void paint(HDC dc, const RECT& area);
    static LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM w_param, LPARAM l_param);
    HWND m_window = nullptr;
    int m_fps = 30;
    size_t m_order_index = 0;
    Simulation::Motion m_motion = Simulation::Motion::steady;
    bool m_paused = false;
    std::vector<Simulation::Order> m_orders;
    Simulation m_simulation{{Simulation::Stage::player, Simulation::Stage::animation, Simulation::Stage::weapon, Simulation::Stage::camera}, Simulation::Motion::steady};
    std::chrono::steady_clock::time_point m_deadline;
};
}
