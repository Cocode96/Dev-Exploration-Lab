#include "Catalog.h"
#include <Windows.h>
#include <bcrypt.h>
#include <algorithm>
#include <fstream>
#include <iterator>
#include <stdexcept>
namespace LabConsole
{
using namespace std;
namespace fs = std::filesystem;
namespace
{
string trim(const string &text)
{
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == string::npos)
        return {};
    return text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
}
vector<string> split(const string &text, size_t count)
{
    vector<string> parts;
    size_t begin = 0;
    while (parts.size() + 1 < count)
    {
        const auto end = text.find('|', begin);
        if (end == string::npos)
            break;
        parts.push_back(trim(text.substr(begin, end - begin)));
        begin = end + 1;
    }
    parts.push_back(trim(text.substr(begin)));
    parts.resize(count);
    return parts;
}
// 공통 창의 한글 글꼴 범위 밖 글자는 물음표로 보이므로 읽을 때 잡아낸다.
bool displayable(const string &text)
{
    const int size = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(),
                                         static_cast<int>(text.size()), nullptr, 0);
    if (!size && !text.empty())
        return false;
    wstring wide(size, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
                        wide.data(), size);
    return all_of(wide.begin(), wide.end(), [](wchar_t c) {
        return c == L'\n' || c == L'\r' || c == L'\t' || (c >= 0x20 && c <= 0xff) ||
               (c >= 0x3131 && c <= 0x3163) || (c >= 0xac00 && c <= 0xd7a3);
    });
}
void extract(Code &code, const string &source)
{
    const auto begin = source.find(code.start);
    if (code.start.empty() || begin == string::npos)
        throw runtime_error("코드 시작 문구를 찾지 못했습니다: " + code.start);
    if (source.find(code.start, begin + 1) != string::npos)
        throw runtime_error("코드 시작 문구가 여러 번 나옵니다: " + code.start);
    const auto end = code.end.empty() ? source.size()
                                      : source.find(code.end, begin + code.start.size());
    if (end == string::npos)
        throw runtime_error("코드 끝 문구를 찾지 못했습니다: " + code.end);
    const auto previous = source.rfind('\n', begin);
    const auto line = previous == string::npos ? 0 : previous + 1;
    code.first_line =
        static_cast<int>(count(source.begin(), source.begin() + line, '\n')) + 1;
    code.body = source.substr(line, end - line);
}
} // namespace
string read_text(const fs::path &file)
{
    ifstream in(file, ios::binary);
    if (!in)
        throw runtime_error("파일을 읽지 못했습니다: " + to_utf8(file.filename()));
    string text{istreambuf_iterator<char>(in), {}};
    if (text.starts_with("\xef\xbb\xbf"))
        text.erase(0, 3);
    return text;
}
fs::path from_utf8(const string &text)
{
    return fs::path(u8string(text.begin(), text.end()));
}
string to_utf8(const fs::path &path)
{
    const auto text = path.generic_u8string();
    return {text.begin(), text.end()};
}
string sha256(const string &bytes)
{
    unsigned char hash[32]{};
    if (BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0,
                   reinterpret_cast<PUCHAR>(const_cast<char *>(bytes.data())),
                   static_cast<ULONG>(bytes.size()), hash, sizeof(hash)) < 0)
        throw runtime_error("SHA-256 계산에 실패했습니다.");
    constexpr char digits[] = "0123456789abcdef";
    string text;
    for (const auto value : hash)
    {
        text += digits[value >> 4];
        text += digits[value & 15];
    }
    return text;
}
Catalog::Catalog(fs::path root) : m_root(fs::weakly_canonical(root))
{
    reload();
}
fs::path Catalog::resolve(const string &relative) const
{
    const auto path = from_utf8(relative);
    if (relative.empty() || path.is_absolute() || path.has_root_name() ||
        path.has_root_directory())
        throw runtime_error("패키지 안의 상대 경로만 쓸 수 있습니다: " + relative);
    const auto full = fs::weakly_canonical(m_root / path);
    const auto inside = full.lexically_relative(m_root);
    if (inside.empty() || *inside.begin() == "..")
        throw runtime_error("패키지 밖의 경로는 쓸 수 없습니다: " + relative);
    return full;
}
string Catalog::fingerprint(const Item &item) const
{
    vector<string> files;
    if (!item.run.empty())
        files.push_back(item.run);
    for (const auto &test : item.tests)
        files.push_back(test.exe);
    for (const auto &code : item.code)
        files.push_back(code.file);
    files.insert(files.end(), item.attach_files.begin(), item.attach_files.end());
    sort(files.begin(), files.end());
    files.erase(unique(files.begin(), files.end()), files.end());
    // 파일뿐 아니라 주장이나 확인 순서가 바뀌어도 이전 판정을 그대로 쓰지 않는다.
    string all = "claim\n" + item.claim + '\n';
    for (const auto &step : item.steps)
        all += "step\n" + step.action + '\n' + step.expected + '\n';
    for (const auto &test : item.tests)
        all += "test\n" + test.exe + '\n' + test.args + '\n' + test.expect + '\n';
    for (const auto &file : files)
    {
        const auto path = resolve(file);
        all += file + '\n' +
               (fs::is_regular_file(path) ? sha256(read_text(path)) : "missing") + '\n';
    }
    return sha256(all);
}
string Catalog::build_info(const string &key) const
{
    const auto path = m_root / "BUILD_INFO.txt";
    if (!fs::exists(path))
        return "unknown";
    const auto text = '\n' + read_text(path);
    const auto begin = text.find('\n' + key + ": ");
    if (begin == string::npos)
        return "unknown";
    const auto value = begin + key.size() + 3;
    return trim(text.substr(value, text.find('\n', value) - value));
}
Item Catalog::load(const fs::path &file) const
{
    Item item;
    item.id = to_utf8(file.stem());
    item.title = item.id;
    try
    {
        const auto text = read_text(file);
        if (!displayable(text))
            throw runtime_error(
                "UTF-8이 아니거나 화면 글꼴에 없는 글자(화살표, 이모지 등)가 있습니다.");
        size_t begin = 0;
        int line_number = 0;
        while (begin < text.size())
        {
            const auto end = min(text.find('\n', begin), text.size());
            const auto line = trim(text.substr(begin, end - begin));
            begin = end + 1;
            ++line_number;
            if (line.empty() || line[0] == '#')
                continue;
            const auto colon = line.find(':');
            if (colon == string::npos)
                throw runtime_error(to_string(line_number) +
                                    "번째 줄에 '이름: 값' 형식이 필요합니다.");
            const auto key = trim(line.substr(0, colon));
            const auto value = trim(line.substr(colon + 1));
            if (key == "kind")
                item.kind = value;
            else if (key == "title")
                item.title = value;
            else if (key == "question")
                item.question = value;
            else if (key == "claim")
                item.claim = value;
            else if (key == "run")
                item.run = value;
            else if (key == "attach")
                item.attach += (item.attach.empty() ? "" : "\n") + value;
            else if (key == "attach_file")
                item.attach_files.push_back(value);
            else if (key == "limit")
                item.limits.push_back(value);
            else if (key == "learned")
                item.learned.push_back(value);
            else if (key == "version")
                item.version = trim(read_text(resolve(value)));
            else if (key == "source")
            {
                const auto p = split(value, 2);
                if (!p[1].empty() && !p[1].starts_with("https://"))
                    throw runtime_error("출처 주소는 https만 쓸 수 있습니다.");
                item.sources.push_back({p[0], p[1]});
            }
            else if (key == "evidence")
            {
                const auto p = split(value, 3);
                item.evidence.push_back({p[0], p[1], p[2]});
            }
            else if (key == "image")
            {
                const auto p = split(value, 2);
                item.image = p[0];
                item.image_caption = p[1];
            }
            else if (key == "test")
            {
                const auto p = split(value, 3);
                item.tests.push_back({p[0], p[1], p[2]});
            }
            else if (key == "step")
            {
                const auto p = split(value, 2);
                item.steps.push_back({p[0], p[1]});
            }
            else if (key == "code")
            {
                const auto p = split(value, 5);
                Code code;
                code.title = p[0];
                code.file = p[1];
                code.start = p[2];
                code.end = p[3];
                code.focus = p[4];
                item.code.push_back(move(code));
            }
            else
                throw runtime_error(to_string(line_number) +
                                    "번째 줄의 이름을 모릅니다: " + key);
        }
        if (item.kind != "experiment" && item.kind != "module")
            throw runtime_error("kind는 experiment 또는 module이어야 합니다.");
        if (item.question.empty() || item.claim.empty())
            throw runtime_error("question과 claim은 꼭 필요합니다.");
        if (!item.image.empty())
            (void)resolve(item.image);
        for (const auto &evidence : item.evidence)
            if (!evidence.file.empty())
                (void)resolve(evidence.file);
        for (auto &code : item.code)
        {
            try
            {
                extract(code, read_text(resolve(code.file)));
            }
            catch (const exception &e)
            {
                code.error = e.what();
            }
        }
        item.built = !item.tests.empty() || !item.run.empty();
        for (const auto &test : item.tests)
            item.built &= fs::is_regular_file(resolve(test.exe));
        if (!item.run.empty())
            item.built &= fs::is_regular_file(resolve(item.run));
        item.fingerprint = fingerprint(item);
    }
    catch (const exception &e)
    {
        item.error = e.what();
    }
    return item;
}
void Catalog::reload()
{
    m_items.clear();
    const auto directory = m_root / "items";
    if (!fs::is_directory(directory))
        throw runtime_error("실행 파일 옆에 items 폴더가 없습니다. ZIP을 전부 풀었는지 "
                            "확인하세요.");
    for (const auto &entry : fs::directory_iterator(directory))
        if (entry.is_regular_file() && entry.path().extension() == ".txt")
            m_items.push_back(load(entry.path()));
    sort(m_items.begin(), m_items.end(), [](const Item &a, const Item &b) {
        return pair(a.is_module(), a.id) < pair(b.is_module(), b.id);
    });
}
} // namespace LabConsole
