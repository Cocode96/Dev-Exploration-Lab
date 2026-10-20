#include "Experiment.h"
#include "MainApp.h"
#include "define_version.h"
#include <iostream>
#include <string>

int wmain(int argc, wchar_t* argv[])
{
    const bool gui = argc == 1 || (argc == 2 && std::wstring(argv[1]) == L"--gui");
    try
    {
        if (argc == 2 && std::wstring(argv[1]) == L"--self-test") Lifecycle::Experiment::verify();
        else if (argc == 3 && std::wstring(argv[1]) == L"--benchmark") Lifecycle::Experiment::measure(argv[2]);
        else if (argc == 2 && std::wstring(argv[1]) == L"--version") std::wcout << LIFECYCLE_VERSION_WIDE << '\n';
        else if (argc == 1 || (argc == 2 && std::wstring(argv[1]) == L"--gui"))
        {
            FreeConsole();
            Lifecycle::MainApp app;
            return app.run();
        }
        else
        {
            std::cerr << "Usage: LifecycleLab.exe [--gui | --self-test | --benchmark <directory> | --version]\n";
            return 2;
        }
        return 0;
    }
    catch (const std::exception& error)
    {
        if (gui) MessageBoxA(nullptr, error.what(), "LifecycleLab - Startup / rendering error", MB_OK | MB_ICONERROR);
        std::cerr << "ERROR: " << error.what() << '\n';
        return 1;
    }
}
