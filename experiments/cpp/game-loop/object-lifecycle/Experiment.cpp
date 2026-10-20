#include "Experiment.h"
#include "define_experiment.h"
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

namespace Lifecycle
{
namespace
{
using Clock = std::chrono::steady_clock;
using Mode = Simulation::Mode;
constexpr std::array modes{Mode::immediate, Mode::deferred, Mode::pool};
double microseconds(Clock::time_point start, Clock::time_point end)
{
    return std::chrono::duration<double, std::micro>(end - start).count();
}
void require(bool condition, const char* message)
{
    if (!condition) throw std::runtime_error(message);
}
std::ofstream output(const std::filesystem::path& path)
{
    std::ofstream stream(path);
    stream.exceptions(std::ios::badbit | std::ios::failbit);
    stream << std::fixed << std::setprecision(3);
    return stream;
}
double percentile(std::vector<double> values, size_t percentage)
{
    std::sort(values.begin(), values.end());
    return values.at((values.size() * percentage + 99) / 100 - 1);
}
}

Experiment::Frame Experiment::step(Simulation& simulation, size_t frame, size_t count, Workload workload)
{
    Frame result;
    result.replacements = workload == Workload::steady ? count / 16 : (frame % burst_period == 0 ? count : 0);
    const auto start = Clock::now();
    simulation.begin_frame();
    const auto snapshot_end = Clock::now();
    const auto& handles = simulation.snapshot();
    for (size_t index = 0; index < result.replacements; ++index)
        require(simulation.destroy(handles.at((frame * 997 + index) % count)), "Valid destroy rejected.");
    for (size_t index = 0; index < result.replacements; ++index)
        require(simulation.spawn(), "Replacement spawn rejected.");
    const auto requests_end = Clock::now();
    simulation.update_snapshot();
    const auto update_end = Clock::now();
    simulation.commit();
    const auto commit_end = Clock::now();
    result.snapshot_us = microseconds(start, snapshot_end);
    result.requests_us = microseconds(snapshot_end, requests_end);
    result.update_us = microseconds(requests_end, update_end);
    result.commit_us = microseconds(update_end, commit_end);
    result.total_us = microseconds(start, commit_end);
    // Validation and CSV output are deliberately outside the timed region.
    result.checksum = simulation.checksum();
    require(simulation.counters().active == count && simulation.counters().stored == count, "Count differs after commit.");
    require(simulation.pending_deletes() == 0 && simulation.pending_spawns() == 0, "Pending commands remain.");
    return result;
}

void Experiment::verify()
{
    for (const auto mode : modes)
    {
        Simulation simulation(mode, 2, 2);
        simulation.begin_frame();
        const auto stale = simulation.snapshot()[0];
        const auto survivor = simulation.snapshot()[1];
        require(!simulation.spawn(), "Full capacity must reject spawn.");
        require(simulation.destroy(stale), "First destroy failed.");
        require(!simulation.resolve(stale), "Logical death must invalidate immediately.");
        require(!simulation.destroy(stale), "Duplicate destroy accepted.");
        require(!simulation.destroy({99, 1}), "Out of range handle accepted.");
        require(simulation.counters().stored == (mode == Mode::immediate ? 1U : 2U), "Wrong reclamation boundary.");
        require(simulation.spawn(), "Replacement rejected.");
        require(!simulation.spawn(), "Reserved capacity exceeded.");
        require(!simulation.resolve(stale), "Reused slot resurrected stale handle.");
        simulation.update_snapshot();
        require(simulation.resolve(survivor)->ticks == 1, "Survivor skipped or updated twice.");
        simulation.commit();
        simulation.commit(); // Empty commits are harmless.
        require(!simulation.resolve(stale), "Stale handle resolves after commit.");
        simulation.begin_frame();
        size_t newborns = 0;
        for (const auto handle : simulation.snapshot())
        {
            const auto* entity = simulation.resolve(handle);
            require(entity != nullptr, "Live handle rejected.");
            if (entity->id == 3)
            {
                ++newborns;
                require(entity->ticks == 0 && entity->payload[0] == 3 && entity->payload[12] == 3, "Newborn state not reset or updated too soon.");
            }
        }
        require(newborns == 1, "Replacement missing.");
        simulation.update_snapshot();
        for (const auto handle : simulation.snapshot())
            require(simulation.resolve(handle)->ticks >= 1, "Newborn did not join next frame.");
        require(simulation.counters().allocations == (mode == Mode::pool ? 0U : 3U), "Heap allocation counter wrong.");
        require(simulation.counters().frees == (mode == Mode::pool ? 0U : 1U), "Heap free counter wrong.");
    }
    for (const auto workload : {Workload::steady, Workload::burst})
    {
        std::vector<uint64_t> expected;
        for (const auto mode : modes)
        {
            Simulation simulation(mode, 64, 64);
            for (size_t frame = 0; frame < 240; ++frame)
            {
                const auto value = step(simulation, frame, 64, workload);
                if (mode == Mode::immediate) expected.push_back(value.checksum);
                else require(value.checksum == expected[frame], "Cross-mode frame state differs.");
            }
        }
    }
    bool rejected = false;
    try { Simulation invalid(Mode::pool, 0, 0); } catch (const std::invalid_argument&) { rejected = true; }
    require(rejected, "Zero capacity accepted.");
    Simulation boundary(Mode::deferred, 1, 0);
    require(boundary.spawn(), "Empty deferred spawn rejected.");
    rejected = false;
    try { boundary.begin_frame(); } catch (const std::logic_error&) { rejected = true; }
    require(rejected, "Missing commit was silently accepted.");
    boundary.commit();
    std::cout << "PASS: capacity, deferred reservation, logical death, duplicate/out-of-range/stale handles, snapshot iteration, newborn timing, pool reset, counters, phase guard; 1440 cross-mode frames.\n";
}

void Experiment::measure(const std::filesystem::path& directory)
{
    std::filesystem::create_directories(directory);
    auto summary = output(directory / "summary.csv");
    auto frames = output(directory / "frames.csv");
    summary << "mode,workload,count,repeat,execution_order,frames,initialization_us,reserved_bytes,peak_entity_bytes,entity_allocations,entity_frees,rejected_spawns,rejected_destroys,p50_us,p95_us,p99_us,max_us,mean_requests_us,mean_commit_us,final_checksum\n";
    frames << "mode,workload,count,repeat,frame,replacements,snapshot_us,requests_us,update_us,commit_us,total_us,checksum\n";
    for (const size_t count : {512U, 8192U})
    {
        for (const auto workload : {Workload::steady, Workload::burst})
        {
            const char* workload_name = workload == Workload::steady ? "steady" : "burst";
            for (size_t repeat = 0; repeat < repeat_count; ++repeat)
            {
                std::vector<uint64_t> expected;
                for (size_t order = 0; order < modes.size(); ++order)
                {
                    const auto mode = modes[(repeat + order) % modes.size()];
                    const auto init_start = Clock::now();
                    Simulation simulation(mode, count, count);
                    const auto init_end = Clock::now();
                    for (size_t frame = 0; frame < warmup_frames; ++frame) step(simulation, frame, count, workload);
                    const auto before = simulation.counters();
                    std::vector<Frame> measured;
                    measured.reserve(measured_frames);
                    for (size_t frame = 0; frame < measured_frames; ++frame)
                    {
                        const auto value = step(simulation, warmup_frames + frame, count, workload);
                        measured.push_back(value);
                        if (order == 0) expected.push_back(value.checksum);
                        else require(value.checksum == expected[frame], "Measured frame differs across modes.");
                    }
                    const auto after = simulation.counters();
                    std::vector<double> totals;
                    double request_sum = 0, commit_sum = 0;
                    for (size_t frame = 0; frame < measured.size(); ++frame)
                    {
                        const auto& value = measured[frame];
                        totals.push_back(value.total_us);
                        request_sum += value.requests_us;
                        commit_sum += value.commit_us;
                        frames << Simulation::name(mode) << ',' << workload_name << ',' << count << ',' << repeat << ',' << frame << ','
                            << value.replacements << ',' << value.snapshot_us << ',' << value.requests_us << ',' << value.update_us << ','
                            << value.commit_us << ',' << value.total_us << ',' << value.checksum << '\n';
                    }
                    summary << Simulation::name(mode) << ',' << workload_name << ',' << count << ',' << repeat << ',' << order << ',' << measured.size() << ','
                        << microseconds(init_start, init_end) << ',' << simulation.reserved_bytes() << ',' << after.peak_stored * sizeof(Simulation::Entity) << ','
                        << after.allocations - before.allocations << ',' << after.frees - before.frees << ',' << after.rejected_spawns << ',' << after.rejected_destroys << ','
                        << percentile(totals, 50) << ',' << percentile(totals, 95) << ',' << percentile(totals, 99) << ',' << *std::max_element(totals.begin(), totals.end()) << ','
                        << request_sum / measured_frames << ',' << commit_sum / measured_frames << ',' << measured.back().checksum << '\n';
                }
            }
        }
    }
    summary.close();
    frames.close();
    std::cout << "PASS: 36 conditions, 21600 measured frames, identical per-frame states across modes; CSV saved.\n";
}
}
