#include "Console_Tool.h"
#include "GameInstance.h"

void CConsole_Tool::Initialize()
{
    m_strName = "Console Tool";
    m_pGameInstance = CGameInstance::GetInstance();
}

void CConsole_Tool::Update()
{
    if (!m_IsActive)
        return;

    if (m_pGameInstance->Get_DebugMessageClearDirtyFlag())
        m_debugMessages.clear();

    auto& messages = m_pGameInstance->Get_DebugMessages();
    for (auto& str : messages)
        m_debugMessages.push_back(std::move(str));
    messages.clear();

}

void CConsole_Tool::Render()
{
    if (!m_IsActive)
        return;

    ImGuiIO& io = ImGui::GetIO();

    ImGui::Begin(m_strName.c_str(), &m_IsActive);

    ImGui::Text("FPS: %.1f", io.Framerate);

    for (auto& msg : m_debugMessages)
    {
        ImGui::Text(msg.c_str());
    }

    ImGui::End();
}

void CConsole_Tool::Release()
{
    m_pGameInstance = nullptr;
}

const char* CConsole_Tool::GetName() const
{
    return m_strName.c_str();
}
