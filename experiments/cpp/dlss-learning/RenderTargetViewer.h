#pragma once

#include <Windows.h>
#include <d3d11.h>
#include <dxgi1_6.h>
#include <wrl/client.h>

#include <filesystem>

using namespace std;
using Microsoft::WRL::ComPtr;

class RenderTargetViewer final
{
public:
    ~RenderTargetViewer();
    bool initialize(IDXGIFactory6* factory, ID3D11Device* device,
        ID3D11DeviceContext* context, const filesystem::path& shader_path, bool hidden);
    bool process_messages();
    bool render_input();
    bool present(bool output_ready, const char* support_status, const filesystem::path& capture_path = {});
    void resize_for_validation();

    ID3D11Texture2D* input_texture() const { return m_input.texture.Get(); }
    ID3D11Texture2D* output_texture() const { return m_output.texture.Get(); }

private:
    struct RenderTarget
    {
        ComPtr<ID3D11Texture2D> texture;
        ComPtr<ID3D11RenderTargetView> rtv;
        ComPtr<ID3D11ShaderResourceView> srv;
    };

    static LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
    bool create_target(RenderTarget& target, UINT width, UINT height, bool unordered_access);
    bool resize_back_buffer();
    bool capture(const filesystem::path& path);
    void show_target(const char* title, const RenderTarget& target, UINT width, UINT height);

    HWND m_window{};
    UINT m_window_width = 1280;
    UINT m_window_height = 640;
    bool m_resize_pending = false;
    bool m_imgui_context = false;
    bool m_imgui_win32 = false;
    bool m_imgui_dx11 = false;
    ComPtr<ID3D11Device> m_device;
    ComPtr<ID3D11DeviceContext> m_context;
    ComPtr<IDXGISwapChain1> m_swap_chain;
    ComPtr<ID3D11Texture2D> m_back_buffer;
    ComPtr<ID3D11RenderTargetView> m_back_buffer_rtv;
    RenderTarget m_input;
    RenderTarget m_output;
    ComPtr<ID3D11VertexShader> m_vertex_shader;
    ComPtr<ID3D11PixelShader> m_pixel_shader;
    ComPtr<ID3D11RasterizerState> m_rasterizer;
};
