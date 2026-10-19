#pragma once
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>
class Experiment final
{
  public:
    struct Input
    {
        int move = 0;
        bool fire = false;
        bool operator==(const Input &) const = default;
    };
    struct State
    {
        int x = 0, velocity = 0, score = 0;
        uint32_t random = 1;
        bool operator==(const State &) const = default;
    };
    struct Recording
    {
        uint32_t seed = 1;
        std::vector<Input> inputs;
    };
    static Recording record(uint32_t seed, int ticks = 240);
    static State tick(State state, Input input);
    static std::vector<State> replay(const Recording &recording, int fps,
                                     bool frame_sampled = false);
    static std::string encode(const Recording &recording);
    static Recording decode(const std::string &text);
    static int first_difference(const std::vector<State> &a,
                                const std::vector<State> &b);
    static void self_test();
    static void benchmark(const std::filesystem::path &directory);
};
