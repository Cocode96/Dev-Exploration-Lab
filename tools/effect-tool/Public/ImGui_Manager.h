#pragma once
#include "Base.h"
#include "Client_Defines.h"

#include "Tool.h"
#include <deque>

BEGIN(Engine)
class CGameInstance;
END

BEGIN(Client)

class CImGui_Manager final : public CBase
{
	DECLARE_SINGLETON(CImGui_Manager)

public:
	template<typename T>
	shared_ptr<T> CreateTool()

	{
		shared_ptr<T> tool = make_shared<T>();;
		tool->Initialize();  // 툴 초기화
		m_Tools.push_back(tool);  // 벡터에 추가
		return tool;
	}

private:
	CImGui_Manager();
public:
	virtual ~CImGui_Manager();

public:
    ComPtr<ID3D11Device> Get_Device() const { return m_pDevice; }
    ComPtr<ID3D11DeviceContext> Get_Context() const { return m_pContext; }

public:
	HRESULT Initialize_ImGui(ComPtr<ID3D11Device> pDevice, ComPtr<ID3D11DeviceContext> pContext);
	void Update();
	void Render();
	void Frame_Begin();
	void Frame_End();

    void Show_DebugMessage(bool type);
    void Show_RenderTarget(bool type);
    void Show_LightTool(bool type);
    void Show_RenderPassTool(bool type);
    void Remove(std::shared_ptr<CTool>& tool);

private:
	class CGameInstance*				m_pGameInstance = { nullptr };

	std::vector<shared_ptr<CTool>>		m_Tools;
	_bool								m_ShowDemoWindow = { false };

    // 이들은... 모든 Level에서 임무를 완수하는 Tool들이다...
    shared_ptr<class CConsole_Tool>      m_consoleTool;
    shared_ptr<class CRenderTarget_Tool> m_renderTool;
    shared_ptr<class CLight_Tool>        m_lightTool;
    shared_ptr<class CRenderPass_Tool>   m_renderPassTool;

	ComPtr<ID3D11Device>			    m_pDevice = { nullptr };
	ComPtr<ID3D11DeviceContext>		    m_pContext = { nullptr };

public:
	unsigned int Release();
};

END
