#include <Windows.h>
#include "Experiment.h"
#include "MainApp.h"
#include "define_version.h"
#include <iostream>
#include <string>

int wmain(int argc, wchar_t* argv[])
{
    try
    {
        if (argc == 2 && std::wstring(argv[1]) == L"--self-test") UpdateOrder::Experiment::verify();
        else if (argc == 3 && std::wstring(argv[1]) == L"--benchmark") UpdateOrder::Experiment::measure(argv[2]);
        else if (argc == 2 && std::wstring(argv[1]) == L"--version") std::wcout << UPDATE_ORDER_VERSION_WIDE << '\n';
        else if (argc == 1 || (argc == 2 && std::wstring(argv[1]) == L"--gui"))
        {
            FreeConsole();
            UpdateOrder::MainApp app;
            return app.run();
        }
        else
        {
            std::cerr << "Usage: UpdateOrderLab.exe [--gui | --self-test | --benchmark <directory> | --version]\n";
            return 2;
        }
        return 0;
    }
    catch (const std::exception& error)
    {
        if (argc == 1 || (argc == 2 && std::wstring(argv[1]) == L"--gui")) MessageBoxA(nullptr, error.what(), "Experiment error", MB_OK | MB_ICONERROR);
        std::cerr << "ERROR: " << error.what() << '\n';
        return 1;
    }
}
