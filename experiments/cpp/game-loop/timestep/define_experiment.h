#pragma once

namespace Timestep
{
inline constexpr double fixed_dt = 1.0 / 120.0;
inline constexpr double duration = 1.2;
inline constexpr double speed = 600.0;
inline constexpr double acceleration = 120.0;
inline constexpr double wall_left = 251.0;
inline constexpr double wall_right = 253.0;
inline constexpr double radius = 2.0;
inline constexpr double stall_start = 0.4;
inline constexpr double stall_duration = 0.1;
inline constexpr double epsilon = 1e-10;
}
