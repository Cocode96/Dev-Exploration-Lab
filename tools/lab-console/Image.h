#pragma once
#include <d3d11.h>
#include <filesystem>
namespace LabConsole
{
class Image final
{
  public:
    Image() = default;
    Image(const Image &) = delete;
    Image &operator=(const Image &) = delete;
    ~Image();
    void clear();
    void load(ID3D11Device *device, const std::filesystem::path &file);
    ID3D11ShaderResourceView *view() const
    {
        return m_view;
    }
    float width() const
    {
        return m_width;
    }
    float height() const
    {
        return m_height;
    }

  private:
    ID3D11ShaderResourceView *m_view = nullptr;
    float m_width = 0, m_height = 0;
};
} // namespace LabConsole
