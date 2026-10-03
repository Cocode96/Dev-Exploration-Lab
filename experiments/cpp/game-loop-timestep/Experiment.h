#pragma once
#include <filesystem>
#include <vector>

namespace Timestep
{
class Experiment final
{
public:
    static std::vector<double> schedule(int fps, bool stall);
    static void measure(const std::filesystem::path& directory);
    static void verify();
};
}
