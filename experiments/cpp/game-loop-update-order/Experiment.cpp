#include "Experiment.h"
#include "define_experiment.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <set>
#include <stdexcept>

namespace UpdateOrder
{
using Stage = Simulation::Stage;
using Motion = Simulation::Motion;
using Vec2 = Simulation::Vec2;

std::vector<Simulation::Order> Experiment::orders()
{
    Simulation::Order order{Stage::player, Stage::animation, Stage::weapon, Stage::camera};
    std::vector<Simulation::Order> result;
    do { result.push_back(order); } while (std::next_permutation(order.begin(), order.end()));
    return result;
}

void Experiment::measure(const std::filesystem::path& directory)
{
    std::filesystem::create_directories(directory);
    std::ofstream summary(directory / "summary.csv"), trace(directory / "frames.csv");
    summary.exceptions(std::ios::failbit | std::ios::badbit);
    trace.exceptions(std::ios::failbit | std::ios::badbit);
    summary << std::fixed << std::setprecision(9);
    trace << std::fixed << std::setprecision(9);
    summary << "fps,motion,order,dependencies_satisfied,frames,max_weapon_world_error,rms_weapon_world_error,max_camera_world_error,max_weapon_screen_error,max_player_screen_error,max_weapon_player_lag_frames,max_weapon_animation_lag_frames,max_camera_player_lag_frames,max_source_age_ms\n";
    trace << "fps,motion,order,frame,time_s,player_x,player_y,socket_x,socket_y,weapon_x,weapon_y,camera_x,camera_y,reference_weapon_x,reference_weapon_y,reference_camera_x,reference_camera_y,weapon_world_error,camera_world_error,weapon_screen_error,player_screen_error,weapon_player_frame,weapon_animation_frame,camera_player_frame,weapon_player_age_ms,weapon_animation_age_ms,camera_player_age_ms\n";
    for (const int fps : {30, 60, 144})
    for (const auto motion : {Motion::steady, Motion::reverse})
    for (const auto& order : orders())
    {
        Simulation simulation(order, motion);
        Simulation::Errors maxima;
        double squared_error = 0.0, max_age = 0.0;
        int player_lag = 0, animation_lag = 0, camera_lag = 0;
        for (int frame = 1; frame <= fps; ++frame)
        {
            simulation.advance(1.0 / fps);
            const auto& state = simulation.current();
            const auto reference = simulation.reference();
            const auto error = simulation.errors();
            const double player_age = (simulation.elapsed() - state.weapon_player_time) * 1000.0;
            const double animation_age = (simulation.elapsed() - state.weapon_animation_time) * 1000.0;
            const double camera_age = (simulation.elapsed() - state.camera_player_time) * 1000.0;
            maxima.weapon_world = std::max(maxima.weapon_world, error.weapon_world);
            maxima.camera_world = std::max(maxima.camera_world, error.camera_world);
            maxima.weapon_screen = std::max(maxima.weapon_screen, error.weapon_screen);
            maxima.player_screen = std::max(maxima.player_screen, error.player_screen);
            squared_error += error.weapon_world * error.weapon_world;
            player_lag = std::max(player_lag, frame - state.weapon_player_frame);
            animation_lag = std::max(animation_lag, frame - state.weapon_animation_frame);
            camera_lag = std::max(camera_lag, frame - state.camera_player_frame);
            max_age = std::max({max_age, player_age, animation_age, camera_age});
            trace << fps << ',' << Simulation::name(motion) << ',' << Simulation::name(order) << ',' << frame << ',' << simulation.elapsed() << ','
                << state.player.x << ',' << state.player.y << ',' << state.socket.x << ',' << state.socket.y << ','
                << state.weapon.x << ',' << state.weapon.y << ',' << state.camera.x << ',' << state.camera.y << ','
                << reference.weapon.x << ',' << reference.weapon.y << ',' << reference.camera.x << ',' << reference.camera.y << ','
                << error.weapon_world << ',' << error.camera_world << ',' << error.weapon_screen << ',' << error.player_screen << ','
                << state.weapon_player_frame << ',' << state.weapon_animation_frame << ',' << state.camera_player_frame << ','
                << player_age << ',' << animation_age << ',' << camera_age << '\n';
        }
        summary << fps << ',' << Simulation::name(motion) << ',' << Simulation::name(order) << ',' << Simulation::respects_dependencies(order) << ',' << fps << ','
            << maxima.weapon_world << ',' << std::sqrt(squared_error / fps) << ',' << maxima.camera_world << ','
            << maxima.weapon_screen << ',' << maxima.player_screen << ',' << player_lag << ',' << animation_lag << ',' << camera_lag << ',' << max_age << '\n';
    }
    summary.close(); trace.close();
    std::cout << "Wrote 144 conditions and 11232 frame rows to " << directory << '\n';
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
    const auto near_vec = [](Vec2 a, Vec2 b) { return (a - b).length() < 1e-7; };
    std::set<std::string> unique;
    int valid_orders = 0;
    for (const auto& order : orders())
    {
        unique.insert(Simulation::name(order));
        if (Simulation::respects_dependencies(order)) ++valid_orders;
        const auto index = [&order](Stage stage) { return std::find(order.begin(), order.end(), stage) - order.begin(); };
        const bool old_player = index(Stage::weapon) < index(Stage::player);
        const bool old_animation = index(Stage::weapon) < index(Stage::animation);
        const bool old_camera = index(Stage::camera) < index(Stage::player);
        for (const int fps : {30, 60, 144})
        for (const auto motion : {Motion::steady, Motion::reverse})
        {
            Simulation simulation(order, motion);
            require(near(simulation.errors().weapon_world, 0.0), "Initial attachment is incoherent.");
            for (int frame = 1; frame <= fps; ++frame)
            {
                simulation.advance(1.0 / fps);
                const auto& state = simulation.current();
                const double time = static_cast<double>(frame) / fps;
                const double weapon_player_time = static_cast<double>(frame - old_player) / fps;
                const double weapon_animation_time = static_cast<double>(frame - old_animation) / fps;
                const double camera_player_time = static_cast<double>(frame - old_camera) / fps;
                // Independent closed-form oracle: no Simulation reference/motion helpers.
                const auto position = [motion](double t) -> Vec2
                {
                    return {180.0 * (motion == Motion::reverse ? 0.5 - std::abs(t - 0.5) : t), 0.0};
                };
                const auto socket = [](double t) -> Vec2
                {
                    return {48.0 * std::cos(2.0 * std::numbers::pi * t), 48.0 * std::sin(2.0 * std::numbers::pi * t)};
                };
                require(near_vec(state.player, position(time)), "Player differs from analytical trajectory.");
                require(near_vec(state.socket, socket(time)), "Local pose differs from analytical rotation.");
                require(near_vec(state.weapon, position(weapon_player_time) + socket(weapon_animation_time)), "Weapon source order mismatch.");
                require(near_vec(state.camera, position(camera_player_time) + Vec2{20.0, 12.0}), "Camera source order mismatch.");
                require(state.weapon_player_frame == frame - old_player && state.weapon_animation_frame == frame - old_animation &&
                    state.camera_player_frame == frame - old_camera, "Read version does not match stage order.");
                const auto errors = simulation.errors();
                if (Simulation::respects_dependencies(order))
                    require(near(errors.weapon_world, 0.0) && near(errors.camera_world, 0.0) && near(errors.weapon_screen, 0.0), "Dependency-valid order introduced lag.");
                if (!old_player && old_animation)
                    require(near(errors.weapon_world, 96.0 * std::sin(std::numbers::pi / fps)), "Stale pose error differs from chord length.");
                if (old_player && !old_animation && old_camera)
                    require(near(errors.weapon_screen, 0.0) && near(errors.weapon_world, 180.0 / fps) &&
                        near(errors.player_screen, 180.0 / fps), "Shared translation lag did not cancel only for the weapon on screen.");
            }
            require(near(simulation.elapsed(), 1.0), "Condition duration mismatch.");
        }
    }
    require(unique.size() == 24 && valid_orders == 5, "Expected 24 permutations with 5 dependency-valid orders.");
    const Simulation::Order good{Stage::player, Stage::animation, Stage::weapon, Stage::camera};
    for (const double dt : {0.0, -0.1, 1.1, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity()})
    {
        Simulation simulation(good, Motion::steady);
        bool rejected = false;
        try { simulation.advance(dt); } catch (const std::invalid_argument&) { rejected = true; }
        require(rejected && simulation.frame() == 0, "Invalid dt accepted or mutated state.");
    }
    bool rejected = false;
    try { Simulation invalid({Stage::player, Stage::player, Stage::weapon, Stage::camera}, Motion::steady); }
    catch (const std::invalid_argument&) { rejected = true; }
    require(rejected, "Duplicate stages accepted.");
    std::cout << "PASS: " << checks << " checks across 144 conditions; analytical transforms, source versions, pose lag and screen cancellation.\n";
}
}
