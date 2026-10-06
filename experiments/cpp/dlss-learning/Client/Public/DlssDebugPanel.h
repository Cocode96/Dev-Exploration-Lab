#pragma once

struct ID3D11ShaderResourceView;
namespace Engine { class ApplicationContext; }

namespace Client
{
class DlssDebugPanel final
{
public:
    void render(Engine::ApplicationContext& context);

private:
    void render_target(const char* title, ID3D11ShaderResourceView* texture, unsigned int width, unsigned int height);
};
}
