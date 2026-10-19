#pragma once
#include <d3d11.h>
#include <chrono>
#include <filesystem>
#include <future>
#include <vector>
class Experiment final
{
  public:
    struct Asset
    {
        std::vector<unsigned char> pixels;
        unsigned width = 0, height = 0;
        double read_ms = 0, decode_ms = 0;
    };
    struct Stats
    {
        double read_ms = 0, decode_ms = 0, submit_ms = 0, gpu_ms = 0, max_step_ms = 0,
               total_ms = 0;
        size_t uploaded = 0, queries = 0;
        bool gpu_valid = true, complete = false;
    };
    Experiment() = default;
    ~Experiment();
    Experiment(const Experiment &) = delete;
    Experiment &operator=(const Experiment &) = delete;
    static void fixtures(const std::filesystem::path &directory, int count, int size);
    static Asset read_decode(const std::filesystem::path &file);
    static std::vector<Asset> load(const std::filesystem::path &directory, int count);
    void start(ID3D11Device *device, ID3D11DeviceContext *context,
               const std::filesystem::path &directory, int count, bool background,
               double budget_ms);
    void step();
    bool running() const
    {
        return m_running;
    }
    const Stats &stats() const
    {
        return m_stats;
    }
    ID3D11ShaderResourceView *preview() const
    {
        return m_views.empty() ? nullptr : m_views.front();
    }
    static void self_test();
    static void benchmark(const std::filesystem::path &directory);

  private:
    struct Query
    {
        ID3D11Query *begin = nullptr;
        ID3D11Query *end = nullptr;
        ID3D11Query *disjoint = nullptr;
        bool done = false;
    };
    void upload(const Asset &asset);
    void collect();
    void clear();
    ID3D11Device *m_device = nullptr;
    ID3D11DeviceContext *m_context = nullptr;
    std::vector<ID3D11ShaderResourceView *> m_views;
    std::vector<Query> m_queries;
    std::vector<Asset> m_assets;
    std::future<std::vector<Asset>> m_future;
    std::filesystem::path m_directory;
    Stats m_stats;
    std::chrono::steady_clock::time_point m_started;
    int m_count = 0;
    double m_budget = 2;
    bool m_background = false, m_running = false, m_loaded = false;
};
