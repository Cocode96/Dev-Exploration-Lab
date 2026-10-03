#pragma once
#include "Simulation.h"
#include <Windows.h>
#include <array>
#include <chrono>
#include <vector>

namespace Timestep
{
class MainApp final
{
public:
    int run();

private:
    void reset();
    void advance_frame();
    void paint(HDC dc, const RECT& area);
    void key(WPARAM key);
    static LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM w_param, LPARAM l_param);
    HWND m_window = nullptr;
    int m_fps = 144;
    bool m_stall = true;
    bool m_paused = false;
    size_t m_frame = 0;
    std::vector<double> m_frames;
    std::array<Simulation, 3> m_simulations{Simulation(Simulation::Mode::variable), Simulation(Simulation::Mode::fixed), Simulation(Simulation::Mode::interpolated)};
    std::chrono::steady_clock::time_point m_deadline;
};
}
