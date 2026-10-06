#pragma once
#include <d3d11.h>
#include <wrl/client.h>
#include <DirectXMath.h>
#include <array>
#include <filesystem>
#include <string>
#include <vector>

namespace Engine
{
using namespace std;
using namespace DirectX;
using Microsoft::WRL::ComPtr;
class Renderer;

class VillageScene final
{
  public:
    struct Settings
    {
        bool paused{};
        bool camera_paused{};
        bool residents_paused{};
        bool jitter{true};
        bool reproject{true};
        bool reject_depth{true};
        float history_weight{0.85f};
        float speed{1};
        int resolution{1};
        int camera{};
        int diagnostic{1}; // 1 depth, 2 motion, 3 rejected history
    };
    bool initialize(Renderer &renderer, const filesystem::path &directory);
    bool render(Renderer &renderer, const Settings &settings, float delta);
    void reset_history()
    {
        m_reset = true;
    }
    bool ready() const
    {
        return m_ready;
    }
    const string &error() const
    {
        return m_error;
    }
    ID3D11ShaderResourceView *view(int index) const;
    int resident_count() const
    {
        return static_cast<int>(m_residents.size());
    }
    unsigned int triangle_count() const
    {
        return m_triangles;
    }
    bool verify_readback(Renderer &renderer);
    static bool verify_paths();

  private:
    struct Vertex
    {
        XMFLOAT3 position;
        XMFLOAT3 previous;
        XMFLOAT3 normal;
        XMFLOAT2 uv;
    };
    struct Sample
    {
        XMFLOAT3 position;
        XMFLOAT3 normal;
        XMFLOAT2 uv;
    };
    struct Mesh
    {
        uint32_t count{}, frames{};
        float duration{};
        vector<Sample> samples;
        ComPtr<ID3D11Buffer> buffer;
    };
    struct Target
    {
        ComPtr<ID3D11Texture2D> texture;
        ComPtr<ID3D11RenderTargetView> rtv;
        ComPtr<ID3D11ShaderResourceView> srv;
    };
    struct Object
    {
        int mesh{};
        XMMATRIX world;
    };
    struct Resident
    {
        int node{}, destination{}, previous_node{-1}, skin{};
        uint32_t random{};
        float wait{}, phase{}, angle{}, blend{};
        XMFLOAT3 position{};
        XMMATRIX world, previous_world;
        vector<Vertex> vertices;
        ComPtr<ID3D11Buffer> buffer;
    };
    struct Constants
    {
        XMMATRIX world, current_vp, previous_world, previous_vp;
        XMFLOAT4 parameters; // weight, reproject, reject, reset
        XMFLOAT4 display;    // diagnostic, input width, input height, reserved
    };
    static XMFLOAT3 path_point(int mode, float time);
    static XMFLOAT3 waypoint(int node);
    bool load_mesh(ID3D11Device *device, const filesystem::path &path, Mesh &mesh);
    bool load_texture(ID3D11Device *device, const filesystem::path &path, ComPtr<ID3D11ShaderResourceView> &srv);
    bool target(ID3D11Device *device, Target &result, int width, int height, DXGI_FORMAT format);
    void update_residents(ID3D11DeviceContext *context, float delta);
    void draw_scene(ID3D11DeviceContext *context, bool reference);
    void post_process(ID3D11DeviceContext *context, Target &output, int mode);
    bool m_ready{}, m_reset{true};
    string m_error;
    float m_time{}, m_camera_time{};
    int m_resolution{-1}, m_camera{-1}, m_history_index{};
    unsigned int m_triangles{}, m_frame{};
    array<Mesh, 11> m_meshes;
    vector<Object> m_objects;
    vector<Resident> m_residents;
    array<ComPtr<ID3D11ShaderResourceView>, 4> m_textures;
    Target m_color, m_motion, m_reference, m_current, m_diagnostic, m_temporal;
    array<Target, 2> m_history;
    ComPtr<ID3D11DepthStencilView> m_depth, m_reference_depth;
    ComPtr<ID3D11VertexShader> m_vs, m_fullscreen_vs;
    ComPtr<ID3D11PixelShader> m_ps, m_post_ps;
    ComPtr<ID3D11InputLayout> m_layout;
    ComPtr<ID3D11Buffer> m_constants;
    ComPtr<ID3D11RasterizerState> m_raster;
    ComPtr<ID3D11DepthStencilState> m_depth_state;
    ComPtr<ID3D11SamplerState> m_sampler;
    Constants m_data{};
    XMMATRIX m_reference_vp;
};
} // namespace Engine
