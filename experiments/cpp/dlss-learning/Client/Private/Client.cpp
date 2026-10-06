#include "MainApp.h"
#include <exception>

int APIENTRY wWinMain(HINSTANCE instance, HINSTANCE, LPWSTR, int show_command)
{
    try
    {
        auto application = Client::MainApp::create(instance, show_command);
        if (application) return application->run();
        // ImGui 자체를 만들지 못한 초기화 오류만 기존 Client와 같은 MessageBox로 알린다.
        MessageBoxW(nullptr, L"DX11 또는 ImGui 초기화에 실패했습니다.", L"DLSS", MB_OK | MB_ICONERROR);
    }
    catch (const std::exception& error)
    {
        MessageBoxA(nullptr, error.what(), "DLSS", MB_OK | MB_ICONERROR);
    }
    return 1;
}
