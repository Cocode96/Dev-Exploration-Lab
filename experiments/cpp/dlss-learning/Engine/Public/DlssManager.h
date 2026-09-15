#pragma once

#include <nvsdk_ngx.h>
#include <filesystem>

namespace Engine
{
using namespace std;
class ApplicationContext;

class DlssManager final
{
public:
    DlssManager() = default;
    ~DlssManager();
    DlssManager(const DlssManager&) = delete;
    DlssManager& operator=(const DlssManager&) = delete;

    bool initialize(ApplicationContext& context, const filesystem::path& directory);
    void render();
    void shutdown();
    bool output_ready() const { return m_output_ready; }
    const char* status() const { return m_status; }

private:
    bool query_support();
    bool create_feature();
    bool evaluate();
    void release_feature();
    bool check(NVSDK_NGX_Result result, const char* operation);

    ApplicationContext* m_context{};
    NVSDK_NGX_Parameter* m_parameters{};
    NVSDK_NGX_Handle* m_feature{};
    bool m_ngx_initialized{};
    bool m_output_ready{};
    const char* m_status = "NGX 초기화 전";
};
}
