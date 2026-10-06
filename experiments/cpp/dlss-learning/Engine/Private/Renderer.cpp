#include "Renderer.h"
#include "ApplicationContext.h"
#include "DebugUiManager.h"
#include "define_render.h"

#include <d3dcompiler.h>
#include <sstream>

namespace Engine
{
Renderer::~Renderer()
{
    if (m_device_context) m_device_context->ClearState();
}

bool Renderer::check(HRESULT result, const char* operation)
{
    if (SUCCEEDED(result)) return true;
    ostringstream message;
    message << operation << " 실패: 0x" << hex << static_cast<unsigned long>(result);
    m_context->debug_ui_manager().log(DebugLogLevel::Error, message.str());
    return false;
}

bool Renderer::initialize(ApplicationContext& context, HWND window, unsigned int width, unsigned int height)
{
    m_context = &context;
    m_width = width;
    m_height = height;
    ComPtr<IDXGIFactory6> factory;
    if (!check(CreateDXGIFactory1(IID_PPV_ARGS(&factory)), "DXGI 생성")) return false;
    ComPtr<IDXGIAdapter1> adapter;
    for (UINT index = 0;; ++index)
    {
        ComPtr<IDXGIAdapter1> candidate;
        const auto result = factory->EnumAdapterByGpuPreference(index,
            DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&candidate));
        if (result == DXGI_ERROR_NOT_FOUND) break;
        if (!check(result, "GPU 열거")) return false;
        DXGI_ADAPTER_DESC1 desc{};
        if (!check(candidate->GetDesc1(&desc), "GPU 정보 조회")) return false;
        if (desc.VendorId == 0x10DE && !(desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE))
        {
            adapter = candidate;
            break;
        }
    }
    if (!adapter)
    {
#ifndef DLSS_MUSEUM
        context.debug_ui_manager().log(DebugLogLevel::Error, "NVIDIA GPU를 찾을 수 없습니다.");
        return false;
#endif
    }
    const D3D_FEATURE_LEVEL requested = D3D_FEATURE_LEVEL_11_0;
    if (!check(D3D11CreateDevice(adapter.Get(), adapter ? D3D_DRIVER_TYPE_UNKNOWN : D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
        &requested, 1, D3D11_SDK_VERSION, &m_device, nullptr, &m_device_context), "DX11 장치 생성"))
        return false;
#ifdef DLSS_MUSEUM
    D3D11_SAMPLER_DESC sampler{};
    sampler.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
    sampler.AddressU = sampler.AddressV = sampler.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampler.MaxLOD = D3D11_FLOAT32_MAX;
    if (!check(m_device->CreateSamplerState(&sampler, &m_museum_sampler), "전시 표시 샘플러 생성")) return false;
#endif
    DXGI_SWAP_CHAIN_DESC1 desc{};
    desc.Width = width;
    desc.Height = height;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.BufferCount = 2;
    desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    if (!check(factory->CreateSwapChainForHwnd(m_device.Get(), window, &desc, nullptr, nullptr,
        &m_swap_chain), "스왑 체인 생성")) return false;
    factory->MakeWindowAssociation(window, DXGI_MWA_NO_ALT_ENTER);
    return resize_back_buffer();
}

bool Renderer::create_target(RenderTarget& target, unsigned int width, unsigned int height, bool unordered_access)
{
    D3D11_TEXTURE2D_DESC desc{};
    desc.Width = width;
    desc.Height = height;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    if (unordered_access) desc.BindFlags |= D3D11_BIND_UNORDERED_ACCESS;
    return check(m_device->CreateTexture2D(&desc, nullptr, &target.texture), "텍스처 생성")
        && check(m_device->CreateRenderTargetView(target.texture.Get(), nullptr, &target.rtv), "RTV 생성")
        && check(m_device->CreateShaderResourceView(target.texture.Get(), nullptr, &target.srv), "SRV 생성");
}

bool Renderer::create_scene(const filesystem::path& shader_path)
{
    if (!create_target(m_input, RenderConfig::input_width, RenderConfig::input_height, false)
        || !create_target(m_output, RenderConfig::output_width, RenderConfig::output_height, true))
        return false;
    ComPtr<ID3DBlob> vs_blob, ps_blob, errors;
    auto result = D3DCompileFromFile(shader_path.c_str(), nullptr, nullptr, "VSMain", "vs_5_0",
        D3DCOMPILE_ENABLE_STRICTNESS, 0, &vs_blob, &errors);
    if (!check(result, "Vertex Shader 컴파일"))
    {
        if (errors) m_context->debug_ui_manager().log(DebugLogLevel::Error,
            static_cast<const char*>(errors->GetBufferPointer()));
        return false;
    }
    errors.Reset();
    result = D3DCompileFromFile(shader_path.c_str(), nullptr, nullptr, "PSMain", "ps_5_0",
        D3DCOMPILE_ENABLE_STRICTNESS, 0, &ps_blob, &errors);
    if (!check(result, "Pixel Shader 컴파일"))
    {
        if (errors) m_context->debug_ui_manager().log(DebugLogLevel::Error,
            static_cast<const char*>(errors->GetBufferPointer()));
        return false;
    }
    if (!check(m_device->CreateVertexShader(vs_blob->GetBufferPointer(), vs_blob->GetBufferSize(),
        nullptr, &m_vertex_shader), "Vertex Shader 생성")
        || !check(m_device->CreatePixelShader(ps_blob->GetBufferPointer(), ps_blob->GetBufferSize(),
            nullptr, &m_pixel_shader), "Pixel Shader 생성")) return false;
    D3D11_RASTERIZER_DESC raster{};
    raster.FillMode = D3D11_FILL_SOLID;
    raster.CullMode = D3D11_CULL_NONE;
    raster.DepthClipEnable = TRUE;
    if (!check(m_device->CreateRasterizerState(&raster, &m_rasterizer), "Rasterizer 생성")) return false;
    m_scene_ready = true;
    m_context->debug_ui_manager().log(DebugLogLevel::Success, "입력/출력 렌더타겟과 삼각형 준비 완료");
    return true;
}

void Renderer::request_resize(unsigned int width, unsigned int height)
{
    if (!width || !height) return;
    m_width = width;
    m_height = height;
    m_resize_pending = true;
}

bool Renderer::resize_back_buffer()
{
    m_device_context->OMSetRenderTargets(0, nullptr, nullptr);
    m_back_buffer_rtv.Reset();
    if (!check(m_swap_chain->ResizeBuffers(0, m_width, m_height, DXGI_FORMAT_UNKNOWN, 0), "백버퍼 크기 변경"))
        return false;
    ComPtr<ID3D11Texture2D> back_buffer;
    if (!check(m_swap_chain->GetBuffer(0, IID_PPV_ARGS(&back_buffer)), "백버퍼 조회")) return false;
    m_resize_pending = false;
    return check(m_device->CreateRenderTargetView(back_buffer.Get(), nullptr, &m_back_buffer_rtv), "백버퍼 RTV 생성");
}

bool Renderer::render_input()
{
    if (m_resize_pending && !resize_back_buffer()) return false;
    if (!m_scene_ready) return true;
    ID3D11ShaderResourceView* no_srv = nullptr;
    m_device_context->PSSetShaderResources(0, 1, &no_srv);
    const float input_clear[] = {0.025f, 0.035f, 0.06f, 1};
    const float output_clear[] = {0.07f, 0.08f, 0.10f, 1};
    m_device_context->ClearRenderTargetView(m_input.rtv.Get(), input_clear);
    m_device_context->ClearRenderTargetView(m_output.rtv.Get(), output_clear);
    ID3D11RenderTargetView* target = m_input.rtv.Get();
    m_device_context->OMSetRenderTargets(1, &target, nullptr);
    m_device_context->OMSetBlendState(nullptr, nullptr, 0xFFFFFFFF);
    m_device_context->OMSetDepthStencilState(nullptr, 0);
    const D3D11_VIEWPORT viewport{0, 0, static_cast<float>(RenderConfig::input_width),
        static_cast<float>(RenderConfig::input_height), 0, 1};
    m_device_context->RSSetViewports(1, &viewport);
    m_device_context->RSSetState(m_rasterizer.Get());
    m_device_context->IASetInputLayout(nullptr);
    m_device_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    m_device_context->VSSetShader(m_vertex_shader.Get(), nullptr, 0);
    m_device_context->PSSetShader(m_pixel_shader.Get(), nullptr, 0);
    m_device_context->Draw(3, 0);
    m_device_context->OMSetRenderTargets(0, nullptr, nullptr);
    return true;
}

#ifdef DLSS_MUSEUM
bool Renderer::upload_museum_image(unsigned int index, const uint32_t* pixels, unsigned int width, unsigned int height)
{
    if (index >= m_museum_targets.size() || !pixels || !width || !height) return false;
    auto& target = m_museum_targets[index];
    if (!target.texture && !create_target(target, width, height, false)) return false;
    ID3D11ShaderResourceView* no_srv = nullptr;
    m_device_context->PSSetShaderResources(0, 1, &no_srv);
    m_device_context->UpdateSubresource(target.texture.Get(), 0, nullptr, pixels, width * sizeof(uint32_t), 0);
    return true;
}

ID3D11ShaderResourceView* Renderer::museum_srv(unsigned int index) const
{
    return index < m_museum_targets.size() ? m_museum_targets[index].srv.Get() : nullptr;
}
#endif

bool Renderer::present()
{
    const float clear[] = {0.055f, 0.065f, 0.09f, 1};
    m_device_context->ClearRenderTargetView(m_back_buffer_rtv.Get(), clear);
    ID3D11RenderTargetView* target = m_back_buffer_rtv.Get();
    m_device_context->OMSetRenderTargets(1, &target, nullptr);
    m_context->debug_ui_manager().render_draw_data();
    return check(m_swap_chain->Present(1, 0), "Present");
}
}
