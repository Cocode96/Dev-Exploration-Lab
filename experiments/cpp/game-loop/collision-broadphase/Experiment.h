#pragma once
#include <cstdint>
#include <filesystem>
#include <vector>
class Experiment final
{
  public:
    struct Box
    {
        float x, y, w, h;
    };
    struct Result
    {
        std::vector<uint64_t> candidates, hits;
        double milliseconds = 0;
        size_t memberships = 0;
    };
    static std::vector<Box> scene(int count, bool dense, uint32_t seed);
    static Result naive(const std::vector<Box> &boxes);
    static Result grid(const std::vector<Box> &boxes, float cell);
    static void self_test();
    static void benchmark(const std::filesystem::path &directory);
};
