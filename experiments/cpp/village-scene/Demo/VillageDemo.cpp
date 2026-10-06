#include "VillageDemo.h"
#include <imgui.h>
#include <backends/imgui_impl_dx11.h>
#include <backends/imgui_impl_win32.h>
#include <algorithm>
#include <fstream>
#include <string_view>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);
namespace Village
{
VillageDemo::~VillageDemo()
{
    if (m_ui)
    {
        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
    }
    if (m_context) m_context->ClearState();
    if (m_window) DestroyWindow(m_window);
    if (m_instance) UnregisterClassW(L"VillageSceneDemo", m_instance);
}

LRESULT CALLBACK VillageDemo::window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    auto* app=reinterpret_cast<VillageDemo*>(GetWindowLongPtrW(window,GWLP_USERDATA));
    if (message==WM_NCCREATE)
    {
        app=static_cast<VillageDemo*>(reinterpret_cast<CREATESTRUCTW*>(lparam)->lpCreateParams);
        SetWindowLongPtrW(window,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(app));
    }
    if (app && message==WM_SIZE && wparam!=SIZE_MINIMIZED) app->m_resize=true;
    if (app && app->m_ui && ImGui_ImplWin32_WndProcHandler(window,message,wparam,lparam)) return 1;
    if (message==WM_CLOSE) { PostQuitMessage(0); return 0; }
    return DefWindowProcW(window,message,wparam,lparam);
}

bool VillageDemo::initialize(HINSTANCE instance, bool verify)
{
    m_instance=instance;
    m_verify=verify;
    ImGui_ImplWin32_EnableDpiAwareness();
    WNDCLASSW wc{};
    wc.lpfnWndProc=window_proc; wc.hInstance=instance;
    wc.lpszClassName=L"VillageSceneDemo"; wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    if (!RegisterClassW(&wc)) return false;
    m_window=CreateWindowW(wc.lpszClassName,L"Village Scene 0.2.0 - 독립 마을 모듈",WS_OVERLAPPEDWINDOW,
                           CW_USEDEFAULT,CW_USEDEFAULT,1280,760,nullptr,nullptr,instance,this);
    if (!m_window) return false;
    DXGI_SWAP_CHAIN_DESC desc{};
    desc.BufferCount=2; desc.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT; desc.OutputWindow=m_window;
    desc.SampleDesc.Count=1; desc.Windowed=TRUE; desc.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;
    D3D_FEATURE_LEVEL level=D3D_FEATURE_LEVEL_11_0;
    if (FAILED(D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,&level,1,
        D3D11_SDK_VERSION,&desc,&m_swapchain,&m_device,nullptr,&m_context))) return false;
    if (!resize()) return false;
    wchar_t path[32768]{};
    if (!GetModuleFileNameW(nullptr,path,32768)) return false;
    m_directory=filesystem::path(path).parent_path();
    if (!m_scene.initialize(m_device.Get(),m_directory))
    {
        ofstream(m_directory/"village-error.txt") << m_scene.error();
        return false;
    }
    ImGui::CreateContext();
    auto& io=ImGui::GetIO();
    io.IniFilename=nullptr;
    io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\malgun.ttf",17,nullptr,io.Fonts->GetGlyphRangesKorean());
    ImGui::StyleColorsDark();
    if (!ImGui_ImplWin32_Init(m_window) || !ImGui_ImplDX11_Init(m_device.Get(),m_context.Get())) return false;
    m_ui=true;
    m_settings.jitter=false;
    m_settings.camera=1;
    ShowWindow(m_window,verify ? SW_HIDE : SW_SHOW);
    return true;
}

bool VillageDemo::resize()
{
    m_context->OMSetRenderTargets(0,nullptr,nullptr);
    m_backbuffer.Reset();
    if (FAILED(m_swapchain->ResizeBuffers(0,0,0,DXGI_FORMAT_UNKNOWN,0))) return false;
    ComPtr<ID3D11Texture2D> buffer;
    if (FAILED(m_swapchain->GetBuffer(0,IID_PPV_ARGS(&buffer)))) return false;
    m_resize=false;
    return SUCCEEDED(m_device->CreateRenderTargetView(buffer.Get(),nullptr,&m_backbuffer));
}

bool VillageDemo::frame(float delta)
{
    if (m_resize && !resize()) return false;
    ImGui_ImplDX11_NewFrame(); ImGui_ImplWin32_NewFrame(); ImGui::NewFrame();
    const auto* viewport=ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos); ImGui::SetNextWindowSize(viewport->WorkSize);
    ImGui::Begin("Village",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoSavedSettings);
    ImGui::TextUnformatted("VILLAGE SCENE / 마을 둘러보기");
    ImGui::SetNextItemWidth(180);
    ImGui::Combo("카메라",&m_settings.camera,"마을 전경\0주민 거리\0가림과 등장\0");
    ImGui::SameLine(); ImGui::Checkbox("카메라 정지",&m_settings.camera_paused);
    ImGui::SameLine(); ImGui::Checkbox("일시정지",&m_settings.paused);
    ImGui::SetNextItemWidth(180);
    ImGui::Combo("영상",&m_view,"기준 렌더\0저해상도\0시간 필터\0진단\0");
    if (m_view==3)
    {
        ImGui::SameLine(); ImGui::SetNextItemWidth(180);
        ImGui::Combo("진단",&m_settings.diagnostic,"없음\0깊이\0모션\0이력 거부\0");
        if (m_settings.diagnostic==2)
        {
            ImGui::SetNextItemWidth(220);
            ImGui::SliderFloat("진한 색 기준 (px/프레임)",&m_settings.motion_range,.1f,8,"%.2f");
            ImGui::Checkbox("지터까지 색으로 보기",&m_settings.motion_include_jitter);
            ImGui::TextWrapped("기준을 낮추면 작은 이동도 진해집니다. 기본 표시는 지터를 제외하며 재투영 입력은 그대로입니다.");
            ImGui::TextWrapped("회색=정지 / 현재 -> 이전 위치: 빨강=오른쪽, 연두=위, 청록=왼쪽, 보라=아래");
        }
    }
    if (!m_scene.render(m_device.Get(),m_context.Get(),m_settings,delta)) return false;
    const auto available=ImGui::GetContentRegionAvail();
    float width=max(16.0f,min(available.x,available.y*16/9));
    ImGui::SetCursorPosX(ImGui::GetCursorPosX()+(available.x-width)*.5f);
    ImGui::Image(static_cast<ImTextureID>(reinterpret_cast<uintptr_t>(m_scene.view(m_view))),{width,width*9/16});
    ImGui::End();
    ImGui::Render();
    auto* target=m_backbuffer.Get();
    m_context->OMSetRenderTargets(1,&target,nullptr);
    const float clear[]{.04f,.06f,.08f,1};
    m_context->ClearRenderTargetView(target,clear);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    return SUCCEEDED(m_swapchain->Present(m_verify ? 0 : 1,0));
}

int VillageDemo::run(HINSTANCE instance, bool verify)
{
    if (!initialize(instance,verify)) return 1;
    if (verify && !VillageSimulation::verify()) return 2;
    MSG message{};
    int frames=0;
    LARGE_INTEGER previous{}, frequency{};
    QueryPerformanceFrequency(&frequency); QueryPerformanceCounter(&previous);
    while (message.message!=WM_QUIT)
    {
        if (PeekMessageW(&message,nullptr,0,0,PM_REMOVE))
        { TranslateMessage(&message); DispatchMessageW(&message); continue; }
        if (IsIconic(m_window)) { WaitMessage(); continue; }
        LARGE_INTEGER now{}; QueryPerformanceCounter(&now);
        float delta=verify ? 1.0f/60 : min(.05f,float(now.QuadPart-previous.QuadPart)/frequency.QuadPart);
        previous=now;
        if (verify)
        {
            m_settings.camera=(frames/120)%3;
            m_settings.resolution=(frames/40)%3;
            m_settings.diagnostic=1+(frames/30)%3;
        }
        if (!frame(delta)) return 3;
        if (verify && ++frames==360)
        {
            if (!m_scene.verify_readback(m_device.Get(),m_context.Get())) return 4;
            ofstream report(m_directory/"village-verification.txt");
            report << "PASS: independent DX11 consumer, 360 GPU frames, all cameras/resolutions, finite motion/depth, frozen zero motion\n"
                   << "PASS: 120 simulated seconds, 16 independent routes, forward headings, bounded steps, mixed moving/resting actors, closed camera paths\n";
            report << "PASS: GPU motion diagnostic, 3 resolutions, alternating jitter removed at 0.1/8 px ranges, raw vectors preserved, temporal output stable\n";
            report << "PASS: same-scene jitter A/B, 3 resolutions, off equality, alternating samples, stable reference, first-frame/history-zero equality, disabled view invalidation\n";
            return report ? 0 : 5;
        }
    }
    return 0;
}
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int)
{
    Village::VillageDemo app;
    return app.run(instance,std::wstring_view(GetCommandLineW()).find(L"--verify")!=std::wstring_view::npos);
}
