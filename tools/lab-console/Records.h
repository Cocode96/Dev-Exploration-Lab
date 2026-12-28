#pragma once
#include "Catalog.h"
#include <string>
#include <utility>
#include <vector>
namespace LabConsole
{
// 문자열 값만 갖는 한 줄 JSON. 순서를 지켜 사람이 읽기 쉽게 남긴다.
class Record final
{
  public:
    void set(const std::string &key, const std::string &value);
    std::string get(const std::string &key) const;
    std::string encode() const;
    static Record decode(const std::string &line);

  private:
    std::vector<std::pair<std::string, std::string>> m_fields;
};
enum class Mark
{
    none,
    stale,
    good,
    bad,
    unsure
};
struct Status
{
    Mark automatic = Mark::none, human = Mark::none;
    Record automatic_record, human_record;
    // 이 빌드의 자동 검사도 사람 판정도 없으면 미검증이다.
    bool unverified() const
    {
        return (automatic == Mark::none || automatic == Mark::stale) &&
               (human == Mark::none || human == Mark::stale);
    }
};
// 덮어쓰지 않고 뒤에 덧붙인다.
class Journal final
{
  public:
    explicit Journal(std::filesystem::path directory);
    void reload();
    void add_automatic(const Record &record);
    void add_verdict(const Record &record);
    void add_expectation(const Record &record);
    Status status(const Item &item) const;
    std::vector<Record> verdicts(const std::string &item) const;
    Record expectation(const std::string &item) const;
    int broken_lines() const
    {
        return m_broken;
    }
    const std::filesystem::path &directory() const
    {
        return m_directory;
    }

  private:
    void append(const char *file, const Record &record, std::vector<Record> &target);
    std::vector<Record> read(const char *file);
    std::filesystem::path m_directory;
    std::vector<Record> m_automatic, m_verdicts, m_expectations;
    int m_broken = 0;
};
std::string automatic_label(const Item &item, const Status &status);
std::string human_label(const Status &status);
std::string stage_label(const Item &item, const Status &status);
std::string local_time();
} // namespace LabConsole
