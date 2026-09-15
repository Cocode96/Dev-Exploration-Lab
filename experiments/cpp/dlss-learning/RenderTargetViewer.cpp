#include "RenderTargetViewer.h"
#include "define_render.h"

#include <d3dcompiler.h>
#include <imgui.h>
#include <backends/imgui_impl_dx11.h>
#include <backends/imgui_impl_win32.h>

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <vector>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

RenderTargetViewer::~RenderTargetViewer()
{
    if (m_imgui_dx11) ImGui_ImplDX11_Shutdown();
    if (m_imgui_win32) ImGui_ImplWin32_Shutdown();
    if (m_imgui_context) ImGui::DestroyContext();
    if (m_context) m_context->ClearState();
    if (m_window) DestroyWindow(m_window);
    UnregisterClassW(L"DlssRenderTargetViewer", GetModuleHandleW(nullptr));
}

LRESULT CALLBACK RenderTargetViewer::window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    if (ImGui_ImplWin32_WndProcHandler(window, message, wparam, lparam))
        return 1;
    auto* viewer = reinterpret_cast<RenderTargetViewer*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (message == WM_NCCREATE)
    {
        viewer = static_cast<RenderTargetViewer*>(reinterpret_cast<CREATESTRUCTW*>(lparam)->lpCreateParams);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(viewer));
    }
    if (message == WM_SIZE && viewer && wparam != SIZE_MINIMIZED)
    {
        viewer->m_window_width = LOWORD(lparam);
        viewer->m_window_height = HIWORD(lparam);
        viewer->m_resize_pending = true;
        return 0;
    }
    if (message == WM_CLOSE)
    {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

bool RenderTargetViewer::create_target(RenderTarget& target, UINT width, UINT height, bool unordered_access)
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
    return SUCCEEDED(m_device->CreateTexture2D(&desc, nullptr, &target.texture))
        && SUCCEEDED(m_device->CreateRenderTargetView(target.texture.Get(), nullptr, &target.rtv))
        && SUCCEEDED(m_device->CreateShaderResourceView(target.texture.Get(), nullptr, &target.srv));
}

bool RenderTargetViewer::resize_back_buffer()
{
    m_context->OMSetRenderTargets(0, nullptr, nullptr);
    m_back_buffer_rtv.Reset();
    m_back_buffer.Reset();
    if (FAILED(m_swap_chain->ResizeBuffers(0, m_window_width, m_window_height, DXGI_FORMAT_UNKNOWN, 0)))
        return false;
    m_resize_pending = false;
    return SUCCEEDED(m_swap_chain->GetBuffer(0, IID_PPV_ARGS(&m_back_buffer)))
        && SUCCEEDED(m_device->CreateRenderTargetView(m_back_buffer.Get(), nullptr, &m_back_buffer_rtv));
}

bool RenderTargetViewer::initialize(IDXGIFactory6* factory, ID3D11Device* device,
    ID3D11DeviceContext* context, const filesystem::path& shader_path, bool hidden)
{
    m_device = device;
    m_context = context;
    ImGui_ImplWin32_EnableDpiAwareness();
    WNDCLASSEXW window_class{sizeof(WNDCLASSEXW)};
    window_class.lpfnWndProc = window_proc;
    window_class.hInstance = GetModuleHandleW(nullptr);
    window_class.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    window_class.lpszClassName = L"DlssRenderTargetViewer";
    if (!RegisterClassExW(&window_class)) return false;
    RECT rect{0, 0, static_cast<LONG>(m_window_width), static_cast<LONG>(m_window_height)};
    AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);
    m_window = CreateWindowExW(0, window_class.lpszClassName, L"DLSS - Render Targets",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, rect.right - rect.left, rect.bottom - rect.top,
        nullptr, nullptr, window_class.hInstance, this);
    if (!m_window) return false;

    DXGI_SWAP_CHAIN_DESC1 swap_desc{};
    swap_desc.Width = m_window_width;
    swap_desc.Height = m_window_height;
    swap_desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    swap_desc.SampleDesc.Count = 1;
    swap_desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    swap_desc.BufferCount = 2;
    swap_desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    if (FAILED(factory->CreateSwapChainForHwnd(device, m_window, &swap_desc, nullptr, nullptr, &m_swap_chain)))
        return false;
    factory->MakeWindowAssociation(m_window, DXGI_MWA_NO_ALT_ENTER);
    if (!resize_back_buffer()
        || !create_target(m_input, RenderConfig::input_width, RenderConfig::input_height, false)
        || !create_target(m_output, RenderConfig::output_width, RenderConfig::output_height, true))
        return false;

    ComPtr<ID3DBlob> vs_blob, ps_blob, errors;
    if (FAILED(D3DCompileFromFile(shader_path.c_str(), nullptr, nullptr, "VSMain", "vs_5_0",
        D3DCOMPILE_ENABLE_STRICTNESS, 0, &vs_blob, &errors)))
    {
        if (errors) cerr << static_cast<const char*>(errors->GetBufferPointer());
        return false;
    }
    errors.Reset();
    if (FAILED(D3DCompileFromFile(shader_path.c_str(), nullptr, nullptr, "PSMain", "ps_5_0",
        D3DCOMPILE_ENABLE_STRICTNESS, 0, &ps_blob, &errors)))
    {
        if (errors) cerr << static_cast<const char*>(errors->GetBufferPointer());
        return false;
    }
    if (FAILED(device->CreateVertexShader(vs_blob->GetBufferPointer(), vs_blob->GetBufferSize(), nullptr, &m_vertex_shader))
        || FAILED(device->CreatePixelShader(ps_blob->GetBufferPointer(), ps_blob->GetBufferSize(), nullptr, &m_pixel_shader)))
        return false;
    D3D11_RASTERIZER_DESC raster{};
    raster.FillMode = D3D11_FILL_SOLID;
    raster.CullMode = D3D11_CULL_NONE;
    raster.DepthClipEnable = TRUE;
    if (FAILED(device->CreateRasterizerState(&raster, &m_rasterizer))) return false;

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    m_imgui_context = true;
    auto& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    if (!io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\malgun.ttf", 18.0f,
        nullptr, io.Fonts->GetGlyphRangesKorean())) io.Fonts->AddFontDefault();
    ImGui::StyleColorsDark();
    auto& style = ImGui::GetStyle();
    style.WindowPadding = {20, 20};
    style.ItemSpacing = {12, 12};
    style.Colors[ImGuiCol_WindowBg] = {0.055f, 0.065f, 0.09f, 1};
    m_imgui_win32 = ImGui_ImplWin32_Init(m_window);
    if (!m_imgui_win32) return false;
    m_imgui_dx11 = ImGui_ImplDX11_Init(device, context);
    if (!m_imgui_dx11) return false;
    if (!hidden) ShowWindow(m_window, SW_SHOWDEFAULT);
    return true;
}

bool RenderTargetViewer::process_messages()
{
    MSG message{};
    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
    {
        if (message.message == WM_QUIT) return false;
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    if (IsIconic(m_window)) WaitMessage();
    return true;
}

bool RenderTargetViewer::render_input()
{
    if (m_resize_pending && !resize_back_buffer()) return false;
    // 이전 프레임의 ImGui 읽기 바인딩을 해제한 뒤 같은 텍스처에 렌더링한다.
    ID3D11ShaderResourceView* no_srv = nullptr;
    m_context->PSSetShaderResources(0, 1, &no_srv);
    const float input_clear[] = {0.025f, 0.035f, 0.06f, 1};
    const float output_clear[] = {0.07f, 0.08f, 0.10f, 1};
    m_context->ClearRenderTargetView(m_input.rtv.Get(), input_clear);
    m_context->ClearRenderTargetView(m_output.rtv.Get(), output_clear);
    ID3D11RenderTargetView* target = m_input.rtv.Get();
    m_context->OMSetRenderTargets(1, &target, nullptr);
    m_context->OMSetBlendState(nullptr, nullptr, 0xFFFFFFFF);
    m_context->OMSetDepthStencilState(nullptr, 0);
    const D3D11_VIEWPORT viewport{0, 0, static_cast<float>(RenderConfig::input_width),
        static_cast<float>(RenderConfig::input_height), 0, 1};
    m_context->RSSetViewports(1, &viewport);
    m_context->RSSetState(m_rasterizer.Get());
    m_context->IASetInputLayout(nullptr);
    m_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    m_context->VSSetShader(m_vertex_shader.Get(), nullptr, 0);
    m_context->PSSetShader(m_pixel_shader.Get(), nullptr, 0);
    m_context->Draw(3, 0);
    // DLSS와 ImGui가 입력으로 읽을 수 있도록 쓰기 바인딩을 해제한다.
    m_context->OMSetRenderTargets(0, nullptr, nullptr);
    return true;
}

void RenderTargetViewer::show_target(const char* title, const RenderTarget& target, UINT width, UINT height)
{
    ImGui::TextUnformatted(title);
    ImGui::TextDisabled("%u x %u  |  RGBA8", width, height);
    const ImVec2 space = ImGui::GetContentRegionAvail();
    const float image_width = max(1.0f, min(space.x, space.y * 16.0f / 9.0f));
    const auto texture_id = static_cast<ImTextureID>(reinterpret_cast<uintptr_t>(target.srv.Get()));
    ImGui::Image(texture_id, {image_width, image_width * 9.0f / 16.0f});
}

bool RenderTargetViewer::present(bool output_ready, const char* support_status, const filesystem::path& capture_path)
{
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
    ImGui::SetNextWindowPos({0, 0});
    ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
    ImGui::Begin("Render Targets", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove
        | ImGuiWindowFlags_NoSavedSettings);
    ImGui::Text("DLSS / Render Targets    %s", RenderConfig::version);
    ImGui::TextUnformatted("입력 렌더링  ->  DLSS 재구성  ->  출력 텍스처  ->  ImGui 표시");
    ImGui::TextDisabled("NGX: %s", support_status);
    ImGui::Separator();
    ImGui::TextColored({0.95f, 0.73f, 0.34f, 1}, "%s", output_ready
        ? "DLSS 출력 연결됨" : "DLSS 미연결: 오른쪽은 생성 후 배경색으로 초기화한 출력 텍스처입니다.");
    ImGui::TextUnformatted("양쪽 미리보기의 표시 크기는 같아도 실제 텍스처 해상도는 다릅니다.");
    if (ImGui::BeginTable("Targets", 2, ImGuiTableFlags_SizingStretchSame))
    {
        ImGui::TableNextColumn();
        show_target("입력 / DX11이 렌더링한 색상", m_input, RenderConfig::input_width, RenderConfig::input_height);
        ImGui::TableNextColumn();
        show_target("출력 / DLSS가 기록할 텍스처", m_output, RenderConfig::output_width, RenderConfig::output_height);
        ImGui::EndTable();
    }
    ImGui::End();
    ImGui::Render();
    const float clear[] = {0.055f, 0.065f, 0.09f, 1};
    m_context->ClearRenderTargetView(m_back_buffer_rtv.Get(), clear);
    ID3D11RenderTargetView* target = m_back_buffer_rtv.Get();
    m_context->OMSetRenderTargets(1, &target, nullptr);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    // Present 전에 캡처해야 방금 렌더링한 백버퍼 내용을 보존할 수 있다.
    if (!capture_path.empty() && !capture(capture_path)) return false;
    return SUCCEEDED(m_swap_chain->Present(1, 0));
}

bool RenderTargetViewer::capture(const filesystem::path& path)
{
    D3D11_TEXTURE2D_DESC desc{};
    m_back_buffer->GetDesc(&desc);
    desc.Usage = D3D11_USAGE_STAGING;
    desc.BindFlags = 0;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ComPtr<ID3D11Texture2D> staging;
    if (FAILED(m_device->CreateTexture2D(&desc, nullptr, &staging))) return false;
    m_context->CopyResource(staging.Get(), m_back_buffer.Get());
    D3D11_MAPPED_SUBRESOURCE mapped{};
    if (FAILED(m_context->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &mapped))) return false;
    vector<uint8_t> pixels(static_cast<size_t>(desc.Width) * desc.Height * 4);
    for (UINT y = 0; y < desc.Height; ++y)
        for (UINT x = 0; x < desc.Width; ++x)
        {
            const auto* source = static_cast<const uint8_t*>(mapped.pData) + y * mapped.RowPitch + x * 4;
            auto* destination = pixels.data() + (static_cast<size_t>(y) * desc.Width + x) * 4;
            destination[0] = source[2]; destination[1] = source[1];
            destination[2] = source[0]; destination[3] = 255;
        }
    m_context->Unmap(staging.Get(), 0);
    BITMAPFILEHEADER file{};
    file.bfType = 0x4D42;
    file.bfOffBits = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
    file.bfSize = file.bfOffBits + static_cast<DWORD>(pixels.size());
    BITMAPINFOHEADER bitmap{};
    bitmap.biSize = sizeof(bitmap);
    bitmap.biWidth = static_cast<LONG>(desc.Width);
    bitmap.biHeight = -static_cast<LONG>(desc.Height);
    bitmap.biPlanes = 1;
    bitmap.biBitCount = 32;
    ofstream output(path, ios::binary);
    output.write(reinterpret_cast<const char*>(&file), sizeof(file));
    output.write(reinterpret_cast<const char*>(&bitmap), sizeof(bitmap));
    output.write(reinterpret_cast<const char*>(pixels.data()), pixels.size());
    return output.good();
}

void RenderTargetViewer::resize_for_validation()
{
    SetWindowPos(m_window, nullptr, 0, 0, 1120, 650, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
}
