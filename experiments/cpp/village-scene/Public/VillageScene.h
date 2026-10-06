#pragma once
#include <d3d11.h>
#include "VillageSimulation.h"
#include <wrl/client.h>
#include <DirectXMath.h>
#include <array>
#include <filesystem>
#include <string>
#include <vector>

namespace Village
{
using namespace std;
using namespace DirectX;
using Microsoft::WRL::ComPtr;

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
        float motion_range{2}; // output pixels per frame for diagnostic saturation
        bool motion_include_jitter{}; // diagnostic only; reprojection always uses the original vectors
        bool jitter_comparison{}; // render an additional unjittered input at the same resolution
        int resolution{1};
        int camera{};
        int diagnostic{1}; // 1 depth, 2 motion, 3 rejected history
    };
    struct JitterAnalysis
    {
        bool valid{};
        array<float, 3> reference_difference{}; // mean absolute RGB difference: off, current, temporal
        float sampling_difference{}; // mean absolute RGB difference: off vs current
    };
    bool initialize(ID3D11Device* device, const filesystem::path &directory);
    bool render(ID3D11Device* device, ID3D11DeviceContext* context, const Settings &settings, float delta);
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
    XMFLOAT2 jitter_uv() const { return m_jitter_uv; }
    JitterAnalysis analyze_jitter(ID3D11Device* device, ID3D11DeviceContext* context) const;
    int resident_count() const
    {
        return static_cast<int>(m_residents.size());
    }
    unsigned int triangle_count() const
    {
        return m_triangles;
    }
    bool verify_readback(ID3D11Device* device, ID3D11DeviceContext* context);
    static bool verify_paths();
    ID3D11ShaderResourceView* motion_depth() const { return m_motion.srv.Get(); }
    const VillageSimulation& simulation() const { return m_simulation; }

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
        XMMATRIX world, previous_world;
        vector<Vertex> vertices;
        ComPtr<ID3D11Buffer> buffer;
    };
    struct Constants
    {
        XMMATRIX world, current_vp, previous_world, previous_vp;
        XMFLOAT4 parameters; // weight, reproject, reject, reset
        XMFLOAT4 eye;
        XMFLOAT4 display;    // diagnostic, input width, input height, motion saturation range
        XMFLOAT4 jitter;     // previous-current UV sample offset, include in diagnostic, reserved
    };
    bool load_mesh(ID3D11Device *device, const filesystem::path &path, Mesh &mesh);
    bool load_texture(ID3D11Device *device, const filesystem::path &path, ComPtr<ID3D11ShaderResourceView> &srv);
    bool target(ID3D11Device *device, Target &result, int width, int height, DXGI_FORMAT format);
    void update_residents(ID3D11DeviceContext *context, float delta);
    void draw_scene(ID3D11DeviceContext *context, bool reference);
    void post_process(ID3D11DeviceContext *context, Target &output, int mode,
                      ID3D11ShaderResourceView* color = nullptr);
    vector<XMFLOAT4> read_pixels(ID3D11Device* device, ID3D11DeviceContext* context, const Target& source) const;
    bool m_ready{}, m_reset{true}, m_comparison_ready{};
    string m_error;
    float m_time{}, m_camera_time{};
    int m_resolution{-1}, m_camera{-1}, m_history_index{};
    int m_comparison_resolution{-1};
    unsigned int m_triangles{}, m_frame{};
    array<Mesh, 13> m_meshes;
    vector<Object> m_objects;
    vector<Resident> m_residents;
    array<ComPtr<ID3D11ShaderResourceView>, 4> m_textures;
    Target m_color, m_motion, m_reference, m_current, m_diagnostic, m_temporal;
    Target m_unjittered_input, m_unjittered_output;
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
    XMFLOAT3 m_eye{}, m_previous_eye{};
    XMFLOAT2 m_jitter_uv{};
    VillageSimulation m_simulation;
};
} // namespace Village
