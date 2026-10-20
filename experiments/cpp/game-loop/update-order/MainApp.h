#pragma once
#include "Simulation.h"
#include <vector>
namespace UpdateOrder
{
class MainApp final
{
public:
    int run();
private:
    void reset();
    void advance_frame();
    void draw();
    int m_fps=30;
    size_t m_order_index=0;
    Simulation::Motion m_motion=Simulation::Motion::steady;
    bool m_paused=true;
    double m_budget=0;
    std::vector<Simulation::Order> m_orders;
    Simulation m_simulation{{Simulation::Stage::player,Simulation::Stage::animation,Simulation::Stage::weapon,Simulation::Stage::camera},Simulation::Motion::steady};
    Simulation m_reference{{Simulation::Stage::player,Simulation::Stage::animation,Simulation::Stage::weapon,Simulation::Stage::camera},Simulation::Motion::steady};
};
}
