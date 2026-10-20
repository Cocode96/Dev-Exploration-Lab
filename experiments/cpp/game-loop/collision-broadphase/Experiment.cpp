#include "Experiment.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>
using namespace std;
namespace
{
using Clock = chrono::steady_clock;
bool overlap(const Experiment::Box &a, const Experiment::Box &b)
{
    return a.x <= b.x + b.w && b.x <= a.x + a.w && a.y <= b.y + b.h && b.y <= a.y + a.h;
}
uint64_t pair_key(size_t a, size_t b)
{
    return (uint64_t(a) << 32) | uint64_t(b);
}
void check(bool condition)
{
    if (!condition)
        throw runtime_error("Broadphase invariant failed");
}
void validate(const vector<Experiment::Box> &boxes)
{
    if (boxes.size() > 4096)
        throw invalid_argument("Too many boxes");
    for (const auto &b : boxes)
        if (!isfinite(b.x) || !isfinite(b.y) || !isfinite(b.w) || !isfinite(b.h) ||
            b.w < 0 || b.h < 0 || abs(b.x) > 10000 || abs(b.y) > 10000 || b.w > 1024 ||
            b.h > 1024)
            throw invalid_argument("Invalid box");
}
} // namespace
vector<Experiment::Box> Experiment::scene(int count, bool dense, uint32_t seed)
{
    if (count < 0 || count > 4096)
        throw invalid_argument("Count must be 0..4096");
    auto random = [&seed]() {
        seed = seed * 1664525u + 1013904223u;
        return float(seed >> 8) / 16777216.f;
    };
    vector<Box> boxes;
    boxes.reserve(count);
    for (int i = 0; i < count; ++i)
    {
        float w = 4 + random() * 20, h = 4 + random() * 20;
        float span = dense ? 180.f : 960.f;
        boxes.push_back({20 + random() * span, 20 + random() * span, w, h});
    }
    return boxes;
}
Experiment::Result Experiment::naive(const vector<Box> &boxes)
{
    validate(boxes);
    const auto start = Clock::now();
    Result result;
    for (size_t a = 0; a < boxes.size(); ++a)
        for (size_t b = a + 1; b < boxes.size(); ++b)
        {
            result.candidates.push_back(pair_key(a, b));
            if (overlap(boxes[a], boxes[b]))
                result.hits.push_back(pair_key(a, b));
        }
    result.milliseconds = chrono::duration<double, milli>(Clock::now() - start).count();
    return result;
}
Experiment::Result Experiment::grid(const vector<Box> &boxes, float cell)
{
    validate(boxes);
    if (!isfinite(cell) || cell < 16 || cell > 256)
        throw invalid_argument("Cell must be 16..256");
    const auto start = Clock::now();
    Result result;
    map<pair<int, int>, vector<size_t>> buckets;
    for (size_t i = 0; i < boxes.size(); ++i)
    {
        const auto &b = boxes[i];
        const int x0 = int(floor(b.x / cell)), x1 = int(floor((b.x + b.w) / cell));
        const int y0 = int(floor(b.y / cell)), y1 = int(floor((b.y + b.h) / cell));
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x)
            {
                buckets[{x, y}].push_back(i);
                ++result.memberships;
            }
    }
    for (const auto &[key, ids] : buckets)
    {
        (void)key;
        for (size_t a = 0; a < ids.size(); ++a)
            for (size_t b = a + 1; b < ids.size(); ++b)
                result.candidates.push_back(pair_key(ids[a], ids[b]));
    }
    sort(result.candidates.begin(), result.candidates.end());
    result.candidates.erase(unique(result.candidates.begin(), result.candidates.end()),
                            result.candidates.end());
    for (auto key : result.candidates)
        if (overlap(boxes[size_t(key >> 32)], boxes[size_t(key & 0xffffffffu)]))
            result.hits.push_back(key);
    result.milliseconds = chrono::duration<double, milli>(Clock::now() - start).count();
    return result;
}
void Experiment::self_test()
{
    size_t cases = 0;
    for (int n : {0, 1, 2, 32, 256, 1024})
        for (bool dense : {false, true})
            for (uint32_t seed : {1u, 17u, 99u})
                for (float cell : {16.f, 32.f, 64.f, 256.f})
                {
                    const auto b = scene(n, dense, seed);
                    auto a = naive(b), g = grid(b, cell);
                    check(a.hits == g.hits);
                    check(g.candidates.size() <= a.candidates.size());
                    ++cases;
                }
    const vector<Box> edge{{-16, -16, 16, 16},
                           {0, 0, 0, 0},
                           {0, 0, 64, 64},
                           {64, 64, 1, 1},
                           {100, 100, 4, 4}};
    const vector<uint64_t> expected{pair_key(0, 1), pair_key(0, 2), pair_key(1, 2),
                                    pair_key(2, 3)};
    check(naive(edge).hits == expected);
    check(grid(edge, 16).hits == expected);
    bool rejected = false;
    try
    {
        grid(edge, 0);
    }
    catch (const invalid_argument &)
    {
        rejected = true;
    }
    check(rejected);
    cout << "PASS: " << cases
         << " scene comparisons, explicit boundary/negative/zero-size collisions, "
            "invalid cell.\n";
}
void Experiment::benchmark(const filesystem::path &directory)
{
    filesystem::create_directories(directory);
    ofstream out(directory / "summary.csv");
    out.exceptions(ios::badbit | ios::failbit);
    out << "count,dense,cell,trial,all_pairs,grid_candidates,hits,equal,naive_ms,grid_"
           "ms,memberships\n";
    for (int n : {128, 512, 2048})
        for (bool dense : {false, true})
            for (float cell : {16.f, 64.f, 128.f})
            {
                const auto b = scene(n, dense, 42);
                (void)naive(b);
                (void)grid(b, cell);
                for (int trial = 0; trial < 5; ++trial)
                {
                    Result a, g;
                    if (trial % 2)
                    {
                        g = grid(b, cell);
                        a = naive(b);
                    }
                    else
                    {
                        a = naive(b);
                        g = grid(b, cell);
                    }
                    check(a.hits == g.hits);
                    out << n << ',' << dense << ',' << cell << ',' << trial << ','
                        << a.candidates.size() << ',' << g.candidates.size() << ','
                        << a.hits.size() << ",1," << a.milliseconds << ','
                        << g.milliseconds << ',' << g.memberships << '\n';
                }
            }
    cout << "PASS: 90 measured comparisons, exact collision sets match.\n";
}
