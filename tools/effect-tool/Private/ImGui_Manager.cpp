#include "imGui_Manager.h"
#include "GameInstance.h"

#include "imgui.h"
#ifdef EFFECT_TOOL
#include "imgui_internal.h"
#endif
#include "imgui_impl_dx11.h"
#include "imgui_impl_win32.h"

#include "Console_Tool.h"
#include "RenderTarget_Tool.h"
#include "Light_Tool.h"
#include "RenderPass_Tool.h"

IMPLEMENT_SINGLETON_NORELASE(CImGui_Manager)

CImGui_Manager::CImGui_Manager()
{
}

CImGui_Manager::~CImGui_Manager()
{
    Release();
}

HRESULT CImGui_Manager::Initialize_ImGui(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext)
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;      // Enable Gamepad Controls

    // 추가
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;        // Enable Docking
#ifndef EFFECT_TOOL
    io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;     // Enable Multi-Viewport / Platform Windows

#endif
    ImGui::StyleColorsDark();
#ifdef EFFECT_TOOL
    io.IniFilename = "../Bin/effect-tool-graphite.ini";
    io.Fonts->AddFontFromFileTTF("C:/Windows/Fonts/malgun.ttf", 16.f, nullptr, io.Fonts->GetGlyphRangesKorean());
#endif

    ImGui_ImplWin32_Init(g_hWnd);
    ImGui_ImplDX11_Init(pDevice.Get(), pContext.Get());

    m_pGameInstance = CGameInstance::GetInstance();

    // 추가
    m_pDevice = pDevice;
    m_pContext = pContext;

    m_consoleTool    = CreateTool<CConsole_Tool>();
#ifndef EFFECT_TOOL
    m_renderTool     = CreateTool<CRenderTarget_Tool>();
    m_lightTool      = CreateTool<CLight_Tool>();
    m_renderPassTool = CreateTool<CRenderPass_Tool>();
#endif

    return S_OK;
}

void CImGui_Manager::Update()
{
    for (auto& tool : m_Tools)
    {
        if (tool->IsActive())
            tool->Update();
    }
}

void CImGui_Manager::Render()
{
    //Frame_Begin();

    // 모든 툴 렌더링
    for (auto& tool : m_Tools)
    {
        if (tool->IsActive())
        {
            tool->Render();
        }

    }

    ImGui::Render();
    //Frame_End();
}

void CImGui_Manager::Frame_Begin()
{
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    ImGuiIO& io = ImGui::GetIO();

#ifndef EFFECT_TOOL
    ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport(), ImGuiDockNodeFlags_PassthruCentralNode);
#endif
}

void CImGui_Manager::Frame_End()
{
    //ImGui::Render();
    //ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

    ImGuiIO& io = ImGui::GetIO();
    if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
    {
        ID3D11RenderTargetView* pRTV = nullptr;
        ID3D11DepthStencilView* pDSV = nullptr;
        m_pContext->OMGetRenderTargets(1, &pRTV, &pDSV);

        ImGui::UpdatePlatformWindows();
        ImGui::RenderPlatformWindowsDefault();

        m_pContext->OMSetRenderTargets(1, &pRTV, pDSV);
        if (pRTV) pRTV->Release();
        if (pDSV) pDSV->Release();
    }
}

void CImGui_Manager::Show_DebugMessage(bool type)
{
    if (type)
        m_consoleTool->Show();
    else
        m_consoleTool->Hide();
}

void CImGui_Manager::Show_RenderTarget(bool type)
{
    if (!m_renderTool)
        return;
    if (type)
        m_renderTool->Show();
    else
        m_renderTool->Hide();
}

void CImGui_Manager::Show_LightTool(bool type)
{
    if (!m_lightTool)
        return;
    if (type)
        m_lightTool->Show();
    else
        m_lightTool->Hide();
}
void CImGui_Manager::Show_RenderPassTool(bool type)
{
    if (!m_renderPassTool)
        return;
    if (type)
        m_renderPassTool->Show();
    else
        m_renderPassTool->Hide();
}

void CImGui_Manager::Remove(std::shared_ptr<CTool>& tool)
{
    for (auto iterator = m_Tools.begin(); iterator != m_Tools.end(); iterator++)
    {
        if (*iterator == tool)
        {
            m_Tools.erase(iterator);
            tool.reset();
            break;
        }
    }
}

unsigned int CImGui_Manager::Release()
{
    m_Tools.clear();

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    return 0;
}
