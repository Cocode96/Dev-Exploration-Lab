#pragma once
#include "Base.h"
#include "Client_Defines.h"

#include "imgui.h"
#include "imgui_impl_dx11.h"
#include "imgui_impl_win32.h"

BEGIN(Engine)
class CGameInstance;
END

BEGIN(Client)

class CTool : public CBase
{
public:
    CTool() = default;
    virtual ~CTool() = default;

public:
    virtual void Initialize() = 0;
    virtual void Update() = 0;
    virtual void Render() = 0;
    virtual void Release() = 0;

public:
    virtual void On_DropFiles(const vector<wstring>& files) {}

    // 툴 활성화/비활성화
    virtual void    Show() { m_IsActive = true; }
    virtual void    Hide() { m_IsActive = false; }
    bool            IsActive() const { return m_IsActive; }

    // 툴 이름 반환
    virtual const char* GetName() const { return m_strName.c_str(); };

protected:
    class CGameInstance*    m_pGameInstance = { nullptr };

    _bool                   m_IsActive = { false };
    string                  m_strName = {};
};

END
