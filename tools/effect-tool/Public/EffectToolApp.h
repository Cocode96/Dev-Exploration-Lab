#pragma once
#include "Client_Defines.h"
#include "Effect_Tool.h"
#include "EffectToolLayout.h"

BEGIN(Client)
class CEffectToolApp final
{
public:
    HRESULT Initialize();
    void Update(float fTimeDelta);
    void Render();
    void Release();
    void On_DropFiles(const vector<wstring>& files);
private:
    HRESULT Ready_Prototypes();
private:
    CGameInstance* m_pGameInstance = nullptr;
    ComPtr<ID3D11Device> m_pDevice;
    ComPtr<ID3D11DeviceContext> m_pContext;
    shared_ptr<CEffect_Tool> m_pEffectTool;
    CEffectToolLayout m_Layout;
    bool m_bImGuiReady = false;
};
END
