#pragma once

namespace Timestep
{
class Simulation final
{
public:
    enum class Mode { variable, fixed, interpolated };
    struct State
    {
        double free_x = 0.0;
        double accelerated_x = 0.0;
        double velocity = 0.0;
        double collision_x = 0.0;
        bool hit = false;
        bool missed = false;
    };
    explicit Simulation(Mode mode, double movement_speed = 600.0);
    void advance(double dt);
    State displayed() const;
    const State& current() const { return m_current; }
    double elapsed() const { return m_elapsed; }
    double simulated() const { return m_simulated; }
    double accumulator() const { return m_accumulator; }
    int steps() const { return m_steps; }
    static const char* name(Mode mode);

private:
    void step(double dt);
    Mode m_mode;
    double m_speed;
    State m_previous;
    State m_current;
    double m_elapsed = 0.0;
    double m_simulated = 0.0;
    double m_accumulator = 0.0;
    int m_steps = 0;
};
}
