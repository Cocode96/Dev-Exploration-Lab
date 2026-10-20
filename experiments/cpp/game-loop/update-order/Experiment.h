#pragma once
#include "Simulation.h"
#include <filesystem>
#include <vector>

namespace UpdateOrder
{
class Experiment final
{
public:
    static std::vector<Simulation::Order> orders();
    static void measure(const std::filesystem::path& directory);
    static void verify();
};
}
