#include "Records.h"
#include <Windows.h>
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <stdexcept>
namespace LabConsole
{
using namespace std;
namespace fs = std::filesystem;
namespace
{
constexpr char automatic_file[] = "auto-checks.jsonl";
constexpr char verdict_file[] = "verdicts.jsonl";
constexpr char expectation_file[] = "expectations.jsonl";
string quote(const string &text)
{
    string out = "\"";
    for (const char c : text)
    {
        if (c == '"' || c == '\\')
            (out += '\\') += c;
        else if (c == '\n')
            out += "\\n";
        else if (c == '\r')
            out += "\\r";
        else if (c == '\t')
            out += "\\t";
        else if (static_cast<unsigned char>(c) < 0x20)
        {
            char buffer[8]{};
            snprintf(buffer, sizeof(buffer), "\\u%04x", c);
            out += buffer;
        }
        else
            out += c;
    }
    return out + '"';
}
string parse_string(const string &line, size_t &at)
{
    if (at >= line.size() || line[at++] != '"')
        throw runtime_error("record string expected");
    string out;
    while (at < line.size())
    {
        const char c = line[at++];
        if (c == '"')
            return out;
        if (c != '\\')
        {
            out += c;
            continue;
        }
        if (at >= line.size())
            break;
        const char escaped = line[at++];
        if (escaped == 'n')
            out += '\n';
        else if (escaped == 'r')
            out += '\r';
        else if (escaped == 't')
            out += '\t';
        else if (escaped == '"' || escaped == '\\' || escaped == '/')
            out += escaped;
        else if (escaped == 'u' && at + 4 <= line.size())
        {
            const wchar_t wide =
                static_cast<wchar_t>(stoi(line.substr(at, 4), nullptr, 16));
            at += 4;
            char buffer[4]{};
            const int size = WideCharToMultiByte(CP_UTF8, 0, &wide, 1, buffer,
                                                 sizeof(buffer), nullptr, nullptr);
            out.append(buffer, size);
        }
        else
            throw runtime_error("record escape invalid");
    }
    throw runtime_error("record string not closed");
}
Mark verdict_mark(const string &verdict)
{
    return verdict == "맞음" ? Mark::good : verdict == "이상함" ? Mark::bad : Mark::unsure;
}
} // namespace
void Record::set(const string &key, const string &value)
{
    for (auto &field : m_fields)
        if (field.first == key)
        {
            field.second = value;
            return;
        }
    m_fields.emplace_back(key, value);
}
string Record::get(const string &key) const
{
    for (const auto &field : m_fields)
        if (field.first == key)
            return field.second;
    return {};
}
string Record::encode() const
{
    string out = "{";
    for (const auto &field : m_fields)
        out += (out.size() > 1 ? "," : "") + quote(field.first) + ":" +
               quote(field.second);
    return out + "}";
}
Record Record::decode(const string &line)
{
    Record record;
    size_t at = 0;
    const auto skip = [&]() {
        while (at < line.size() && (line[at] == ' ' || line[at] == '\t'))
            ++at;
    };
    const auto take = [&](char expected) {
        skip();
        if (at >= line.size() || line[at] != expected)
            throw runtime_error("record syntax invalid");
        ++at;
        skip();
    };
    take('{');
    while (at < line.size() && line[at] != '}')
    {
        const auto key = parse_string(line, at);
        take(':');
        record.set(key, parse_string(line, at));
        skip();
        if (at < line.size() && line[at] == ',')
            take(',');
    }
    take('}');
    if (at != line.size())
        throw runtime_error("record has trailing data");
    return record;
}
Journal::Journal(fs::path directory) : m_directory(move(directory))
{
    reload();
}
vector<Record> Journal::read(const char *file)
{
    vector<Record> records;
    ifstream in(m_directory / file, ios::binary);
    string line;
    while (getline(in, line))
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (line.empty())
            continue;
        try
        {
            records.push_back(Record::decode(line));
        }
        catch (const exception &)
        {
            ++m_broken;
        }
    }
    return records;
}
void Journal::reload()
{
    m_broken = 0;
    m_automatic = read(automatic_file);
    m_verdicts = read(verdict_file);
    m_expectations = read(expectation_file);
}
void Journal::append(const char *file, const Record &record, vector<Record> &target)
{
    fs::create_directories(m_directory);
    const auto path = m_directory / file;
    bool newline = false;
    if (ifstream last(path, ios::binary | ios::ate); last && last.tellg() > 0)
    {
        last.seekg(-1, ios::end);
        newline = last.get() != '\n';
    }
    ofstream out(path, ios::binary | ios::app);
    out << (newline ? "\n" : "") << record.encode() << '\n';
    out.close();
    if (!out)
        throw runtime_error("기록을 저장하지 못했습니다. 폴더에 쓸 수 있는지 확인하세요: " +
                            to_utf8(path));
    target.push_back(record);
}
void Journal::add_automatic(const Record &record)
{
    append(automatic_file, record, m_automatic);
}
void Journal::add_verdict(const Record &record)
{
    append(verdict_file, record, m_verdicts);
}
void Journal::add_expectation(const Record &record)
{
    append(expectation_file, record, m_expectations);
}
Status Journal::status(const Item &item) const
{
    Status status;
    const auto latest = [&](const vector<Record> &records, Record &found) {
        bool any = false;
        for (auto it = records.rbegin(); it != records.rend(); ++it)
        {
            if (it->get("item") != item.id)
                continue;
            if (it->get("build") == item.fingerprint)
            {
                found = *it;
                return Mark::good;
            }
            if (!any)
                found = *it;
            any = true;
        }
        return any ? Mark::stale : Mark::none;
    };
    status.automatic = latest(m_automatic, status.automatic_record);
    if (status.automatic == Mark::good && status.automatic_record.get("result") != "pass")
        status.automatic = Mark::bad;
    status.human = latest(m_verdicts, status.human_record);
    if (status.human == Mark::good)
        status.human = verdict_mark(status.human_record.get("verdict"));
    return status;
}
vector<Record> Journal::verdicts(const string &item) const
{
    vector<Record> found;
    for (const auto &record : m_verdicts)
        if (record.get("item") == item)
            found.push_back(record);
    return found;
}
Record Journal::expectation(const string &item) const
{
    for (auto it = m_expectations.rbegin(); it != m_expectations.rend(); ++it)
        if (it->get("item") == item)
            return *it;
    return {};
}
string automatic_label(const Item &item, const Status &status)
{
    switch (status.automatic)
    {
    case Mark::good:
        return "자동 검사 통과";
    case Mark::bad:
        return "자동 검사 실패";
    case Mark::stale:
        return "자동 검사: 이전 빌드 기록만 있음";
    default:
        return item.tests.empty() ? "자동 검사 없음" : "자동 검사 안 함";
    }
}
string human_label(const Status &status)
{
    const auto verdict = status.human_record.get("verdict");
    if (status.human == Mark::none)
        return "사람 확인 안 함";
    if (status.human == Mark::stale)
        return "사람: 이전 빌드에서 " + verdict + ", 다시 확인 필요";
    return "사람 확인: " + verdict;
}
string stage_label(const Item &item, const Status &status)
{
    if (!item.is_module())
        return {};
    if (!item.built)
        return "조각";
    return status.automatic == Mark::good ? "검증됨" : "빌드됨";
}
string local_time()
{
    SYSTEMTIME now{};
    GetLocalTime(&now);
    TIME_ZONE_INFORMATION zone{};
    const auto kind = GetTimeZoneInformation(&zone);
    const long bias =
        -(zone.Bias + (kind == TIME_ZONE_ID_DAYLIGHT ? zone.DaylightBias : 0));
    char text[40]{};
    snprintf(text, sizeof(text), "%04u-%02u-%02uT%02u:%02u:%02u%c%02ld:%02ld", now.wYear,
             now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond,
             bias < 0 ? '-' : '+', labs(bias) / 60, labs(bias) % 60);
    return text;
}
} // namespace LabConsole
