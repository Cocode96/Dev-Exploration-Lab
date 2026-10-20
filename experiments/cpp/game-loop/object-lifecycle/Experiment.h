#pragma once
#include "Simulation.h"
#include <filesystem>

namespace Lifecycle
{
class Experiment final
{
public:
    enum class Workload { steady, burst };
    struct Frame
    {
        double snapshot_us = 0, requests_us = 0, update_us = 0, commit_us = 0, total_us = 0;
        uint64_t checksum = 0;
        size_t replacements = 0;
    };
    static Frame step(Simulation& simulation, size_t frame, size_t count, Workload workload);
    static void measure(const std::filesystem::path& directory);
    static void verify();
};
}
