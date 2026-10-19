#include "MainApp.h"
#include "Experiment.h"
#include "define_version.h"
#include <Windows.h>
#include <iostream>
#include <string>
int wmain(int argc, wchar_t **argv)
{
    const bool gui = argc == 1;
    try
    {
        if (gui)
        {
            FreeConsole();
            return MainApp{}.run();
        }
        const std::wstring arg = argv[1];
        if (arg == L"--version" && argc == 2)
        {
            std::wcout << LAB_VERSION_WIDE << L"\n";
            return 0;
        }
        if (arg == L"--self-test" && argc == 2)
        {
            Experiment::self_test();
            return 0;
        }
        if (arg == L"--benchmark" && argc == 3)
        {
            Experiment::benchmark(argv[2]);
            return 0;
        }
        std::cerr << "Usage: --version | --self-test | --benchmark OUTPUT_DIR\n";
        return 2;
    }
    catch (const std::exception &e)
    {
        if (gui)
            MessageBoxA(nullptr, e.what(), "Experiment error", MB_OK | MB_ICONERROR);
        else
            std::cerr << e.what() << '\n';
        return 1;
    }
}
