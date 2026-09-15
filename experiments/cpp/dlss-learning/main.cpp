#include <nvsdk_ngx.h>
#include "RenderTargetViewer.h"
#include "define_render.h"

#include <Windows.h>
#include <d3d11.h>
#include <dxgi1_6.h>
#include <wrl/client.h>

#include <filesystem>
#include <iomanip>
#include <iostream>
#include <string_view>
#include <vector>
#include <d3d11sdklayers.h>

using namespace std;
using Microsoft::WRL::ComPtr;

namespace
{
void print_ngx_failure(const char* operation, NVSDK_NGX_Result result)
{
    cerr << operation << " failed: 0x" << hex << static_cast<unsigned int>(result) << dec << '\n';
}

int run(bool smoke_test)
{
    cout << "DLSS Learning " << RenderConfig::version << '\n';
    ComPtr<IDXGIFactory6> factory;
    if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory))))
    {
        cerr << "DXGI factory creation failed.\n";
        return 1;
    }

    ComPtr<IDXGIAdapter1> adapter;
    for (UINT index = 0;; ++index)
    {
        ComPtr<IDXGIAdapter1> candidate;
        const HRESULT result = factory->EnumAdapterByGpuPreference(
            index, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&candidate));
        if (result == DXGI_ERROR_NOT_FOUND)
            break;
        if (FAILED(result))
        {
            cerr << "GPU enumeration failed.\n";
            return 1;
        }
        DXGI_ADAPTER_DESC1 desc{};
        if (FAILED(candidate->GetDesc1(&desc)))
            continue;
        // 내장 GPU가 함께 있는 노트북에서 NVIDIA 하드웨어 장치를 선택한다.
        if (desc.VendorId == 0x10DE && !(desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE))
        {
            adapter = candidate;
            wcout << L"GPU: " << desc.Description << L'\n';
            break;
        }
    }
    if (!adapter)
    {
        cerr << "No NVIDIA hardware adapter found.\n";
        return 1;
    }

    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> context;
    const D3D_FEATURE_LEVEL requested = D3D_FEATURE_LEVEL_11_0;
    const UINT device_flags = smoke_test ? D3D11_CREATE_DEVICE_DEBUG : 0;
    if (FAILED(D3D11CreateDevice(adapter.Get(), D3D_DRIVER_TYPE_UNKNOWN, nullptr, device_flags,
        &requested, 1, D3D11_SDK_VERSION, &device, nullptr, &context)))
    {
        cerr << "DX11 device creation failed.\n";
        return 1;
    }
    cout << "DX11 device: OK\n";

    wchar_t module_path[32768]{};
    const DWORD length = GetModuleFileNameW(nullptr, module_path, 32768);
    if (length == 0 || length >= 32768)
        return 1;
    const auto app_directory = filesystem::path(module_path).parent_path();
    RenderTargetViewer viewer;
    if (!viewer.initialize(factory.Get(), device.Get(), context.Get(), app_directory / "Scene.hlsl", smoke_test))
    {
        cerr << "Render target viewer initialization failed.\n";
        return 1;
    }
    const auto log_directory = app_directory / "ngx-logs";
    filesystem::create_directories(log_directory);
    const auto search_directory = app_directory.wstring();
    const wchar_t* search_paths[] = {search_directory.c_str()};
    NVSDK_NGX_FeatureCommonInfo info{};
    info.PathListInfo.Path = search_paths;
    info.PathListInfo.Length = 1;

    // ProjectID는 이 실험의 고유 식별자이며 NVIDIA가 발급하는 ApplicationID와 다르다.
    const auto init_result = NVSDK_NGX_D3D11_Init_with_ProjectID(
        "a8b9e375-5f79-4d9f-b0b5-2217e270ca64", NVSDK_NGX_ENGINE_TYPE_CUSTOM,
        RenderConfig::version, log_directory.c_str(), device.Get(), &info);
    if (NVSDK_NGX_FAILED(init_result))
    {
        print_ngx_failure("NGX initialization", init_result);
        return 1;
    }
    cout << "NGX initialization: OK\n";

    NVSDK_NGX_Parameter* parameters = nullptr;
    const auto capability_result = NVSDK_NGX_D3D11_GetCapabilityParameters(&parameters);
    int exit_code = 0;
    if (NVSDK_NGX_FAILED(capability_result))
    {
        print_ngx_failure("Capability parameters", capability_result);
        exit_code = 1;
    }
    else
    {
        cout << "Capability parameters: OK\n";
        int available = 0;
        // TODO: SDK에서 DLSS 지원 여부를 읽어 available에 저장한다.
        // 아래 임시 값을 실제 조회 호출로 교체한다.
        const auto result = NVSDK_NGX_Result_FAIL_NotImplemented;
        const char* support_status = "지원 여부 조회 전";
        if (result == NVSDK_NGX_Result_FAIL_NotImplemented)
            cout << "TODO: query DLSS availability here in main.cpp.\n";
        else if (NVSDK_NGX_FAILED(result))
        {
            print_ngx_failure("Availability query", result);
            support_status = "지원 여부 조회 실패";
            exit_code = 1;
        }
        else
        {
            cout << "DLSS Super Resolution: " << (available ? "available" : "unavailable") << '\n';
            support_status = available ? "DLSS 사용 가능" : "DLSS 사용 불가";
        }

        // TODO: 깊이, 모션 벡터, 지터 입력을 준비한 뒤 이 위치에서 DLSS 기능을 생성한다.
        unsigned int frame = 0;
        while (viewer.process_messages())
        {
            if (smoke_test && frame == 3) viewer.resize_for_validation();
            if (!viewer.render_input())
            {
                cerr << "Input rendering failed.\n";
                exit_code = 1;
                break;
            }

            // TODO: 이 위치에서 DLSS를 실행한다.
            // 입력: viewer.input_texture() / 출력: viewer.output_texture()
            // 색상 외에 깊이, 모션 벡터, 지터도 준비해야 한다.
            const bool output_ready = false;

            const auto capture_path = smoke_test && frame == 5
                ? app_directory / "render-targets.bmp" : filesystem::path{};
            if (!viewer.present(output_ready, support_status, capture_path))
            {
                cerr << "ImGui presentation failed.\n";
                exit_code = 1;
                break;
            }
            ++frame;
            if (smoke_test && frame == 6) break;
        }
        if (smoke_test)
        {
            ComPtr<ID3D11InfoQueue> info_queue;
            if (FAILED(device.As(&info_queue))) exit_code = 1;
            else
            {
                for (UINT64 index = 0; index < info_queue->GetNumStoredMessages(); ++index)
                {
                    SIZE_T size = 0;
                    info_queue->GetMessage(index, nullptr, &size);
                    vector<unsigned char> storage(size);
                    auto* message = reinterpret_cast<D3D11_MESSAGE*>(storage.data());
                    if (SUCCEEDED(info_queue->GetMessage(index, message, &size))
                        && message->Severity <= D3D11_MESSAGE_SEVERITY_WARNING)
                    {
                        cerr << "D3D11 validation: " << message->pDescription << '\n';
                        exit_code = 1;
                    }
                }
            }
            cout << "Rendered frames: " << frame << "; resize and capture: "
                << (exit_code == 0 && frame == 6 ? "OK" : "FAILED") << '\n';
            if (frame != 6) exit_code = 1;
        }

        // TODO: 기능을 생성했다면 이 위치에서 DLSS 기능 핸들을 해제한다.

        // SDK에서 받은 메모리는 SDK 함수로 해제한다.
        const auto destroy_result = NVSDK_NGX_D3D11_DestroyParameters(parameters);
        if (NVSDK_NGX_FAILED(destroy_result))
        {
            print_ngx_failure("Parameter cleanup", destroy_result);
            exit_code = 1;
        }
    }
    const auto shutdown_result = NVSDK_NGX_D3D11_Shutdown1(device.Get());
    if (NVSDK_NGX_FAILED(shutdown_result))
    {
        print_ngx_failure("NGX shutdown", shutdown_result);
        exit_code = 1;
    }
    return exit_code;
}
}

int main(int argc, char** argv)
{
    try
    {
        return run(argc > 1 && string_view(argv[1]) == "--smoke-test");
    }
    catch (const exception& error)
    {
        cerr << error.what() << '\n';
        return 1;
    }
}
