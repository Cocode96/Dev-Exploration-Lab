#pragma once
#include <array>
#include <string>

namespace UpdateOrder
{
class Simulation final
{
public:
    enum class Stage { player, animation, weapon, camera };
    enum class Motion { steady, reverse };
    using Order = std::array<Stage, 4>;
    struct Vec2
    {
        double x = 0.0, y = 0.0;
        Vec2 operator+(Vec2 other) const { return {x + other.x, y + other.y}; }
        Vec2 operator-(Vec2 other) const { return {x - other.x, y - other.y}; }
        double length() const;
    };
    struct State
    {
        Vec2 player, socket, weapon, camera;
        int player_frame = 0, animation_frame = 0;
        int weapon_player_frame = 0, weapon_animation_frame = 0, camera_player_frame = 0;
        double player_time = 0.0, animation_time = 0.0;
        double weapon_player_time = 0.0, weapon_animation_time = 0.0, camera_player_time = 0.0;
    };
    struct Errors
    {
        double weapon_world = 0.0, camera_world = 0.0, weapon_screen = 0.0, player_screen = 0.0;
    };
    Simulation(Order order, Motion motion);
    void advance(double dt);
    State reference() const;
    Errors errors() const;
    const State& current() const { return m_state; }
    double elapsed() const { return m_elapsed; }
    int frame() const { return m_frame; }
    static Vec2 player_at(double time, Motion motion);
    static Vec2 socket_at(double time);
    static std::string name(const Order& order);
    static const char* name(Motion motion);
    static bool respects_dependencies(const Order& order);

private:
    Order m_order;
    Motion m_motion;
    State m_state;
    double m_elapsed = 0.0;
    int m_frame = 0;
};
}
