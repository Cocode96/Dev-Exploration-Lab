#include "Experiment.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace std;
namespace
{
void check(bool value)
{
    if (!value)
        throw runtime_error("Replay invariant failed");
}
uint32_t checksum(const Experiment::Recording &r)
{
    uint32_t hash = 2166136261u;
    auto byte = [&](uint32_t v) {
        for (int i = 0; i < 4; ++i)
        {
            hash ^= (v >> (i * 8)) & 255;
            hash *= 16777619u;
        }
    };
    byte(r.seed);
    byte(uint32_t(r.inputs.size()));
    for (auto i : r.inputs)
    {
        byte(uint32_t(i.move));
        byte(i.fire ? 1u : 0u);
    }
    return hash;
}
void validate(const Experiment::Recording &r)
{
    if (r.inputs.empty() || r.inputs.size() > 6000)
        throw invalid_argument("Recording requires 1..6000 ticks");
    for (auto i : r.inputs)
        if (i.move < -1 || i.move > 1)
            throw invalid_argument("Invalid movement");
}
} // namespace
Experiment::Recording Experiment::record(uint32_t seed, int ticks)
{
    if (ticks < 1 || ticks > 6000)
        throw invalid_argument("Ticks must be 1..6000");
    Recording r;
    r.seed = seed;
    for (int i = 0; i < ticks; ++i)
        r.inputs.push_back({((i / 37) % 3) - 1, (i % 17) == 0});
    return r;
}
Experiment::State Experiment::tick(State state, Input input)
{
    state.velocity = clamp(state.velocity + input.move, -8, 8);
    if (!input.move)
        state.velocity -= state.velocity > 0 ? 1 : (state.velocity < 0 ? -1 : 0);
    state.x = clamp(state.x + state.velocity, -450, 450);
    if (input.fire)
    {
        state.random = state.random * 1664525u + 1013904223u;
        state.score += int((state.random >> 24) % 10) + 1;
    }
    return state;
}
vector<Experiment::State> Experiment::replay(const Recording &recording, int fps,
                                             bool frame_sampled)
{
    validate(recording);
    if (fps < 1 || fps > 1000)
        throw invalid_argument("FPS must be 1..1000");
    State state;
    state.random = recording.seed;
    vector<State> result;
    result.reserve(recording.inputs.size());
    size_t current = 0;
    int frame = 0;
    while (current < recording.inputs.size())
    {
        const size_t end =
            min(recording.inputs.size(), size_t((int64_t(++frame) * 120) / fps));
        const Input sampled = recording.inputs[current];
        while (current < end)
        {
            const Input input = frame_sampled ? sampled : recording.inputs[current];
            state = tick(state, input);
            result.push_back(state);
            ++current;
        }
    }
    return result;
}
string Experiment::encode(const Recording &r)
{
    validate(r);
    ostringstream out;
    out << "INPUT_REPLAY 1 " << r.seed << ' ' << r.inputs.size() << ' ' << checksum(r)
        << '\n';
    for (size_t i = 0; i < r.inputs.size(); ++i)
        out << i << ' ' << r.inputs[i].move << ' ' << r.inputs[i].fire << '\n';
    return out.str();
}
Experiment::Recording Experiment::decode(const string &text)
{
    if (text.size() > 200000)
        throw invalid_argument("Recording too large");
    istringstream in(text);
    string magic;
    int version = 0;
    uint64_t seed = 0, hash = 0;
    size_t count = 0;
    if (!(in >> magic >> version >> seed >> count >> hash) || magic != "INPUT_REPLAY" ||
        version != 1 || seed > UINT32_MAX || hash > UINT32_MAX || count < 1 ||
        count > 6000)
        throw invalid_argument("Invalid replay header");
    Recording r;
    r.seed = uint32_t(seed);
    for (size_t i = 0; i < count; ++i)
    {
        size_t index = 0;
        int move = 0, fire = 0;
        if (!(in >> index >> move >> fire) || index != i || move < -1 || move > 1 ||
            (fire != 0 && fire != 1))
            throw invalid_argument("Invalid replay tick");
        r.inputs.push_back({move, fire == 1});
    }
    string extra;
    if (in >> extra)
        throw invalid_argument("Unexpected replay data");
    if (checksum(r) != hash)
        throw invalid_argument("Replay checksum mismatch");
    return r;
}
int Experiment::first_difference(const vector<State> &a, const vector<State> &b)
{
    for (size_t i = 0; i < min(a.size(), b.size()); ++i)
        if (!(a[i] == b[i]))
            return int(i);
    return a.size() == b.size() ? -1 : int(min(a.size(), b.size()));
}
void Experiment::self_test()
{
    State s;
    s = tick(s, {1, true});
    check(s.x == 1 && s.velocity == 1 && s.random == 1015568748u &&
          s.score == 1 + int((1015568748u >> 24) % 10));
    size_t cases = 0;
    for (uint32_t seed : {0u, 1u, 42u, UINT32_MAX})
        for (int n : {1, 37, 240, 6000})
        {
            auto r = record(seed, n);
            auto parsed = decode(encode(r));
            check(parsed.seed == r.seed && parsed.inputs == r.inputs);
            auto reference = replay(r, 120);
            for (int fps : {1, 30, 60, 144, 1000})
            {
                check(first_difference(reference, replay(parsed, fps)) == -1);
                ++cases;
            }
        }
    auto original = record(42);
    auto changed = original;
    changed.inputs[100].fire = !changed.inputs[100].fire;
    check(first_difference(replay(original, 120), replay(changed, 60)) == 100);
    check(first_difference(replay(original, 120), replay(original, 30, true)) >= 0);
    for (const auto &bad : {string("garbage"), encode(original) + "extra",
                            encode(original).substr(0, 50)})
    {
        bool rejected = false;
        try
        {
            (void)decode(bad);
        }
        catch (const invalid_argument &)
        {
            rejected = true;
        }
        check(rejected);
    }
    auto bad = encode(original);
    bad[bad.find("\n0 ") + 3] = '1';
    bool rejected = false;
    try
    {
        (void)decode(bad);
    }
    catch (const invalid_argument &)
    {
        rejected = true;
    }
    check(rejected);
    cout << "PASS: " << cases
         << " exact per-tick replay comparisons, format/checksum rejection, first "
            "divergence at tick 100.\n";
}
void Experiment::benchmark(const filesystem::path &directory)
{
    filesystem::create_directories(directory);
    ofstream out(directory / "summary.csv");
    out.exceptions(ios::badbit | ios::failbit);
    out << "seed,fps,ticks,tick_replay_equal,first_tick_difference,frame_sampled_first_"
           "difference,final_x,final_score\n";
    for (uint32_t seed : {1u, 42u, 123u})
    {
        auto r = record(seed, 600);
        ofstream file(directory / ("recording-" + to_string(seed) + ".txt"));
        file.exceptions(ios::badbit | ios::failbit);
        file << encode(r);
        file.close();
        ifstream input(directory / ("recording-" + to_string(seed) + ".txt"));
        string data((istreambuf_iterator<char>(input)), {});
        auto loaded = decode(data);
        auto expected = replay(r, 120);
        for (int fps : {30, 60, 144})
        {
            auto actual = replay(loaded, fps);
            const int delta = first_difference(expected, actual);
            check(delta == -1);
            out << seed << ',' << fps << ",600,1," << delta << ','
                << first_difference(expected, replay(loaded, fps, true)) << ','
                << actual.back().x << ',' << actual.back().score << '\n';
        }
    }
    cout << "PASS: 9 conditions, on-disk replay round trip and exact state "
            "comparison.\n";
}
