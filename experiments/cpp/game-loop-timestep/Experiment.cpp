#include "Experiment.h"
#include "Simulation.h"
#include "define_experiment.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace Timestep
{
std::vector<double> Experiment::schedule(int fps, bool stall)
{
    if (fps <= 0) throw std::invalid_argument("FPS must be positive.");
    std::vector<double> frames;
    double elapsed = 0.0;
    bool injected = false;
    while (elapsed < duration - epsilon)
    {
        double dt = std::min(1.0 / fps, duration - elapsed);
        if (stall && !injected)
        {
            if (elapsed >= stall_start - epsilon)
            {
                dt = stall_duration;
                injected = true;
            }
            else dt = std::min(dt, stall_start - elapsed);
        }
        frames.push_back(dt);
        elapsed += dt;
    }
    return frames;
}

void Experiment::measure(const std::filesystem::path& directory)
{
    std::filesystem::create_directories(directory);
    std::ofstream summary(directory / "summary.csv");
    std::ofstream trace(directory / "frames.csv");
    summary.exceptions(std::ios::failbit | std::ios::badbit);
    trace.exceptions(std::ios::failbit | std::ios::badbit);
    summary << std::fixed << std::setprecision(9);
    trace << std::fixed << std::setprecision(9);
    summary << "fps,stall,mode,frames,steps,elapsed_s,simulated_s,free_x,free_error,accelerated_x,acceleration_error,collision_hit,collision_missed,max_steps_per_frame,max_frame_dt_ms,max_display_age_ms,mean_display_age_ms,display_speed_rms_error\n";
    trace << "fps,stall,mode,frame,dt_s,elapsed_s,simulated_s,steps_this_frame,free_x,display_free_x,accelerated_x,display_accelerated_x,collision_x,display_collision_x,hit,missed,display_age_ms\n";
    for (const int fps : {30, 60, 144})
    for (const bool stall : {false, true})
    for (const auto mode : {Simulation::Mode::variable, Simulation::Mode::fixed, Simulation::Mode::interpolated})
    {
        Simulation simulation(mode);
        const auto frames = schedule(fps, stall);
        int index = 0, max_steps = 0;
        double max_dt = 0.0, max_age = 0.0, age_sum = 0.0, speed_error_sum = 0.0;
        double previous_display = 0.0;
        for (const double dt : frames)
        {
            const int old_steps = simulation.steps();
            simulation.advance(dt);
            const auto& current = simulation.current();
            const auto display = simulation.displayed();
            const double age_ms = (simulation.elapsed() - display.free_x / speed) * 1000.0;
            const double speed_error = (display.free_x - previous_display) / dt - speed;
            // Skip startup: interpolated state deliberately holds the initial position until one tick.
            if (index > 1) speed_error_sum += speed_error * speed_error;
            previous_display = display.free_x;
            max_age = std::max(max_age, age_ms);
            age_sum += age_ms;
            max_dt = std::max(max_dt, dt);
            max_steps = std::max(max_steps, simulation.steps() - old_steps);
            trace << fps << ',' << stall << ',' << Simulation::name(mode) << ',' << ++index << ',' << dt << ','
                << simulation.elapsed() << ',' << simulation.simulated() << ',' << simulation.steps() - old_steps << ','
                << current.free_x << ',' << display.free_x << ',' << current.accelerated_x << ',' << display.accelerated_x << ','
                << current.collision_x << ',' << display.collision_x << ',' << current.hit << ',' << current.missed << ',' << age_ms << '\n';
        }
        const auto& state = simulation.current();
        summary << fps << ',' << stall << ',' << Simulation::name(mode) << ',' << frames.size() << ',' << simulation.steps() << ','
            << simulation.elapsed() << ',' << simulation.simulated() << ',' << state.free_x << ',' << state.free_x - speed * duration << ','
            << state.accelerated_x << ',' << state.accelerated_x - 0.5 * acceleration * duration * duration << ','
            << state.hit << ',' << state.missed << ',' << max_steps << ',' << max_dt * 1000.0 << ',' << max_age << ','
            << age_sum / frames.size() << ',' << std::sqrt(speed_error_sum / (frames.size() - 2)) << '\n';
    }
    summary.close();
    trace.close();
    std::cout << "Wrote 18 conditions to " << directory << '\n';
}

void Experiment::verify()
{
    int checks = 0;
    const auto require = [&checks](bool passed, const char* message)
    {
        if (!passed) throw std::runtime_error(message);
        ++checks;
    };
    const auto near = [](double a, double b) { return std::abs(a - b) < 1e-7; };
    for (const int fps : {30, 60, 144})
    for (const bool stall : {false, true})
    {
        Simulation variable(Simulation::Mode::variable), fixed(Simulation::Mode::fixed), interpolated(Simulation::Mode::interpolated);
        double sum_square_dt = 0.0;
        int stall_frames = 0;
        for (const double dt : schedule(fps, stall))
        {
            sum_square_dt += dt * dt;
            if (near(dt, stall_duration)) ++stall_frames;
            variable.advance(dt); fixed.advance(dt); interpolated.advance(dt);
            require(near(fixed.current().free_x, interpolated.current().free_x) &&
                near(fixed.current().accelerated_x, interpolated.current().accelerated_x) &&
                near(fixed.current().collision_x, interpolated.current().collision_x), "Interpolation modified simulation state.");
            require(fixed.accumulator() >= 0.0 && fixed.accumulator() < fixed_dt, "Accumulator out of range.");
            if (interpolated.elapsed() >= fixed_dt)
                require(near(interpolated.displayed().free_x, speed * (interpolated.elapsed() - fixed_dt)), "Interpolation age differs from one tick.");
        }
        require(stall_frames == (stall ? 1 : 0), "Wrong stall count.");
        require(near(variable.elapsed(), duration), "Unequal elapsed time.");
        require(near(variable.current().free_x, speed * duration) && near(fixed.current().free_x, speed * duration), "Constant speed distance mismatch.");
        require(fixed.steps() == 144, "Fixed tick count mismatch.");
        const double analytic_x = 0.5 * acceleration * duration * duration;
        require(near(variable.current().accelerated_x - analytic_x, 0.5 * acceleration * sum_square_dt), "Euler error does not match analytic prediction.");
        require(near(fixed.current().accelerated_x - analytic_x, 0.5 * acceleration * duration * fixed_dt), "Fixed Euler error mismatch.");
        require(fixed.current().hit && !fixed.current().missed, "Fixed baseline missed the wall.");
        const bool expect_miss = stall || fps == 30;
        require(variable.current().missed == expect_miss && variable.current().hit != expect_miss, "Variable collision result mismatch.");
    }
    Simulation fast(Simulation::Mode::fixed, 6000.0);
    fast.advance(0.1);
    require(fast.current().hit, "Fast positive control should land on the wall at x=250.");
    Simulation too_fast(Simulation::Mode::fixed, 7200.0);
    too_fast.advance(0.1);
    require(too_fast.current().missed && !too_fast.current().hit, "Fixed timestep incorrectly assumed to prevent all tunneling.");
    Simulation small(Simulation::Mode::interpolated);
    small.advance(fixed_dt * 0.5);
    require(small.steps() == 0 && small.displayed().free_x == 0.0, "Startup should hold previous state.");
    small.advance(0.0);
    require(small.steps() == 0, "Zero dt advanced simulation.");
    for (double invalid : {-0.1, 2.0, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity()})
    {
        bool rejected = false;
        try { small.advance(invalid); } catch (const std::invalid_argument&) { rejected = true; }
        require(rejected, "Invalid frame time was accepted.");
    }
    std::cout << "PASS: " << checks << " checks, analytical motion, collision, catch-up, interpolation and invalid dt.\n";
}
}
