#include "Window.h"
#include "Ui.h"
#include "imgui.h"
#include "backends/imgui_impl_dx11.h"
#include "backends/imgui_impl_win32.h"
#include <filesystem>
#include <fstream>
#include <algorithm>
#include <stdexcept>
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM,
                                                             LPARAM);
namespace Lab
{
using namespace std;
using namespace ImGui;

Window::~Window()
{
    if (m_renderer_ready)
        ImGui_ImplDX11_Shutdown();
    if (m_platform_ready)
        ImGui_ImplWin32_Shutdown();
    if (GetCurrentContext())
        DestroyContext();
    if (m_target)
        m_target->Release();
    if (m_swap_chain)
        m_swap_chain->Release();
    if (m_context)
        m_context->Release();
    if (m_device)
        m_device->Release();
    if (m_window && IsWindow(m_window))
        DestroyWindow(m_window);
    UnregisterClassW(L"GameLoopLabWindow", GetModuleHandleW(nullptr));
}
void Window::create_target()
{
    ID3D11Texture2D *buffer = nullptr;
    if (FAILED(m_swap_chain->GetBuffer(0, IID_PPV_ARGS(&buffer))))
        throw runtime_error("Cannot get swap-chain buffer.");
    const HRESULT result = m_device->CreateRenderTargetView(buffer, nullptr, &m_target);
    buffer->Release();
    if (FAILED(result))
        throw runtime_error("Cannot create render target.");
}
LRESULT CALLBACK Window::window_proc(HWND window, UINT message, WPARAM w_param,
                                     LPARAM l_param)
{
    auto *app = reinterpret_cast<Window *>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (message == WM_NCCREATE)
    {
        app = static_cast<Window *>(
            reinterpret_cast<CREATESTRUCTW *>(l_param)->lpCreateParams);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
        app->m_window = window;
    }
    if (ImGui_ImplWin32_WndProcHandler(window, message, w_param, l_param))
        return 1;
    if (app && message == WM_SIZE && w_param != SIZE_MINIMIZED)
    {
        app->m_resize_width = LOWORD(l_param);
        app->m_resize_height = HIWORD(l_param);
        return 0;
    }
    if (app && message == WM_GETMINMAXINFO)
    {
        auto *limits = reinterpret_cast<MINMAXINFO *>(l_param);
        limits->ptMinTrackSize = {static_cast<LONG>(1000 * app->m_scale),
                                  static_cast<LONG>(650 * app->m_scale)};
        return 0;
    }
    if (message == WM_DESTROY)
    {
        PostQuitMessage(0);
        return 0;
    }
    if (message == WM_SYSCOMMAND && (w_param & 0xfff0) == SC_KEYMENU)
        return 0;
    return DefWindowProcW(window, message, w_param, l_param);
}
int Window::run(const wchar_t *title,
                const std::function<void(ID3D11Device *, ID3D11DeviceContext *)> &draw)
{
    m_draw = draw;
    ImGui_ImplWin32_EnableDpiAwareness();
    m_scale = ImGui_ImplWin32_GetDpiScaleForMonitor(
        MonitorFromPoint(POINT{}, MONITOR_DEFAULTTOPRIMARY));
    const HINSTANCE instance = GetModuleHandleW(nullptr);
    WNDCLASSW type{};
    type.lpfnWndProc = window_proc;
    type.hInstance = instance;
    type.lpszClassName = L"GameLoopLabWindow";
    type.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    if (!RegisterClassW(&type))
        throw runtime_error("Window registration failed.");
    RECT size{0, 0, static_cast<LONG>(1280 * m_scale),
              static_cast<LONG>(900 * m_scale)};
    AdjustWindowRect(&size, WS_OVERLAPPEDWINDOW, FALSE);
    MONITORINFO monitor{sizeof(MONITORINFO)};
    if (GetMonitorInfoW(MonitorFromPoint(POINT{}, MONITOR_DEFAULTTOPRIMARY), &monitor))
    {
        size.right = size.left + min(size.right - size.left,
                                     monitor.rcWork.right - monitor.rcWork.left - 24);
        size.bottom = size.top + min(size.bottom - size.top,
                                     monitor.rcWork.bottom - monitor.rcWork.top - 24);
    }
    m_window =
        CreateWindowExW(0, type.lpszClassName, title, WS_OVERLAPPEDWINDOW,
                        CW_USEDEFAULT, CW_USEDEFAULT, size.right - size.left,
                        size.bottom - size.top, nullptr, nullptr, instance, this);
    if (!m_window)
        throw runtime_error("Window creation failed.");
    DXGI_SWAP_CHAIN_DESC desc{};
    desc.BufferCount = 2;
    desc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.OutputWindow = m_window;
    desc.SampleDesc.Count = 1;
    desc.Windowed = TRUE;
    desc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
    HRESULT result = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION,
        &desc, &m_swap_chain, &m_device, nullptr, &m_context);
    if (FAILED(result))
        result = D3D11CreateDeviceAndSwapChain(
            nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION,
            &desc, &m_swap_chain, &m_device, nullptr, &m_context);
    if (FAILED(result))
        throw runtime_error("Direct3D 11 initialization failed.");
    create_target();
    m_resize_width = m_resize_height = 0;
    IMGUI_CHECKVERSION();
    CreateContext();
    auto &io = GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr;
    wchar_t windows_dir[MAX_PATH]{};
    if (!GetWindowsDirectoryW(windows_dir, MAX_PATH))
        throw runtime_error("Windows font directory unavailable.");
    ifstream font(filesystem::path(windows_dir) / "Fonts" / "malgun.ttf",
                  ios::binary | ios::ate);
    if (!font)
        throw runtime_error(
            "Korean UI requires the Windows Malgun Gothic font (malgun.ttf).");
    const int bytes = static_cast<int>(font.tellg());
    if (bytes <= 0)
        throw runtime_error("Cannot read Korean font.");
    void *data = IM_ALLOC(static_cast<size_t>(bytes));
    if (!data)
        throw bad_alloc();
    font.seekg(0);
    font.read(static_cast<char *>(data), bytes);
    if (!font)
    {
        IM_FREE(data);
        throw runtime_error("Cannot load Korean font.");
    }
    if (!io.Fonts->AddFontFromMemoryTTF(data, bytes, 17 * m_scale, nullptr,
                                        io.Fonts->GetGlyphRangesKorean()))
        throw runtime_error("Korean font initialization failed.");
    ifstream code_font(filesystem::path(windows_dir) / "Fonts" / "consola.ttf", ios::binary | ios::ate);
    if (code_font) {
        const int code_bytes = static_cast<int>(code_font.tellg());
        if (code_bytes > 0) {
            void* code_data = IM_ALLOC(static_cast<size_t>(code_bytes));
            if (!code_data) throw bad_alloc();
            code_font.seekg(0); code_font.read(static_cast<char*>(code_data), code_bytes);
            if (code_font) io.Fonts->AddFontFromMemoryTTF(code_data, code_bytes, 14 * m_scale);
            else IM_FREE(code_data);
        }
    }
    Ui::apply_theme(m_scale);
    m_platform_ready = ImGui_ImplWin32_Init(m_window);
    if (!m_platform_ready)
        throw runtime_error("ImGui Win32 initialization failed.");
    m_renderer_ready = ImGui_ImplDX11_Init(m_device, m_context);
    if (!m_renderer_ready)
        throw runtime_error("ImGui DX11 initialization failed.");
    ShowWindow(m_window, SW_SHOW);
    MSG message{};
    while (message.message != WM_QUIT)
    {
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        if (message.message == WM_QUIT)
            break;
        if (IsIconic(m_window))
        {
            Sleep(30);
            continue;
        }
        if (m_resize_width && m_resize_height)
        {
            m_context->OMSetRenderTargets(0, nullptr, nullptr);
            if (m_target)
            {
                m_target->Release();
                m_target = nullptr;
            }
            if (FAILED(m_swap_chain->ResizeBuffers(0, m_resize_width, m_resize_height,
                                                   DXGI_FORMAT_UNKNOWN, 0)))
                throw runtime_error("Swap-chain resize failed.");
            m_resize_width = m_resize_height = 0;
            create_target();
        }
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        NewFrame();
        m_draw(m_device, m_context);
        Render();
        constexpr float background[]{0.055f, 0.075f, 0.10f, 1};
        m_context->OMSetRenderTargets(1, &m_target, nullptr);
        m_context->ClearRenderTargetView(m_target, background);
        ImGui_ImplDX11_RenderDrawData(GetDrawData());
        const HRESULT presented = m_swap_chain->Present(1, 0);
        if (FAILED(presented))
            throw runtime_error("Direct3D presentation failed.");
        if (presented == DXGI_STATUS_OCCLUDED)
            Sleep(30);
    }
    return static_cast<int>(message.wParam);
}
} // namespace Lab
