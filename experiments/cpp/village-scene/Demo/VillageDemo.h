#pragma once
#include "VillageScene.h"
#include <Windows.h>

namespace Village
{
class VillageDemo final
{
public:
    ~VillageDemo();
    int run(HINSTANCE instance, bool verify);
private:
    static LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
    bool initialize(HINSTANCE instance, bool verify);
    bool resize();
    bool frame(float delta);
    HWND m_window{};
    HINSTANCE m_instance{};
    bool m_ui{}, m_resize{}, m_verify{};
    int m_view{};
    ComPtr<ID3D11Device> m_device;
    ComPtr<ID3D11DeviceContext> m_context;
    ComPtr<IDXGISwapChain> m_swapchain;
    ComPtr<ID3D11RenderTargetView> m_backbuffer;
    VillageScene m_scene;
    VillageScene::Settings m_settings;
    filesystem::path m_directory;
};
}
