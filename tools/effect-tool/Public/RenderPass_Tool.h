#pragma once
#include "Client_Defines.h"
#include "Tool.h"

BEGIN(Client)

class CRenderPass_Tool final : public CTool
{
public:
    CRenderPass_Tool() = default;
    virtual ~CRenderPass_Tool() = default;

public:
    void        Initialize() override;
    void        Update() override;
    void        Render() override;
    void        Release() override;
    const char* GetName() const override;
};

END
