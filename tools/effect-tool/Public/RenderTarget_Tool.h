#pragma once
#include "Client_Defines.h"
#include "Tool.h"

BEGIN(Client)
class CRenderTarget_Tool final : public CTool
{
public:
    CRenderTarget_Tool() = default;
    virtual ~CRenderTarget_Tool() = default;

public:
    void		Initialize() override;
    void		Update() override;
    void		Render() override;
    void		Release() override;

public:
    const char* GetName() const override;

private:
    float screenScale = 1.0f;

};

END
