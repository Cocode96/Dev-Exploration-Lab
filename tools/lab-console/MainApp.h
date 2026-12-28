#pragma once
#include "Catalog.h"
#include "Image.h"
#include "Records.h"
#include <array>
#include <future>
#include <string>
#include <vector>
namespace LabConsole
{
class MainApp final
{
  public:
    explicit MainApp(const std::filesystem::path &root);
    int run();

  private:
    struct StepInput
    {
        int result = 0; // 0 안 함, 1 같음, 2 다름
        std::array<char, 256> actual{};
    };
    const Item *selected() const;
    void select(const std::string &id);
    void refresh();
    void poll_check();
    void start_check(const Item &item);
    void save_expectation(const Item &item);
    void save_verdict(const Item &item, const char *verdict);
    std::string summary(const Item &item) const;
    void draw(ID3D11Device *device, float scale);
    void draw_list();
    void draw_detail(const Item &item, ID3D11Device *device);
    void draw_check(const Item &item);
    void draw_code(const Item &item);
    template <typename Action> void guarded(Action action);

    Catalog m_catalog;
    Journal m_journal;
    std::string m_selected, m_message, m_launched, m_image_error, m_checking;
    bool m_error = false, m_code_open = false, m_image_loaded = false;
    int m_code_index = 0;
    Image m_image;
    std::vector<StepInput> m_steps;
    std::array<char, 512> m_expectation{}, m_comment{};
    std::future<Record> m_check;
};
} // namespace LabConsole
