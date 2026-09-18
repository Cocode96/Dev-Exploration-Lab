#pragma once

#include "Client_Defines.h"
#include "Tool.h"

BEGIN(Client)

class CLight_Tool : public CTool
{
public:
    CLight_Tool() = default;
    virtual ~CLight_Tool() = default;

public:
    void		Initialize() override;
    void		Update() override;
    void		Render() override;
    void		Release() override;

private:
    void Show_SkyProperty();

    void Show_LightProperty();

private:
    bool m_bIsUse = false;
    weak_ptr<class CSky> m_wpSky;
    _uint m_iLevelCache;

public:
    const char* GetName() const override;
};

END
