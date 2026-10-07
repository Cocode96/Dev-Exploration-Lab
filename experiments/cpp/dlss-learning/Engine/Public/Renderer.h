#pragma once

#include <Windows.h>
#include <d3d11.h>
#include <dxgi1_6.h>
#include <wrl/client.h>
#include <filesystem>
#include <array>
#include <cstdint>

namespace Engine
{
using namespace std;
using Microsoft::WRL::ComPtr;
class ApplicationContext;

class Renderer final
{
public:
    Renderer() = default;
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    bool initialize(ApplicationContext& context, HWND window, unsigned int width, unsigned int height);
    bool create_scene(const filesystem::path& shader_path);
    void request_resize(unsigned int width, unsigned int height);
    bool render_input();
    bool present();
    bool scene_ready() const { return m_scene_ready; }
    ID3D11Device* device() const { return m_device.Get(); }
    ID3D11DeviceContext* device_context() const { return m_device_context.Get(); }
    ID3D11Texture2D* input_texture() const { return m_input.texture.Get(); }
    ID3D11Texture2D* output_texture() const { return m_output.texture.Get(); }
    ID3D11ShaderResourceView* input_srv() const { return m_scene_ready ? m_input.srv.Get() : nullptr; }
    ID3D11ShaderResourceView* output_srv() const { return m_scene_ready ? m_output.srv.Get() : nullptr; }
#ifdef DLSS_MUSEUM
    bool upload_museum_image(unsigned int index, const uint32_t* pixels, unsigned int width, unsigned int height);
    ID3D11ShaderResourceView* museum_srv(unsigned int index) const;
    ID3D11SamplerState* museum_sampler() const { return m_museum_sampler.Get(); }
#endif

private:
    struct RenderTarget
    {
        ComPtr<ID3D11Texture2D> texture;
        ComPtr<ID3D11RenderTargetView> rtv;
        ComPtr<ID3D11ShaderResourceView> srv;
    };
    bool create_target(RenderTarget& target, unsigned int width, unsigned int height, bool unordered_access);
    bool resize_back_buffer();
    bool check(HRESULT result, const char* operation);

    ApplicationContext* m_context{};
    unsigned int m_width{};
    unsigned int m_height{};
    bool m_resize_pending{};
    bool m_scene_ready{};
    ComPtr<ID3D11Device> m_device;
    ComPtr<ID3D11DeviceContext> m_device_context;
    ComPtr<IDXGISwapChain1> m_swap_chain;
    ComPtr<ID3D11RenderTargetView> m_back_buffer_rtv;
    RenderTarget m_input;
    RenderTarget m_output;
#ifdef DLSS_MUSEUM
    array<RenderTarget, 8> m_museum_targets;
    ComPtr<ID3D11SamplerState> m_museum_sampler;
#endif
    ComPtr<ID3D11VertexShader> m_vertex_shader;
    ComPtr<ID3D11PixelShader> m_pixel_shader;
    ComPtr<ID3D11RasterizerState> m_rasterizer;
};
}
