#pragma once
#include <filesystem>
#include <string>
#include <vector>
namespace LabConsole
{
struct Step
{
    std::string action, expected;
};
struct Evidence
{
    std::string kind, text, file;
};
struct Code
{
    std::string title, file, start, end, focus, body, error;
    int first_line = 0;
};
struct Test
{
    std::string exe, args, expect;
};
struct Source
{
    std::string name, url;
};
struct Item
{
    std::string id, kind, title, question, claim, run, attach, version, error;
    std::string image, image_caption, fingerprint;
    std::vector<Source> sources;
    std::vector<Evidence> evidence;
    std::vector<Test> tests;
    std::vector<Step> steps;
    std::vector<Code> code;
    std::vector<std::string> attach_files, limits, learned;
    bool built = false;
    bool is_module() const
    {
        return kind == "module";
    }
};
// items/*.txt 한 파일이 항목 하나다. 실행 파일은 root 아래에 있는 것만 허용한다.
class Catalog final
{
  public:
    explicit Catalog(std::filesystem::path root);
    void reload();
    const std::vector<Item> &items() const
    {
        return m_items;
    }
    const std::filesystem::path &root() const
    {
        return m_root;
    }
    std::filesystem::path resolve(const std::string &relative) const;
    std::string fingerprint(const Item &item) const;
    std::string build_info(const std::string &key) const;

  private:
    Item load(const std::filesystem::path &file) const;
    std::filesystem::path m_root;
    std::vector<Item> m_items;
};
std::string read_text(const std::filesystem::path &file);
std::string sha256(const std::string &bytes);
std::filesystem::path from_utf8(const std::string &text);
std::string to_utf8(const std::filesystem::path &path);
} // namespace LabConsole
