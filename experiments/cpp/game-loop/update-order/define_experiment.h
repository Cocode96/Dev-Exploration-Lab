#pragma once
#include <numbers>

namespace UpdateOrder
{
inline constexpr double duration = 1.0;
inline constexpr double player_speed = 180.0;
inline constexpr double socket_radius = 48.0;
inline constexpr double angular_speed = 2.0 * std::numbers::pi;
inline constexpr double camera_offset_x = 20.0;
inline constexpr double camera_offset_y = 12.0;
inline constexpr double epsilon = 1e-9;
}
