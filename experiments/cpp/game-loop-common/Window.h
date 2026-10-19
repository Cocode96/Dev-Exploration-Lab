#pragma once
#include <Windows.h>
#include <d3d11.h>
#include <functional>
namespace Lab
{
class Window final
{
  public:
    Window() = default;
    Window(const Window &) = delete;
    Window &operator=(const Window &) = delete;
    ~Window();
    int run(const wchar_t *title,
            const std::function<void(ID3D11Device *, ID3D11DeviceContext *)> &draw);
    float scale() const
    {
        return m_scale;
    }

  private:
    void create_target();
    static LRESULT CALLBACK window_proc(HWND, UINT, WPARAM, LPARAM);
    HWND m_window = nullptr;
    ID3D11Device *m_device = nullptr;
    ID3D11DeviceContext *m_context = nullptr;
    IDXGISwapChain *m_swap_chain = nullptr;
    ID3D11RenderTargetView *m_target = nullptr;
    bool m_platform_ready = false, m_renderer_ready = false;
    UINT m_resize_width = 0, m_resize_height = 0;
    float m_scale = 1;
    std::function<void(ID3D11Device *, ID3D11DeviceContext *)> m_draw;
};
} // namespace Lab
