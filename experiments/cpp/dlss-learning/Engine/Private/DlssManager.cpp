#include "DlssManager.h"
#include "ApplicationContext.h"
#include "DebugUiManager.h"
#include "Renderer.h"
#include "define_render.h"

#include <sstream>

namespace Engine
{
DlssManager::~DlssManager() { shutdown(); }

bool DlssManager::check(NVSDK_NGX_Result result, const char* operation)
{
    if (NVSDK_NGX_SUCCEED(result))
        return true;
    ostringstream message;
    message << operation << " 실패: 0x" << hex << static_cast<unsigned int>(result);
    m_context->debug_ui_manager().log(DebugLogLevel::Error, message.str());
    m_status = operation;
    return false;
}

bool DlssManager::initialize(ApplicationContext& context, const filesystem::path& directory)
{
    m_context = &context;
    const auto log_directory = directory / "ngx-logs";
    filesystem::create_directories(log_directory);
    const auto search_directory = directory.wstring();
    const wchar_t* paths[] = {search_directory.c_str()};
    NVSDK_NGX_FeatureCommonInfo info{};
    info.PathListInfo.Path = paths;
    info.PathListInfo.Length = 1;
    if (!check(NVSDK_NGX_D3D11_Init_with_ProjectID(
        "a8b9e375-5f79-4d9f-b0b5-2217e270ca64", NVSDK_NGX_ENGINE_TYPE_CUSTOM,
        RenderConfig::version, log_directory.c_str(), context.renderer().device(), &info), "NGX 초기화"))
        return false;
    m_ngx_initialized = true;
    context.debug_ui_manager().log(DebugLogLevel::Success, "NGX 초기화 완료");
    if (!check(NVSDK_NGX_D3D11_GetCapabilityParameters(&m_parameters), "기능 정보 획득"))
        return false;
    if (!query_support() || !create_feature())
        return false;
    m_status = "DLSS 준비 완료";
    return true;
}

bool DlssManager::query_support()
{
    // TODO: m_parameters에서 지원 여부를 조회하고 조회 실패와 미지원을 구분한다.
    return /* 직접 작성 */;
}

bool DlssManager::create_feature()
{
    // TODO: 입력/출력 해상도와 모드를 설정하고 m_feature를 생성한다.
    // 깊이, 모션 벡터, 지터 입력도 Renderer와 연결한다.
    return /* 직접 작성 */;
}

void DlssManager::render()
{
    m_output_ready = false;
    if (m_feature)
        m_output_ready = evaluate();
}

bool DlssManager::evaluate()
{
    // TODO: Renderer의 입력/출력 텍스처와 프레임 정보를 연결해 DLSS를 실행한다.
    // 이 함수는 입력 렌더링 이후, ImGui 표시 이전에 호출된다.
    return /* 직접 작성 */;
}

void DlssManager::release_feature()
{
    // TODO: m_feature를 SDK 함수로 해제하고 포인터를 초기화한다.
}

void DlssManager::shutdown()
{
    if (!m_ngx_initialized)
        return;
    if (m_feature)
        release_feature();
    if (m_parameters)
    {
        check(NVSDK_NGX_D3D11_DestroyParameters(m_parameters), "기능 정보 해제");
        m_parameters = nullptr;
    }
    check(NVSDK_NGX_D3D11_Shutdown1(m_context->renderer().device()), "NGX 종료");
    m_ngx_initialized = false;
}
}
