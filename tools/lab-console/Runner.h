#pragma once
#include "Catalog.h"
#include "Records.h"
#include <filesystem>
#include <string>
namespace LabConsole
{
class Runner final
{
  public:
    struct Result
    {
        int exit_code = -1;
        bool timed_out = false;
        std::string output;
    };
    // 창 없이 실행하고 출력을 모은다. 시간이 지나면 종료시킨다.
    static Result capture(const std::filesystem::path &exe, const std::string &args,
                          unsigned timeout_ms = 60000);
    static void launch(const std::filesystem::path &exe);
    static void open(const std::wstring &target);
    // 항목의 모든 test를 실행해 기록 하나로 만든다. 저장은 호출자가 한다.
    static Record check(const Catalog &catalog, const Item &item);
};
} // namespace LabConsole
