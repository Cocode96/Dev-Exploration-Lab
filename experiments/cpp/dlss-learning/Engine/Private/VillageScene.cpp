#include "VillageScene.h"
#include "Renderer.h"
#include <d3dcompiler.h>
#include <wincodec.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <stdexcept>

namespace Engine
{
namespace
{
void require(HRESULT result)
{
    if (FAILED(result))
        throw runtime_error("DX11/asset resource creation failed: " + to_string(result));
}
} // namespace

bool VillageScene::load_mesh(ID3D11Device *device, const filesystem::path &path, Mesh &mesh)
{
    ifstream input(path, ios::binary);
    uint32_t magic{};
    input.read(reinterpret_cast<char *>(&magic), 4);
    input.read(reinterpret_cast<char *>(&mesh.count), 4);
    input.read(reinterpret_cast<char *>(&mesh.frames), 4);
    input.read(reinterpret_cast<char *>(&mesh.duration), 4);
    if (!input || magic != 0x314d5644 || !mesh.count || mesh.count > 1000000 || !mesh.frames || mesh.frames > 1000)
        return false;
    mesh.samples.resize(size_t(mesh.count) * mesh.frames);
    input.read(reinterpret_cast<char *>(mesh.samples.data()), mesh.samples.size() * sizeof(Sample));
    if (!input || input.peek() != EOF)
        return false;
    vector<Vertex> vertices(mesh.count);
    for (uint32_t i = 0; i < mesh.count; ++i)
    {
        const auto &sample = mesh.samples[i];
        vertices[i] = {sample.position, sample.position, sample.normal, sample.uv};
    }
    D3D11_BUFFER_DESC desc{};
    desc.ByteWidth = mesh.count * sizeof(Vertex);
    desc.Usage = D3D11_USAGE_IMMUTABLE;
    desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA data{vertices.data(), 0, 0};
    require(device->CreateBuffer(&desc, &data, &mesh.buffer));
    return true;
}

bool VillageScene::load_texture(ID3D11Device *device, const filesystem::path &path,
                                ComPtr<ID3D11ShaderResourceView> &srv)
{
    // WIC is initialized for this operation only; the application's COM policy stays unchanged.
    const HRESULT initialized = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    bool ok = false;
    {
        ComPtr<IWICImagingFactory> factory;
        ComPtr<IWICBitmapDecoder> decoder;
        ComPtr<IWICBitmapFrameDecode> frame;
        ComPtr<IWICFormatConverter> converter;
        if (SUCCEEDED(
                CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))) &&
            SUCCEEDED(factory->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ,
                                                         WICDecodeMetadataCacheOnLoad, &decoder)) &&
            SUCCEEDED(decoder->GetFrame(0, &frame)) && SUCCEEDED(factory->CreateFormatConverter(&converter)) &&
            SUCCEEDED(converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr,
                                            0, WICBitmapPaletteTypeCustom)))
        {
            UINT width{}, height{};
            converter->GetSize(&width, &height);
            if (width && height && width <= 4096 && height <= 4096)
            {
                vector<uint8_t> pixels(size_t(width) * height * 4);
                if (SUCCEEDED(
                        converter->CopyPixels(nullptr, width * 4, static_cast<UINT>(pixels.size()), pixels.data())))
                {
                    D3D11_TEXTURE2D_DESC desc{};
                    desc.Width = width;
                    desc.Height = height;
                    desc.MipLevels = 1;
                    desc.ArraySize = 1;
                    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
                    desc.SampleDesc.Count = 1;
                    desc.Usage = D3D11_USAGE_IMMUTABLE;
                    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
                    D3D11_SUBRESOURCE_DATA data{pixels.data(), width * 4, 0};
                    ComPtr<ID3D11Texture2D> texture;
                    ok = SUCCEEDED(device->CreateTexture2D(&desc, &data, &texture)) &&
                         SUCCEEDED(device->CreateShaderResourceView(texture.Get(), nullptr, &srv));
                }
            }
        }
    }
    if (SUCCEEDED(initialized))
        CoUninitialize();
    return ok;
}

bool VillageScene::target(ID3D11Device *device, Target &result, int width, int height, DXGI_FORMAT format)
{
    result = {};
    D3D11_TEXTURE2D_DESC desc{};
    desc.Width = width;
    desc.Height = height;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = format;
    desc.SampleDesc.Count = 1;
    desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    require(device->CreateTexture2D(&desc, nullptr, &result.texture));
    require(device->CreateRenderTargetView(result.texture.Get(), nullptr, &result.rtv));
    require(device->CreateShaderResourceView(result.texture.Get(), nullptr, &result.srv));
    return true;
}

XMFLOAT3 VillageScene::waypoint(int node)
{
    const float x[]{-24, -4, 4, 24}, z[]{-27, -9, 9, 27};
    return {x[node % 4], 0, z[node / 4]};
}

XMFLOAT3 VillageScene::path_point(int mode, float time)
{
    // Closed Catmull-Rom tracks. Fixed control points make each teaching shot reproducible.
    static const XMFLOAT3 paths[3][8] = {
        {{0, 26, -43},
         {28, 23, -36},
         {43, 21, 0},
         {28, 24, 36},
         {0, 28, 43},
         {-28, 23, 36},
         {-43, 21, 0},
         {-28, 24, -36}},
        {{0, 3, -30}, {0, 3, -12}, {0, 3, 12}, {0, 3, 30}, {4, 4, 30}, {4, 4, 12}, {4, 4, -12}, {4, 4, -30}},
        {{-28, 3, -9}, {-18, 3, -9}, {-5, 3, -9}, {18, 4, -9}, {28, 4, 9}, {5, 3, 9}, {-18, 3, 9}, {-28, 3, 9}}};
    float segment = fmod(max(time, 0.0f) * .12f, 8.0f);
    int i = static_cast<int>(segment);
    float t = segment - i;
    auto value =
        XMVectorCatmullRom(XMLoadFloat3(&paths[mode % 3][(i + 7) % 8]), XMLoadFloat3(&paths[mode % 3][i]),
                           XMLoadFloat3(&paths[mode % 3][(i + 1) % 8]), XMLoadFloat3(&paths[mode % 3][(i + 2) % 8]), t);
    XMFLOAT3 result;
    XMStoreFloat3(&result, value);
    return result;
}

bool VillageScene::initialize(Renderer &renderer, const filesystem::path &directory)
{
    try
    {
        auto *device = renderer.device();
        const auto assets = directory / "Assets" / "Village";
        const char *names[]{"building-type-a",
                            "building-type-c",
                            "building-type-f",
                            "building-type-i",
                            "tree-large",
                            "tree-small",
                            "fence",
                            "planter",
                            "idle",
                            "run"};
        for (int i = 0; i < 10; ++i)
            if (!load_mesh(device, assets / (string(names[i]) + ".mesh"), m_meshes[i]))
                throw runtime_error(string("Missing/invalid village mesh: ") + names[i]);
        vector<Vertex> ground;
        for (auto p : {XMFLOAT3{-70, -.05f, -70}, XMFLOAT3{-70, -.05f, 70}, XMFLOAT3{70, -.05f, 70},
                       XMFLOAT3{-70, -.05f, -70}, XMFLOAT3{70, -.05f, 70}, XMFLOAT3{70, -.05f, -70}})
            ground.push_back({p, p, {0, 1, 0}, {0, 0}});
        D3D11_BUFFER_DESC gd{};
        gd.ByteWidth = static_cast<UINT>(ground.size() * sizeof(Vertex));
        gd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        gd.Usage = D3D11_USAGE_IMMUTABLE;
        D3D11_SUBRESOURCE_DATA gi{ground.data(), 0, 0};
        require(device->CreateBuffer(&gd, &gi, &m_meshes[10].buffer));
        m_meshes[10].count = 6;
        m_objects.push_back({10, XMMatrixIdentity()});
        // A continuous low-poly mountain ring encloses the village outside every camera track.
        vector<Vertex> mountains;
        const int segments = 64;
        const float radii[]{52, 62, 78, 96, 114};
        auto mountain_point = [&](int ring, int segment) {
            const float angle = XM_2PI * (segment % segments) / segments;
            const float ridge = .5f + .26f * sin(angle * 7 + .4f) + .16f * cos(angle * 11);
            const float heights[]{-.05f, 4 + ridge * 3, 10 + ridge * 17, 6 + ridge * 5, -.05f};
            const float radius = radii[ring] + (ring == 0 ? 0 : 2.5f * sin(angle * 5));
            return XMFLOAT3{cos(angle) * radius, heights[ring], sin(angle) * radius};
        };
        auto mountain_triangle = [&](XMFLOAT3 a, XMFLOAT3 b, XMFLOAT3 c) {
            auto normal = XMVector3Normalize(XMVector3Cross(XMLoadFloat3(&b) - XMLoadFloat3(&a),
                                                           XMLoadFloat3(&c) - XMLoadFloat3(&a)));
            if (XMVectorGetY(normal) < 0) normal = -normal;
            XMFLOAT3 face_normal;
            XMStoreFloat3(&face_normal, normal);
            for (auto point : {a, b, c}) mountains.push_back({point, point, face_normal, {-2, 0}});
        };
        for (int ring = 0; ring < 4; ++ring)
            for (int segment = 0; segment < segments; ++segment)
            {
                const auto a = mountain_point(ring, segment), b = mountain_point(ring, segment + 1);
                const auto c = mountain_point(ring + 1, segment), d = mountain_point(ring + 1, segment + 1);
                mountain_triangle(a, b, c);
                mountain_triangle(b, d, c);
            }
        gd.ByteWidth = static_cast<UINT>(mountains.size() * sizeof(Vertex));
        gi.pSysMem = mountains.data();
        require(device->CreateBuffer(&gd, &gi, &m_meshes[11].buffer));
        m_meshes[11].count = static_cast<uint32_t>(mountains.size());
        m_objects.push_back({11, XMMatrixIdentity()});
        const char *textures[]{"colormap.png", "skaterMaleA.png", "skaterFemaleA.png", "criminalMaleA.png"};
        for (int i = 0; i < 4; ++i)
            if (!load_texture(device, assets / textures[i], m_textures[i]))
                throw runtime_error(string("Missing texture: ") + textures[i]);
        auto compile = [&](const char *entry, const char *profile) {
            ComPtr<ID3DBlob> blob, errors;
            auto hr = D3DCompileFromFile((directory / "Village.hlsl").c_str(), nullptr, nullptr, entry, profile,
                                         D3DCOMPILE_ENABLE_STRICTNESS, 0, &blob, &errors);
            if (FAILED(hr))
                throw runtime_error(errors ? string(static_cast<const char *>(errors->GetBufferPointer()))
                                           : "Village shader missing");
            return blob;
        };
        auto vs = compile("VSMain", "vs_5_0"), ps = compile("PSMain", "ps_5_0"),
             full = compile("FullscreenVS", "vs_5_0"), post = compile("PostPS", "ps_5_0");
        require(device->CreateVertexShader(vs->GetBufferPointer(), vs->GetBufferSize(), nullptr, &m_vs));
        require(device->CreatePixelShader(ps->GetBufferPointer(), ps->GetBufferSize(), nullptr, &m_ps));
        require(device->CreateVertexShader(full->GetBufferPointer(), full->GetBufferSize(), nullptr, &m_fullscreen_vs));
        require(device->CreatePixelShader(post->GetBufferPointer(), post->GetBufferSize(), nullptr, &m_post_ps));
        D3D11_INPUT_ELEMENT_DESC layout[]{
            {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"POSITION", 1, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0},
            {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 36, D3D11_INPUT_PER_VERTEX_DATA, 0}};
        require(device->CreateInputLayout(layout, 4, vs->GetBufferPointer(), vs->GetBufferSize(), &m_layout));
        D3D11_BUFFER_DESC constants{};
        constants.ByteWidth = sizeof(Constants);
        constants.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        require(device->CreateBuffer(&constants, nullptr, &m_constants));
        D3D11_RASTERIZER_DESC raster{};
        raster.FillMode = D3D11_FILL_SOLID;
        raster.CullMode = D3D11_CULL_NONE;
        raster.DepthClipEnable = TRUE;
        require(device->CreateRasterizerState(&raster, &m_raster));
        D3D11_DEPTH_STENCIL_DESC depth{};
        depth.DepthEnable = TRUE;
        depth.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
        depth.DepthFunc = D3D11_COMPARISON_LESS;
        require(device->CreateDepthStencilState(&depth, &m_depth_state));
        D3D11_SAMPLER_DESC sampler{};
        sampler.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        sampler.AddressU = sampler.AddressV = sampler.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        sampler.MaxLOD = D3D11_FLOAT32_MAX;
        require(device->CreateSamplerState(&sampler, &m_sampler));
        for (auto *image : {&m_reference, &m_current, &m_diagnostic, &m_temporal, &m_history[0], &m_history[1]})
            target(device, *image, 640, 360, DXGI_FORMAT_R32G32B32A32_FLOAT);
        D3D11_TEXTURE2D_DESC dd{};
        dd.Width = 640;
        dd.Height = 360;
        dd.MipLevels = 1;
        dd.ArraySize = 1;
        dd.Format = DXGI_FORMAT_D32_FLOAT;
        dd.SampleDesc.Count = 1;
        dd.BindFlags = D3D11_BIND_DEPTH_STENCIL;
        ComPtr<ID3D11Texture2D> depth_texture;
        require(device->CreateTexture2D(&dd, nullptr, &depth_texture));
        require(device->CreateDepthStencilView(depth_texture.Get(), nullptr, &m_reference_depth));
        for (int z = -1; z <= 1; ++z)
            for (int side : {-1, 1})
                for (int row = 0; row < 2; ++row)
                {
                    const float x = side * (11.5f + row * 7.0f);
                    const int model = (z + 1 + row) % 4;
                    m_objects.push_back(
                        {model, XMMatrixScaling(5, 5, 5) * XMMatrixRotationY(side > 0 ? -XM_PIDIV2 : XM_PIDIV2) *
                                    XMMatrixTranslation(x, 0, z * 18.0f)});
                    m_objects.push_back(
                        {4 + (row % 2), XMMatrixScaling(7, 7, 7) * XMMatrixTranslation(x, 0, z * 18.0f + 5.5f)});
                    for (int fence = 0; fence < 3; ++fence)
                        m_objects.push_back({6, XMMatrixScaling(4, 4, 4) *
                                                    XMMatrixTranslation(x - 2 + fence * 2, 0, z * 18.0f - 5.5f)});
                }
        // Use a scaled planter base as central street furniture.
        for (int z : {-18, 0, 18})
            m_objects.push_back({7, XMMatrixScaling(4, 4, 4) * XMMatrixTranslation(0, 0, float(z))});
        for (int i = 0; i < 16; ++i)
        {
            Resident r;
            r.node = i;
            r.destination = i;
            r.skin = 1 + i % 3;
            r.random = 0x9e3779b9u * (i + 1);
            r.wait = .2f * i;
            r.phase = .13f * i;
            r.position = waypoint(i);
            r.world = r.previous_world =
                XMMatrixScaling(.48f, .48f, .48f) * XMMatrixTranslation(r.position.x, 0, r.position.z);
            r.vertices.resize(m_meshes[8].count);
            for (uint32_t j = 0; j < m_meshes[8].count; ++j)
            {
                auto &s = m_meshes[8].samples[j];
                r.vertices[j] = {s.position, s.position, s.normal, s.uv};
            }
            D3D11_BUFFER_DESC bd{};
            bd.ByteWidth = static_cast<UINT>(r.vertices.size() * sizeof(Vertex));
            bd.Usage = D3D11_USAGE_DYNAMIC;
            bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
            bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
            D3D11_SUBRESOURCE_DATA initial{r.vertices.data(), 0, 0};
            require(device->CreateBuffer(&bd, &initial, &r.buffer));
            m_residents.push_back(move(r));
        }
        for (auto &o : m_objects)
            m_triangles += m_meshes[o.mesh].count / 3;
        m_triangles += 16 * m_meshes[8].count / 3;
        m_data.current_vp = m_data.previous_vp = XMMatrixIdentity();
        m_ready = true;
    }
    catch (const exception &error)
    {
        m_error = error.what();
        return false;
    }
    return true;
}

void VillageScene::update_residents(ID3D11DeviceContext *context, float delta)
{
    for (auto &r : m_residents)
    {
        r.previous_world = r.world;
        bool walking = r.node != r.destination;
        if (delta > 0)
        {
            if (!walking)
            {
                r.wait -= delta;
                if (r.wait <= 0)
                {
                    vector<int> neighbors;
                    int x = r.node % 4, z = r.node / 4;
                    if (x > 0)
                        neighbors.push_back(r.node - 1);
                    if (x < 3)
                        neighbors.push_back(r.node + 1);
                    if (z > 0 && (x == 0 || x == 1 || x == 2 || x == 3))
                        neighbors.push_back(r.node - 4);
                    if (z < 3)
                        neighbors.push_back(r.node + 4);
                    if (neighbors.size() > 1)
                        erase(neighbors, r.previous_node);
                    r.random ^= r.random << 13;
                    r.random ^= r.random >> 17;
                    r.random ^= r.random << 5;
                    r.destination = neighbors[r.random % neighbors.size()];
                }
            }
            else
            {
                const auto end = waypoint(r.destination);
                float dx = end.x - r.position.x, dz = end.z - r.position.z;
                float length = sqrt(dx * dx + dz * dz), step = (2.0f + .15f * r.skin) * delta;
                if (length <= step)
                {
                    r.position = end;
                    r.previous_node = r.node;
                    r.node = r.destination;
                    r.wait = .7f + (r.random % 24) * .1f;
                }
                else
                {
                    r.position.x += dx / length * step;
                    r.position.z += dz / length * step;
                    r.angle = atan2(dx, dz);
                }
            }
            r.phase += delta;
            r.blend = clamp(r.blend + (walking ? 1 : -1) * delta * 5, 0.0f, 1.0f);
        }
        r.world = XMMatrixScaling(.48f, .48f, .48f) * XMMatrixRotationY(r.angle) *
                  XMMatrixTranslation(r.position.x, 0, r.position.z);
        auto sample = [&](const Mesh &mesh, uint32_t vertex, bool normal) {
            float t = fmod(r.phase, mesh.duration) / mesh.duration * mesh.frames;
            uint32_t a = static_cast<uint32_t>(t), b = (a + 1) % mesh.frames;
            const auto &s = mesh.samples[size_t(a) * mesh.count + vertex];
            const auto &e = mesh.samples[size_t(b) * mesh.count + vertex];
            return XMVectorLerp(XMLoadFloat3(normal ? &s.normal : &s.position),
                                XMLoadFloat3(normal ? &e.normal : &e.position), t - a);
        };
        for (uint32_t j = 0; j < m_meshes[8].count; ++j)
        {
            auto &vertex = r.vertices[j];
            vertex.previous = vertex.position;
            XMStoreFloat3(&vertex.position,
                          XMVectorLerp(sample(m_meshes[8], j, false), sample(m_meshes[9], j, false), r.blend));
            XMStoreFloat3(&vertex.normal, XMVector3Normalize(XMVectorLerp(sample(m_meshes[8], j, true),
                                                                          sample(m_meshes[9], j, true), r.blend)));
        }
        D3D11_MAPPED_SUBRESOURCE mapped{};
        require(context->Map(r.buffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped));
        memcpy(mapped.pData, r.vertices.data(), r.vertices.size() * sizeof(Vertex));
        context->Unmap(r.buffer.Get(), 0);
    }
}

void VillageScene::draw_scene(ID3D11DeviceContext *context, bool reference)
{
    auto saved = m_data.current_vp;
    if (reference)
        m_data.current_vp = m_reference_vp;
    context->IASetInputLayout(m_layout.Get());
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    context->VSSetShader(m_vs.Get(), nullptr, 0);
    context->PSSetShader(m_ps.Get(), nullptr, 0);
    context->RSSetState(m_raster.Get());
    context->OMSetDepthStencilState(m_depth_state.Get(), 0);
    context->OMSetBlendState(nullptr, nullptr, 0xffffffff);
    auto *constants = m_constants.Get();
    context->VSSetConstantBuffers(0, 1, &constants);
    context->PSSetConstantBuffers(0, 1, &constants);
    auto *sampler = m_sampler.Get();
    context->PSSetSamplers(0, 1, &sampler);
    const UINT stride = sizeof(Vertex), offset = 0;
    auto draw = [&](ID3D11Buffer *buffer, UINT count, int texture) {
        context->UpdateSubresource(m_constants.Get(), 0, nullptr, &m_data, 0, 0);
        auto *srv = m_textures[texture].Get();
        context->PSSetShaderResources(0, 1, &srv);
        context->IASetVertexBuffers(0, 1, &buffer, &stride, &offset);
        context->Draw(count, 0);
    };
    for (auto &object : m_objects)
    {
        m_data.world = m_data.previous_world = object.world;
        auto &mesh = m_meshes[object.mesh];
        draw(mesh.buffer.Get(), mesh.count, 0);
    }
    for (auto &r : m_residents)
    {
        m_data.world = r.world;
        m_data.previous_world = r.previous_world;
        draw(r.buffer.Get(), static_cast<UINT>(r.vertices.size()), r.skin);
    }
    m_data.current_vp = saved;
}

void VillageScene::post_process(ID3D11DeviceContext *context, Target &output, int mode)
{
    ID3D11ShaderResourceView *empty[3]{};
    context->PSSetShaderResources(0, 3, empty);
    auto *rtv = output.rtv.Get();
    context->OMSetRenderTargets(1, &rtv, nullptr);
    D3D11_VIEWPORT viewport{0, 0, 640, 360, 0, 1};
    context->RSSetViewports(1, &viewport);
    context->OMSetDepthStencilState(nullptr, 0);
    context->IASetInputLayout(nullptr);
    context->VSSetShader(m_fullscreen_vs.Get(), nullptr, 0);
    context->PSSetShader(m_post_ps.Get(), nullptr, 0);
    m_data.display.x = float(mode);
    context->UpdateSubresource(m_constants.Get(), 0, nullptr, &m_data, 0, 0);
    ID3D11ShaderResourceView *sources[]{m_color.srv.Get(), m_motion.srv.Get(),
                                        m_history[1 - m_history_index].srv.Get()};
    context->PSSetShaderResources(0, 3, sources);
    context->Draw(3, 0);
    context->PSSetShaderResources(0, 3, empty);
    context->OMSetRenderTargets(0, nullptr, nullptr);
}

bool VillageScene::render(Renderer &renderer, const Settings &settings, float delta)
{
    if (!m_ready)
        return false;
    try
    {
        auto *device = renderer.device();
        auto *context = renderer.device_context();
        ID3D11ShaderResourceView *empty[3]{};
        context->PSSetShaderResources(0, 3, empty);
        int width = 160 << clamp(settings.resolution, 0, 2), height = width * 9 / 16;
        if (m_resolution != settings.resolution)
        {
            m_resolution = settings.resolution;
            target(device, m_color, width, height, DXGI_FORMAT_R8G8B8A8_UNORM);
            target(device, m_motion, width, height, DXGI_FORMAT_R32G32B32A32_FLOAT);
            m_depth.Reset();
            D3D11_TEXTURE2D_DESC dd{};
            dd.Width = width;
            dd.Height = height;
            dd.MipLevels = 1;
            dd.ArraySize = 1;
            dd.Format = DXGI_FORMAT_D32_FLOAT;
            dd.SampleDesc.Count = 1;
            dd.BindFlags = D3D11_BIND_DEPTH_STENCIL;
            ComPtr<ID3D11Texture2D> depth;
            require(device->CreateTexture2D(&dd, nullptr, &depth));
            require(device->CreateDepthStencilView(depth.Get(), nullptr, &m_depth));
            m_reset = true;
        }
        if (m_camera != settings.camera)
        {
            m_camera = settings.camera;
            m_camera_time = 0;
            m_reset = true;
        }
        float dt = settings.paused ? 0 : clamp(delta, 0.0f, .05f) * settings.speed;
        m_time += dt;
        if (!settings.camera_paused)
            m_camera_time += dt;
        update_residents(context, settings.residents_paused ? 0 : dt);
        auto eye = path_point(settings.camera, m_camera_time);
        XMFLOAT3 look{};
        if (settings.camera == 0)
            look = {0, 5, 0};
        else if (settings.camera == 1)
        {
            look = path_point(settings.camera, m_camera_time + 3);
            look.y = 1.6f;
        }
        else
            look = {0, 1.3f, 0};
        auto view_matrix = XMMatrixLookAtLH(XMLoadFloat3(&eye), XMLoadFloat3(&look), XMVectorSet(0, 1, 0, 0));
        auto projection = XMMatrixPerspectiveFovLH(XM_PIDIV4, 16.0f / 9, .1f, 150);
        m_reference_vp = view_matrix * projection;
        m_data.previous_vp = m_data.current_vp;
        if (settings.jitter)
        {
            // Alternating input-pixel sample locations, compensated by motion reprojection.
            XMFLOAT4X4 p;
            XMStoreFloat4x4(&p, projection);
            float sign = m_frame % 2 ? 1.0f : -1.0f;
            p._31 += sign * .5f / width;
            p._32 -= sign * .5f / height;
            projection = XMLoadFloat4x4(&p);
        }
        m_data.current_vp = view_matrix * projection;
        if (m_reset)
        {
            m_data.previous_vp = m_data.current_vp;
            const float clear[4]{};
            for (auto &image : m_history)
                context->ClearRenderTargetView(image.rtv.Get(), clear);
        }
        m_data.parameters = {settings.history_weight, settings.reproject ? 1.0f : 0, settings.reject_depth ? 1.0f : 0,
                             m_reset ? 1.0f : 0};
        m_data.display = {0, float(width), float(height), 0};
        const float sky[]{.55f, .71f, .8f, 1}, clear[]{0, 0, 0, 0};
        context->ClearRenderTargetView(m_reference.rtv.Get(), sky);
        context->ClearDepthStencilView(m_reference_depth.Get(), D3D11_CLEAR_DEPTH, 1, 0);
        auto *reference = m_reference.rtv.Get();
        context->OMSetRenderTargets(1, &reference, m_reference_depth.Get());
        D3D11_VIEWPORT vp{0, 0, 640, 360, 0, 1};
        context->RSSetViewports(1, &vp);
        draw_scene(context, true);
        context->ClearRenderTargetView(m_color.rtv.Get(), sky);
        context->ClearRenderTargetView(m_motion.rtv.Get(), clear);
        context->ClearDepthStencilView(m_depth.Get(), D3D11_CLEAR_DEPTH, 1, 0);
        ID3D11RenderTargetView *targets[]{m_color.rtv.Get(), m_motion.rtv.Get()};
        context->OMSetRenderTargets(2, targets, m_depth.Get());
        vp.Width = float(width);
        vp.Height = float(height);
        context->RSSetViewports(1, &vp);
        draw_scene(context, false);
        context->OMSetRenderTargets(0, nullptr, nullptr);
        post_process(context, m_current, 4);
        post_process(context, m_diagnostic, settings.diagnostic ? settings.diagnostic : 4);
        post_process(context, m_history[m_history_index], 0);
        m_history_index = 1 - m_history_index;
        post_process(context, m_temporal, 5);
        m_reset = false;
        if (dt > 0)
            ++m_frame;
    }
    catch (const exception &error)
    {
        m_error = error.what();
        return false;
    }
    return true;
}

ID3D11ShaderResourceView *VillageScene::view(int index) const
{
    if (index == 0)
        return m_reference.srv.Get();
    if (index == 1)
        return m_current.srv.Get();
    if (index == 2)
        return m_temporal.srv.Get();
    return m_diagnostic.srv.Get();
}

bool VillageScene::verify_readback(Renderer &renderer)
{
    auto *context = renderer.device_context();
    D3D11_TEXTURE2D_DESC desc{};
    m_motion.texture->GetDesc(&desc);
    desc.Usage = D3D11_USAGE_STAGING;
    desc.BindFlags = 0;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ComPtr<ID3D11Texture2D> staging;
    if (FAILED(renderer.device()->CreateTexture2D(&desc, nullptr, &staging)))
        return false;
    context->CopyResource(staging.Get(), m_motion.texture.Get());
    D3D11_MAPPED_SUBRESOURCE data{};
    if (FAILED(context->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &data)))
        return false;
    int surface = 0, moving = 0;
    bool finite = true;
    for (UINT y = 0; y < desc.Height; ++y)
    {
        auto *row = reinterpret_cast<const XMFLOAT4 *>(static_cast<const uint8_t *>(data.pData) + y * data.RowPitch);
        for (UINT x = 0; x < desc.Width; ++x)
        {
            auto p = row[x];
            finite &= isfinite(p.x) && isfinite(p.y) && isfinite(p.z) && isfinite(p.w);
            if (p.w > 0)
            {
                ++surface;
                if (abs(p.x) + abs(p.y) > .00001f)
                    ++moving;
            }
        }
    }
    context->Unmap(staging.Get(), 0);
    if (!finite || surface <= 100 || moving <= 10)
        return false;
    Settings freeze;
    freeze.paused = true;
    freeze.jitter = false;
    freeze.camera = m_camera;
    freeze.resolution = m_resolution;
    if (!render(renderer, freeze, 0) || !render(renderer, freeze, 0))
        return false;
    context->CopyResource(staging.Get(), m_motion.texture.Get());
    if (FAILED(context->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &data)))
        return false;
    bool still = true;
    for (UINT y = 0; y < desc.Height; ++y)
    {
        auto *row = reinterpret_cast<const XMFLOAT4 *>(static_cast<const uint8_t *>(data.pData) + y * data.RowPitch);
        for (UINT x = 0; x < desc.Width; ++x)
            if (row[x].w > 0 && abs(row[x].x) + abs(row[x].y) > .00001f)
                still = false;
    }
    context->Unmap(staging.Get(), 0);
    return still;
}

bool VillageScene::verify_paths()
{
    for (int mode = 0; mode < 3; ++mode)
    {
        auto first = path_point(mode, 0), last = path_point(mode, 8 / .12f);
        if (abs(first.x - last.x) + abs(first.z - last.z) > .001f)
            return false;
        for (int i = 0; i < 1000; ++i)
        {
            auto p = path_point(mode, i * .1f);
            if (!isfinite(p.x) || !isfinite(p.z) || p.y < 1.0f)
                return false;
        }
    }
    return true;
}
} // namespace Engine
