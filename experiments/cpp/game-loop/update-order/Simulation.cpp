#include "Simulation.h"
#include "define_experiment.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace UpdateOrder
{
double Simulation::Vec2::length() const { return std::hypot(x, y); }

Simulation::Simulation(Order order, Motion motion) : m_order(order), m_motion(motion)
{
    auto sorted = order;
    std::sort(sorted.begin(), sorted.end());
    if (sorted != Order{Stage::player, Stage::animation, Stage::weapon, Stage::camera})
        throw std::invalid_argument("Each update stage must occur exactly once.");
    m_state = reference();
}

Simulation::Vec2 Simulation::player_at(double time, Motion motion)
{
    const double travel_time = motion == Motion::reverse && time > duration / 2.0 ? duration - time : time;
    return {player_speed * travel_time, 0.0};
}

Simulation::Vec2 Simulation::socket_at(double time)
{
    // A local-space rotating socket. It does not read the player's world transform.
    return {socket_radius * std::cos(angular_speed * time), socket_radius * std::sin(angular_speed * time)};
}

void Simulation::advance(double dt)
{
    if (!std::isfinite(dt) || dt <= 0.0 || m_elapsed + dt > duration + epsilon)
        throw std::invalid_argument("dt must be positive and finite, and total time must not exceed one second.");
    m_elapsed += dt;
    ++m_frame;
    for (const auto stage : m_order)
    {
        switch (stage)
        {
        case Stage::player:
            m_state.player = player_at(m_elapsed, m_motion);
            m_state.player_frame = m_frame;
            m_state.player_time = m_elapsed;
            break;
        case Stage::animation:
            m_state.socket = socket_at(m_elapsed);
            m_state.animation_frame = m_frame;
            m_state.animation_time = m_elapsed;
            break;
        case Stage::weapon:
            m_state.weapon = m_state.player + m_state.socket;
            m_state.weapon_player_frame = m_state.player_frame;
            m_state.weapon_animation_frame = m_state.animation_frame;
            m_state.weapon_player_time = m_state.player_time;
            m_state.weapon_animation_time = m_state.animation_time;
            break;
        case Stage::camera:
            // Instant tracking: no smoothing or intentional follow lag in this experiment.
            m_state.camera = m_state.player + Vec2{camera_offset_x, camera_offset_y};
            m_state.camera_player_frame = m_state.player_frame;
            m_state.camera_player_time = m_state.player_time;
            break;
        }
    }
}

Simulation::State Simulation::reference() const
{
    State result;
    result.player = player_at(m_elapsed, m_motion);
    result.socket = socket_at(m_elapsed);
    result.weapon = result.player + result.socket;
    result.camera = result.player + Vec2{camera_offset_x, camera_offset_y};
    result.player_frame = result.animation_frame = m_frame;
    result.weapon_player_frame = result.weapon_animation_frame = result.camera_player_frame = m_frame;
    result.player_time = result.animation_time = m_elapsed;
    result.weapon_player_time = result.weapon_animation_time = result.camera_player_time = m_elapsed;
    return result;
}

Simulation::Errors Simulation::errors() const
{
    const auto ideal = reference();
    return {(m_state.weapon - ideal.weapon).length(), (m_state.camera - ideal.camera).length(),
        ((m_state.weapon - m_state.camera) - (ideal.weapon - ideal.camera)).length(),
        ((m_state.player - m_state.camera) - (ideal.player - ideal.camera)).length()};
}

std::string Simulation::name(const Order& order)
{
    constexpr std::array<char, 4> labels{'P', 'A', 'W', 'C'};
    std::string result;
    for (const auto stage : order) result += labels.at(static_cast<size_t>(stage));
    return result;
}

const char* Simulation::name(Motion motion) { return motion == Motion::steady ? "steady" : "reverse"; }

bool Simulation::respects_dependencies(const Order& order)
{
    const auto position = [&order](Stage stage) { return std::find(order.begin(), order.end(), stage); };
    return position(Stage::player) < position(Stage::weapon) && position(Stage::animation) < position(Stage::weapon) &&
        position(Stage::player) < position(Stage::camera);
}
}
