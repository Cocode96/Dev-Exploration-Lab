#pragma once
#include "Client_Defines.h"
#include "Tool.h"

#include <deque>

BEGIN(Client)
class CConsole_Tool final : public CTool
{
public:
    CConsole_Tool() = default;
    virtual ~CConsole_Tool() = default;

public:
    void		Initialize() override;
    void		Update() override;
    void		Render() override;
    void		Release() override;

public:
    const char* GetName() const override;

private:
    deque<string> m_debugMessages;
};

END
