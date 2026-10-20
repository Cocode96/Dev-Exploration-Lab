#pragma once
#include "Simulation.h"
#include <array>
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
    void draw();
    int m_fps=144;
    bool m_stall=true, m_paused=true;
    size_t m_frame=0;
    double m_budget=0;
    std::vector<double> m_frames;
    std::array<int,3> m_steps_this_frame{};
    std::array<Simulation,3> m_simulations{Simulation(Simulation::Mode::variable),Simulation(Simulation::Mode::fixed),Simulation(Simulation::Mode::interpolated)};
};
}
