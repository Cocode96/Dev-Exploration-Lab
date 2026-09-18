#include "EffectToolApp.h"
#include "define_version.h"
#include "GameInstance.h"
#include "imgui_impl_win32.h"
#include <shellapi.h>
#include <filesystem>

HINSTANCE g_hInstance = nullptr;
HWND g_hWnd = nullptr;
bool g_IsFullScreen = false;
bool g_MouseLockedToWindow = false;

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

LRESULT CALLBACK EffectToolWndProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    auto app = reinterpret_cast<CEffectToolApp*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (message == WM_DROPFILES)
    {
        HDROP drop = reinterpret_cast<HDROP>(wParam);
        vector<wstring> files;
        const UINT count = DragQueryFileW(drop, 0xFFFFFFFF, nullptr, 0);
        for (UINT i = 0; i < count; ++i)
        {
            UINT length = DragQueryFileW(drop, i, nullptr, 0);
            wstring path(length + 1, L'\0');
            DragQueryFileW(drop, i, path.data(), length + 1);
            path.resize(length);
            files.push_back(std::move(path));
        }
        DragFinish(drop);
        if (app)
            app->On_DropFiles(files);
        return 0;
    }
    if (ImGui::GetCurrentContext() && ImGui_ImplWin32_WndProcHandler(window, message, wParam, lParam))
        return 1;
    switch (message)
    {
    case WM_CLOSE:
        DestroyWindow(window);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

int APIENTRY wWinMain(HINSTANCE instance, HINSTANCE, LPWSTR commandLine, int show)
{
    namespace fs = std::filesystem;
    wchar_t executable[32768] = {};
    GetModuleFileNameW(nullptr, executable, static_cast<DWORD>(std::size(executable)));
    fs::path bin = fs::path(executable).parent_path();
    fs::path working = bin.parent_path() / "Default";
    std::error_code error;
    fs::create_directories(working, error);
    fs::current_path(working, error);
    if (error)
    {
        MessageBoxW(nullptr, L"EffectTool working folder is unavailable.", L"EffectTool", MB_OK | MB_ICONERROR);
        return 1;
    }
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    SetProcessDPIAware();
    g_hInstance = instance;
    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.style = CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc = EffectToolWndProc;
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursor(nullptr, IDC_ARROW);
    windowClass.lpszClassName = L"DevLabEffectTool";
    RegisterClassExW(&windowClass);
    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT rectangle{ 0, 0, static_cast<LONG>(g_iWinSizeX), static_cast<LONG>(g_iWinSizeY) };
    AdjustWindowRect(&rectangle, style, FALSE);
    g_hWnd = CreateWindowExW(WS_EX_ACCEPTFILES, windowClass.lpszClassName, L"Effect Tool " EFFECT_TOOL_VERSION_WIDE, style,
        CW_USEDEFAULT, CW_USEDEFAULT, rectangle.right - rectangle.left, rectangle.bottom - rectangle.top,
        nullptr, nullptr, instance, nullptr);
    if (!g_hWnd)
        return 1;
    std::ofstream(bin / "startup.log", std::ios::trunc) << "Starting engine\n";
    CEffectToolApp app;
    if (FAILED(app.Initialize()))
    {
        MessageBoxW(g_hWnd, L"EffectTool initialization failed. Check the packaged resources.", L"EffectTool", MB_OK | MB_ICONERROR);
        app.Release();
        DestroyWindow(g_hWnd);
        CoUninitialize();
        return 1;
    }
    std::ofstream(bin / "startup.log", std::ios::app) << "Engine and editor initialized\n";
    int argumentCount = 0;
    LPWSTR* arguments = CommandLineToArgvW(GetCommandLineW(), &argumentCount);
    for (int i = 1; arguments && i < argumentCount; ++i)
    {
        if (wcscmp(arguments[i], L"--import") == 0 && i + 1 < argumentCount)
            app.On_DropFiles({ arguments[++i] });
    }
    if (arguments)
        LocalFree(arguments);
    SetWindowLongPtrW(g_hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(&app));
    DragAcceptFiles(g_hWnd, TRUE);
    ShowWindow(g_hWnd, show);
    MSG message{};
    const bool smoke = wcsstr(commandLine, L"--smoke-test") != nullptr;
    int frames = 0;
    auto pGameInstance = CGameInstance::GetInstance();
    while (message.message != WM_QUIT)
    {
        if (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        else
        {
            pGameInstance->Compute_TimeDelta();
            app.Update(std::min(pGameInstance->Get_TimeDelta(), 0.1f));
            app.Render();
            if (smoke && ++frames >= 120)
                PostMessageW(g_hWnd, WM_CLOSE, 0, 0);
        }
    }
    app.Release();
    if (smoke)
        std::ofstream(bin / "smoke-result.json", std::ios::trunc) << "{\"frames\":" << frames << ",\"shutdown\":true}";
    CoUninitialize();
    return 0;
}
