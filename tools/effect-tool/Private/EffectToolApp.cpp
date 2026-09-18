#include "EffectToolApp.h"
#include "GameInstance.h"
#include "ImGui_Manager.h"
#include "Json_Manager.h"
#include "Shader.h"
#include "Texture.h"

HRESULT CEffectToolApp::Initialize()
{
    m_pGameInstance = CGameInstance::GetInstance();
    ENGINE_DESC desc{};
    desc.hInstance = g_hInstance;
    desc.hWnd = g_hWnd;
    desc.isWindowed = true;
    desc.iViewportWidth = g_iWinSizeX;
    desc.iViewportHeight = g_iWinSizeY;
    desc.iNumLevels = LEVEL_END;
    if (FAILED(m_pGameInstance->Initialize_Engine(desc, m_pDevice, m_pContext)))
        return E_FAIL;
    if (FAILED(CImGui_Manager::GetInstance()->Initialize_ImGui(m_pDevice, m_pContext)))
        return E_FAIL;
    m_bImGuiReady = true;
    m_Layout.Initialize();
    std::ofstream("../Bin/startup.log", std::ios::app) << "Loading effect prototypes\n";
    if (FAILED(Ready_Prototypes()))
        return E_FAIL;
    LIGHT_DESC light{};
    light.eType = LIGHT_DESC::TYPE_DIRECTIONAL;
    light.vDirection = _float4(1.f, -1.f, 1.f, 0.f);
    light.vDiffuse = _float4(1.f, 1.f, 1.f, 1.f);
    light.vAmbient = _float4(0.4f, 0.4f, 0.4f, 1.f);
    light.vSpecular = _float4(0.2f, 0.2f, 0.2f, 1.f);
    m_pGameInstance->Add_Light(light);
    std::ofstream("../Bin/startup.log", std::ios::app) << "Loading effect models and images\n";
    m_pEffectTool = CImGui_Manager::GetInstance()->CreateTool<CEffect_Tool>();
    m_pEffectTool->Show();
    return m_pGameInstance->Init_Timer();
}

HRESULT CEffectToolApp::Ready_Prototypes()
{
    auto texture = CTexture::Create(m_pDevice, m_pContext, L"../Bin/Resources/Textures/Snow/Snow.png");
    if (!texture || !texture->Get_SRV())
        return E_FAIL;
    m_pGameInstance->Add_Prototype(LEVEL_STATIC, L"Prototype_Component_Texture_Snow", texture);
    m_pGameInstance->Add_Prototype(LEVEL_STATIC, L"Prototype_Component_Texture_Default", texture);

    if (FAILED(m_pGameInstance->Add_Prototype(LEVEL_STATIC, L"Prototype_Component_Shader_PointParticle",
        CShader::Create(m_pDevice, m_pContext, L"../Bin/ShaderFiles/Shader_PointParticle.hlsl", VTXPOS::Elements, VTXPOS::iNumElements))))
        return E_FAIL;
    if (FAILED(m_pGameInstance->Add_Prototype(LEVEL_STATIC, L"Prototype_Component_Shader_QuadParticle",
        CShader::Create(m_pDevice, m_pContext, L"../Bin/ShaderFiles/Shader_QuadParticle.hlsl", VTXPOSTEX::Elements, VTXPOSTEX::iNumElements))))
        return E_FAIL;
    if (FAILED(m_pGameInstance->Add_Prototype(LEVEL_STATIC, L"Prototype_Component_Shader_TrailParticle",
        CShader::Create(m_pDevice, m_pContext, L"../Bin/ShaderFiles/Shader_TrailParticle.hlsl", VTXPOS::Elements, VTXPOS::iNumElements))))
        return E_FAIL;
    if (FAILED(m_pGameInstance->Add_Prototype(LEVEL_STATIC, L"Prototype_Component_Shader_VtxMeshEffect",
        CShader::Create(m_pDevice, m_pContext, L"../Bin/ShaderFiles/Shader_MeshEffect.hlsl", VTXMESH::Elements, VTXMESH::iNumElements))))
        return E_FAIL;

    m_pGameInstance->Add_Prototype(LEVEL_STATIC, L"Prototype_Component_PointParticle", CPointParticle::Create(m_pDevice, m_pContext));
    m_pGameInstance->Add_Prototype(LEVEL_STATIC, L"Prototype_Component_QuadParticle", CQuadParticle::Create(m_pDevice, m_pContext));
    m_pGameInstance->Add_Prototype(LEVEL_STATIC, L"Prototype_Component_TrailParticle", CTrailParticle::Create(m_pDevice, m_pContext));
    for (auto level : { LEVEL_STATIC, LEVEL_EFFECT_TOOL })
    {
        m_pGameInstance->Add_Prototype(level, L"Prototype_GameObject_PointParticle_Preview", CPointParticle_Preview::Create(m_pDevice, m_pContext));
        m_pGameInstance->Add_Prototype(level, L"Prototype_GameObject_QuadParticle_Preview", CQuadParticle_Preview::Create(m_pDevice, m_pContext));
        m_pGameInstance->Add_Prototype(level, L"Prototype_GameObject_TrailParticle_Preview", CTrailParticle_Preview::Create(m_pDevice, m_pContext));
        m_pGameInstance->Add_Prototype(level, L"Prototype_GameObject_MeshEffect_Preview", CMeshEffect_Preview::Create(m_pDevice, m_pContext));
    }
    m_pGameInstance->Add_Prototype(LEVEL_STATIC, L"Prototype_GameObject_EffectPresetObject", CEffectPresetObject::Create(m_pDevice, m_pContext));
    m_pGameInstance->Add_Prototype(LEVEL_EFFECT_TOOL, L"Prototype_GameObject_Camera_EffectTool", CCamera_EffectTool::Create(m_pDevice, m_pContext));
    return S_OK;
}

void CEffectToolApp::Update(float fTimeDelta)
{
    m_pEffectTool->Set_PreviewInput(m_Layout.Is_PreviewHovered());
    m_pGameInstance->Update_Engine(fTimeDelta);
    CImGui_Manager::GetInstance()->Update();
}

void CEffectToolApp::Render()
{
    auto pImGui = CImGui_Manager::GetInstance();
    pImGui->Frame_Begin();
    m_Layout.Begin_Frame(*m_pEffectTool);
    m_Layout.Render_Preview();
    pImGui->Render();
    m_pGameInstance->Clear_BackBuffer_View(_float4(0.08f, 0.09f, 0.11f, 1.f));
    m_pGameInstance->Clear_DepthStencil_View();
    m_pGameInstance->Draw();
    m_pGameInstance->Clear_BackBuffer_View(_float4(25.f / 255.f, 28.f / 255.f, 30.f / 255.f, 1.f));
    pImGui->Frame_End();
    m_pGameInstance->Present();
}

void CEffectToolApp::On_DropFiles(const vector<wstring>& files)
{
    if (m_pEffectTool)
        m_pEffectTool->On_DropFiles(files);
}

void CEffectToolApp::Release()
{
    if (m_pEffectTool)
        m_pEffectTool->Release();
    m_pEffectTool.reset();
    if (m_bImGuiReady)
    {
        CImGui_Manager::GetInstance()->DestroyInstance();
        m_bImGuiReady = false;
    }
    CJson_Manager::GetInstance()->DestroyInstance();
    if (m_pGameInstance)
    {
        m_pGameInstance->Release_Engine();
        m_pGameInstance = nullptr;
    }
    m_pContext.Reset();
    m_pDevice.Reset();
}
