#include "Simulation.h"
#include "define_experiment.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace Timestep
{
Simulation::Simulation(Mode mode, double movement_speed) : m_mode(mode), m_speed(movement_speed) {}

void Simulation::step(double dt)
{
    m_previous = m_current;
    m_current.free_x += m_speed * dt;
    // Semi-implicit Euler intentionally exposes timestep-dependent integration error.
    m_current.velocity += acceleration * dt;
    m_current.accelerated_x += m_current.velocity * dt;
    if (!m_current.hit)
    {
        const double old_x = m_current.collision_x;
        m_current.collision_x += m_speed * dt;
        // Endpoint overlap only. No sweep/CCD; all three modes use the same test.
        if (m_current.collision_x + radius >= wall_left &&
            m_current.collision_x - radius <= wall_right)
        {
            m_current.hit = true;
            m_current.collision_x = wall_left - radius;
        }
        else if (old_x + radius < wall_left && m_current.collision_x - radius > wall_right)
        {
            m_current.missed = true;
        }
    }
    m_simulated += dt;
    ++m_steps;
}

void Simulation::advance(double dt)
{
    if (!std::isfinite(dt) || dt < 0.0 || dt > duration + epsilon)
        throw std::invalid_argument("Frame dt must be finite and within [0, 1.2] seconds.");
    if (dt == 0.0) return;
    m_elapsed += dt;
    if (m_mode == Mode::variable)
    {
        step(dt);
        return;
    }
    m_accumulator += dt;
    while (m_accumulator + epsilon >= fixed_dt)
    {
        step(fixed_dt);
        m_accumulator = std::max(0.0, m_accumulator - fixed_dt);
    }
}

Simulation::State Simulation::displayed() const
{
    if (m_mode != Mode::interpolated) return m_current;
    const double alpha = std::clamp(m_accumulator / fixed_dt, 0.0, 1.0);
    State result = m_current;
    result.free_x = std::lerp(m_previous.free_x, m_current.free_x, alpha);
    result.accelerated_x = std::lerp(m_previous.accelerated_x, m_current.accelerated_x, alpha);
    result.collision_x = std::lerp(m_previous.collision_x, m_current.collision_x, alpha);
    return result;
}

const char* Simulation::name(Mode mode)
{
    switch (mode)
    {
    case Mode::variable: return "variable";
    case Mode::fixed: return "fixed";
    default: return "interpolated";
    }
}
}
