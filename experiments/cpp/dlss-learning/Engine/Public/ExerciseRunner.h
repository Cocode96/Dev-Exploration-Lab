#pragma once

#include <Windows.h>
#include <array>
#include <filesystem>
#include <string>
#include <vector>

namespace Engine
{
using namespace std;

// 편집 코드는 사용자 폴더에 보관하고, 별도 프로세스에서 컴파일/검사한다.
class ExerciseRunner final
{
  public:
    ExerciseRunner() = default;
    ~ExerciseRunner();
    ExerciseRunner(const ExerciseRunner &) = delete;
    ExerciseRunner &operator=(const ExerciseRunner &) = delete;
    void initialize(const filesystem::path &directory);
    string load_code(int room) const;
    bool save_code(int room, const string &code);
    bool start(int room, const string &code, const vector<array<float, 6>> &inputs);
    void poll();
    void cancel();
    bool running() const
    {
        return m_process != nullptr;
    }
    bool passed() const
    {
        return m_passed;
    }
    bool finished() const
    {
        return m_finished;
    }
    int room() const
    {
        return m_room;
    }
    const string &report() const
    {
        return m_report;
    }
    const vector<float> &output() const
    {
        return m_output;
    }
    const filesystem::path &draft_directory() const
    {
        return m_draft_directory;
    }

  private:
    filesystem::path m_directory;
    filesystem::path m_draft_directory;
    filesystem::path m_run_directory;
    HANDLE m_process{};
    HANDLE m_job{};
    ULONGLONG m_start_time{};
    int m_room{};
    bool m_passed{};
    bool m_finished{};
    string m_report;
    vector<float> m_output;
};
} // namespace Engine
