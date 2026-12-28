#include "Catalog.h"
#include "MainApp.h"
#include "Records.h"
#include "Runner.h"
#include "SelfTest.h"
#include "define_version.h"
#include <Windows.h>
#include <objbase.h>
#include <iostream>
#include <string>
#include <vector>
namespace
{
std::filesystem::path executable_path()
{
    std::vector<wchar_t> buffer(32768);
    const auto size =
        GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
    return std::wstring(buffer.data(), size);
}
int check_all(const std::filesystem::path &root, bool execute)
{
    LabConsole::Catalog catalog(root);
    LabConsole::Journal journal(catalog.root() / "feedback");
    bool passed = true;
    for (const auto &item : catalog.items())
    {
        if (!item.error.empty())
        {
            std::cout << item.id << ": ERROR " << item.error << '\n';
            passed = false;
            continue;
        }
        for (const auto &code : item.code)
            if (!code.error.empty())
            {
                std::cout << item.id << ": ERROR " << code.error << '\n';
                passed = false;
            }
        if (execute && !item.tests.empty())
        {
            auto record = LabConsole::Runner::check(catalog, item);
            record.set("console", LAB_VERSION);
            record.set("commit", catalog.build_info("commit"));
            journal.add_automatic(record);
            passed &= record.get("result") == "pass";
        }
        const auto status = journal.status(item);
        const auto stage = LabConsole::stage_label(item, status);
        std::cout << item.id << ": " << (stage.empty() ? "" : stage + " / ")
                  << (status.unverified() ? "미검증 / " : "")
                  << LabConsole::automatic_label(item, status) << " / "
                  << LabConsole::human_label(status) << '\n';
    }
    return passed ? 0 : 1;
}
} // namespace
int wmain(int argc, wchar_t **argv)
{
    const bool gui = argc == 1;
    try
    {
        const auto executable = executable_path();
        if (gui)
        {
            if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED)))
                throw std::runtime_error("Windows 구성 요소를 시작하지 못했습니다.");
            const int result = LabConsole::MainApp(executable.parent_path()).run();
            CoUninitialize();
            return result;
        }
        const std::wstring argument = argc == 2 ? argv[1] : L"";
        if (argument == L"--version")
        {
            std::cout << LAB_VERSION << '\n';
            return 0;
        }
        if (argument == L"--self-test")
        {
            std::cout << LabConsole::self_test(executable) << '\n';
            return 0;
        }
        if (argument == L"--check" || argument == L"--status")
            return check_all(executable.parent_path(), argument == L"--check");
        std::cerr << "Usage: LabConsole.exe [--version | --self-test | --check | --status]\n";
        return 2;
    }
    catch (const std::exception &e)
    {
        if (gui)
            MessageBoxW(nullptr, LabConsole::from_utf8(e.what()).c_str(),
                        L"Lab Console 오류", MB_OK | MB_ICONERROR);
        else
            std::cerr << e.what() << '\n';
        return 1;
    }
}
