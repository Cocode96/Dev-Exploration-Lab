#pragma once
#include <cstddef>

namespace Lifecycle
{
inline constexpr size_t warmup_frames = 120;
inline constexpr size_t measured_frames = 600;
inline constexpr size_t repeat_count = 3;
inline constexpr size_t burst_period = 60;
}
