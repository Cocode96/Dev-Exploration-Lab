#include "Image.h"
#include <Windows.h>
#include <objbase.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <stdexcept>
#include <vector>
namespace LabConsole
{
using Microsoft::WRL::ComPtr;
Image::~Image()
{
    clear();
}
void Image::clear()
{
    if (m_view)
        m_view->Release();
    m_view = nullptr;
    m_width = m_height = 0;
}
void Image::load(ID3D11Device *device, const std::filesystem::path &file)
{
    clear();
    const auto check = [](HRESULT result) {
        if (FAILED(result))
            throw std::runtime_error("화면 기록을 읽지 못했습니다.");
    };
    ComPtr<IWICImagingFactory> factory;
    ComPtr<IWICBitmapDecoder> decoder;
    ComPtr<IWICBitmapFrameDecode> frame;
    ComPtr<IWICFormatConverter> converter;
    check(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                           IID_PPV_ARGS(&factory)));
    check(factory->CreateDecoderFromFilename(file.c_str(), nullptr, GENERIC_READ,
                                             WICDecodeMetadataCacheOnDemand, &decoder));
    check(decoder->GetFrame(0, &frame));
    check(factory->CreateFormatConverter(&converter));
    check(converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppRGBA,
                                WICBitmapDitherTypeNone, nullptr, 0,
                                WICBitmapPaletteTypeCustom));
    UINT width = 0, height = 0;
    check(converter->GetSize(&width, &height));
    if (!width || !height || width > 8192 || height > 8192)
        check(E_FAIL);
    std::vector<BYTE> pixels(size_t(width) * height * 4);
    check(converter->CopyPixels(nullptr, width * 4, static_cast<UINT>(pixels.size()),
                                pixels.data()));
    D3D11_TEXTURE2D_DESC desc{};
    desc.Width = width;
    desc.Height = height;
    desc.MipLevels = desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_IMMUTABLE;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    const D3D11_SUBRESOURCE_DATA data{pixels.data(), width * 4, 0};
    ComPtr<ID3D11Texture2D> texture;
    check(device->CreateTexture2D(&desc, &data, &texture));
    check(device->CreateShaderResourceView(texture.Get(), nullptr, &m_view));
    m_width = static_cast<float>(width);
    m_height = static_cast<float>(height);
}
} // namespace LabConsole
