#include "VillageScene.h"
#include <d3dcompiler.h>
#include <wincodec.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <stdexcept>

namespace Village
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

bool VillageScene::initialize(ID3D11Device* device, const filesystem::path &directory)
{
    try
    {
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
        vector<Vertex> sky_vertices;
        auto sky_point = [](int latitude, int longitude) {
            float phi = XM_PI * latitude / 24, theta = XM_2PI * longitude / 48;
            return XMFLOAT3{500 * sin(phi) * cos(theta), 500 * cos(phi), 500 * sin(phi) * sin(theta)};
        };
        for (int y=0;y<24;++y)
            for (int x=0;x<48;++x)
                for (auto p : {sky_point(y,x), sky_point(y+1,x), sky_point(y+1,x+1),
                               sky_point(y,x), sky_point(y+1,x+1), sky_point(y,x+1)})
                    sky_vertices.push_back({p,p,{0,1,0},{-4,0}});
        gd.ByteWidth = static_cast<UINT>(sky_vertices.size()*sizeof(Vertex));
        gi.pSysMem = sky_vertices.data();
        require(device->CreateBuffer(&gd,&gi,&m_meshes[12].buffer));
        m_meshes[12].count = static_cast<uint32_t>(sky_vertices.size());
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
            const auto& actor = m_simulation.actors()[i];
            // Baked Kenney characters face local -Z, while route headings use +Z.
            r.world = r.previous_world = XMMatrixScaling(.48f,.48f,.48f) *
                XMMatrixRotationY(actor.heading + XM_PI) * XMMatrixTranslation(actor.position.x,0,actor.position.z);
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
    m_simulation.update(delta);
    for (size_t i=0;i<m_residents.size();++i)
    {
        auto& r=m_residents[i];
        const auto& actor=m_simulation.actors()[i];
        r.previous_world=r.world;
        r.world=XMMatrixScaling(.48f,.48f,.48f)*XMMatrixRotationY(actor.heading+XM_PI)*
            XMMatrixTranslation(actor.position.x,0,actor.position.z);
        auto sample = [&](const Mesh &mesh, uint32_t vertex, bool normal) {
            float t = fmod(actor.phase, mesh.duration) / mesh.duration * mesh.frames;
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
                          XMVectorLerp(sample(m_meshes[8], j, false), sample(m_meshes[9], j, false), actor.blend));
            XMStoreFloat3(&vertex.normal, XMVector3Normalize(XMVectorLerp(sample(m_meshes[8], j, true),
                                                                          sample(m_meshes[9], j, true), actor.blend)));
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
    m_data.world = XMMatrixTranslation(m_eye.x,m_eye.y,m_eye.z);
    m_data.previous_world = XMMatrixTranslation(m_previous_eye.x,m_previous_eye.y,m_previous_eye.z);
    draw(m_meshes[12].buffer.Get(),m_meshes[12].count,0);
    for (auto &object : m_objects)
    {
        m_data.world = m_data.previous_world = object.world;
        auto &mesh = m_meshes[object.mesh];
        draw(mesh.buffer.Get(), mesh.count, 0);
    }
    for (size_t i=0;i<m_residents.size();++i)
    {
        auto& r=m_residents[i];
        m_data.world = r.world;
        m_data.previous_world = r.previous_world;
        draw(r.buffer.Get(), static_cast<UINT>(r.vertices.size()), m_simulation.actors()[i].skin);
    }
    m_data.current_vp = saved;
}

void VillageScene::post_process(ID3D11DeviceContext *context, Target &output, int mode,
                                ID3D11ShaderResourceView* color)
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
    ID3D11ShaderResourceView *sources[]{color ? color : m_color.srv.Get(), m_motion.srv.Get(),
                                        m_history[1 - m_history_index].srv.Get()};
    context->PSSetShaderResources(0, 3, sources);
    context->Draw(3, 0);
    context->PSSetShaderResources(0, 3, empty);
    context->OMSetRenderTargets(0, nullptr, nullptr);
}

bool VillageScene::render(ID3D11Device* device, ID3D11DeviceContext* context, const Settings &settings, float delta)
{
    if (!m_ready)
        return false;
    m_comparison_ready = false;
    try
    {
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
        const auto camera = VillageSimulation::camera(settings.camera, m_camera_time);
        m_previous_eye = m_eye;
        m_eye = camera.eye;
        if (m_reset) m_previous_eye = m_eye;
        m_data.eye = {m_eye.x,m_eye.y,m_eye.z,1};
        auto view_matrix = XMMatrixLookAtLH(XMLoadFloat3(&camera.eye),XMLoadFloat3(&camera.target),XMVectorSet(0,1,0,0));
        auto projection = XMMatrixPerspectiveFovLH(XM_PIDIV4, 16.0f / 9, .1f, 1200);
        m_reference_vp = view_matrix * projection;
        m_data.previous_vp = m_data.current_vp;
        auto previous_jitter = m_jitter_uv;
        m_jitter_uv = {};
        if (settings.jitter)
        {
            // Alternating input-pixel sample locations, compensated by motion reprojection.
            XMFLOAT4X4 p;
            XMStoreFloat4x4(&p, projection);
            float sign = m_frame % 2 ? 1.0f : -1.0f;
            p._31 += sign * .5f / width;
            p._32 -= sign * .5f / height;
            m_jitter_uv = {sign * .25f / width, sign * .25f / height};
            projection = XMLoadFloat4x4(&p);
        }
        m_data.current_vp = view_matrix * projection;
        if (m_reset)
        {
            m_data.previous_vp = m_data.current_vp;
            previous_jitter = m_jitter_uv;
            const float clear[4]{};
            for (auto &image : m_history)
                context->ClearRenderTargetView(image.rtv.Get(), clear);
        }
        m_data.parameters = {settings.history_weight, settings.reproject ? 1.0f : 0, settings.reject_depth ? 1.0f : 0,
                             m_reset ? 1.0f : 0};
        m_data.display = {0, float(width), float(height), max(.05f,settings.motion_range)};
        m_data.jitter = {previous_jitter.x - m_jitter_uv.x, previous_jitter.y - m_jitter_uv.y,
                        settings.motion_include_jitter ? 1.0f : 0, 0};
        const float sky[]{.55f, .71f, .8f, 1}, clear[]{0, 0, 0, 0};
        context->ClearRenderTargetView(m_reference.rtv.Get(), sky);
        context->ClearDepthStencilView(m_reference_depth.Get(), D3D11_CLEAR_DEPTH, 1, 0);
        auto *reference = m_reference.rtv.Get();
        context->OMSetRenderTargets(1, &reference, m_reference_depth.Get());
        D3D11_VIEWPORT vp{0, 0, 640, 360, 0, 1};
        context->RSSetViewports(1, &vp);
        draw_scene(context, true);
        if (settings.jitter_comparison)
        {
            if (m_comparison_resolution != settings.resolution)
            {
                target(device, m_unjittered_input, width, height, DXGI_FORMAT_R8G8B8A8_UNORM);
                target(device, m_unjittered_output, 640, 360, DXGI_FORMAT_R32G32B32A32_FLOAT);
                m_comparison_resolution = settings.resolution;
            }
            context->ClearRenderTargetView(m_unjittered_input.rtv.Get(), sky);
            context->ClearDepthStencilView(m_depth.Get(), D3D11_CLEAR_DEPTH, 1, 0);
            auto* unjittered = m_unjittered_input.rtv.Get();
            context->OMSetRenderTargets(1, &unjittered, m_depth.Get());
            vp.Width = float(width);
            vp.Height = float(height);
            context->RSSetViewports(1, &vp);
            // Same scene time and input size; only the projection's jitter is removed.
            draw_scene(context, true);
        }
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
        if (settings.jitter_comparison)
            post_process(context, m_unjittered_output, 4, m_unjittered_input.srv.Get());
        post_process(context, m_current, 4);
        post_process(context, m_diagnostic, settings.diagnostic ? settings.diagnostic : 4);
        post_process(context, m_history[m_history_index], 0);
        m_history_index = 1 - m_history_index;
        post_process(context, m_temporal, 5);
        m_comparison_ready = settings.jitter_comparison;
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
    if (index == 4)
        return m_comparison_ready ? m_unjittered_output.srv.Get() : nullptr;
    return m_diagnostic.srv.Get();
}

vector<XMFLOAT4> VillageScene::read_pixels(ID3D11Device* device, ID3D11DeviceContext* context,
                                         const Target& source) const
{
    vector<XMFLOAT4> pixels;
    if (!source.texture) return pixels;
    D3D11_TEXTURE2D_DESC description{};
    source.texture->GetDesc(&description);
    description.Usage = D3D11_USAGE_STAGING;
    description.BindFlags = 0;
    description.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ComPtr<ID3D11Texture2D> copy;
    if (FAILED(device->CreateTexture2D(&description, nullptr, &copy))) return pixels;
    context->CopyResource(copy.Get(), source.texture.Get());
    D3D11_MAPPED_SUBRESOURCE mapped{};
    if (FAILED(context->Map(copy.Get(), 0, D3D11_MAP_READ, 0, &mapped))) return pixels;
    pixels.resize(size_t(description.Width) * description.Height);
    for (UINT y = 0; y < description.Height; ++y)
        memcpy(pixels.data() + size_t(y) * description.Width,
               static_cast<const uint8_t*>(mapped.pData) + y * mapped.RowPitch,
               size_t(description.Width) * sizeof(XMFLOAT4));
    context->Unmap(copy.Get(), 0);
    return pixels;
}

VillageScene::JitterAnalysis VillageScene::analyze_jitter(ID3D11Device* device, ID3D11DeviceContext* context) const
{
    JitterAnalysis result;
    if (!m_comparison_ready) return result;
    const auto reference = read_pixels(device, context, m_reference);
    const auto off = read_pixels(device, context, m_unjittered_output);
    const auto current = read_pixels(device, context, m_current);
    const auto temporal = read_pixels(device, context, m_temporal);
    if (reference.empty() || off.size() != reference.size() || current.size() != reference.size()
        || temporal.size() != reference.size()) return result;
    const auto difference = [](const XMFLOAT4& a, const XMFLOAT4& b)
    {
        return (double(abs(a.x - b.x)) + abs(a.y - b.y) + abs(a.z - b.z)) / 3;
    };
    array<double, 4> sums{};
    for (size_t i = 0; i < reference.size(); ++i)
    {
        sums[0] += difference(off[i], reference[i]);
        sums[1] += difference(current[i], reference[i]);
        sums[2] += difference(temporal[i], reference[i]);
        sums[3] += difference(off[i], current[i]);
    }
    for (int i = 0; i < 3; ++i)
        result.reference_difference[i] = float(sums[i] / reference.size());
    result.sampling_difference = float(sums[3] / reference.size());
    result.valid = all_of(sums.begin(), sums.end(), [](double value) { return isfinite(value); });
    return result;
}

bool VillageScene::verify_readback(ID3D11Device* device, ID3D11DeviceContext* context)
{
    D3D11_TEXTURE2D_DESC desc{};
    m_motion.texture->GetDesc(&desc);
    desc.Usage = D3D11_USAGE_STAGING;
    desc.BindFlags = 0;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ComPtr<ID3D11Texture2D> staging;
    if (FAILED(device->CreateTexture2D(&desc, nullptr, &staging)))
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
    if (!render(device, context, freeze, 0) || !render(device, context, freeze, 0))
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
    if (!still) return false;
    // With a fixed camera and no jitter, static surfaces stay gray while residents still move.
    freeze.paused = false;
    freeze.camera_paused = true;
    for (int i = 0; i < 8; ++i)
        if (!render(device, context, freeze, 1.0f / 30)) return false;
    context->CopyResource(staging.Get(), m_motion.texture.Get());
    if (FAILED(context->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &data))) return false;
    int dynamic_pixels = 0, static_pixels = 0;
    for (UINT y = 0; y < desc.Height; ++y)
    {
        auto* row = reinterpret_cast<const XMFLOAT4*>(static_cast<const uint8_t*>(data.pData) + y * data.RowPitch);
        for (UINT x = 0; x < desc.Width; ++x)
        {
            if (abs(row[x].x) + abs(row[x].y) > .00001f) ++dynamic_pixels;
            else ++static_pixels;
        }
    }
    context->Unmap(staging.Get(), 0);
    if (dynamic_pixels == 0 || static_pixels <= 100) return false;

    // A stationary scene with alternating jitter must stay gray in the default diagnostic,
    // while the untouched reprojection vectors retain the known half-input-pixel offset.
    freeze.camera_paused = freeze.residents_paused = true;
    freeze.jitter = true;
    freeze.diagnostic = 2;
    for (int resolution = 0; resolution < 3; ++resolution)
    {
        freeze.resolution = resolution;
        freeze.motion_include_jitter = false;
        if (!render(device, context, freeze, 1.0f / 60)) return false;
        const float expected_x = .5f / (160 << resolution);
        const float expected_y = .5f / ((160 << resolution) * 9 / 16);
        float last_x = 0;
        for (float range : {.1f, 8.0f})
        {
            freeze.motion_range = range;
            if (!render(device, context, freeze, 1.0f / 60)) return false;
            const auto raw = read_pixels(device, context, m_motion);
            const auto diagnostic = read_pixels(device, context, m_diagnostic);
            if (raw.empty() || diagnostic.empty()) return false;
            for (const auto& p : raw)
                if (p.w > 0 && (abs(abs(p.x) - expected_x) > .00002f
                    || abs(abs(p.y) - expected_y) > .00002f)) return false;
            for (const auto& p : diagnostic)
                if (!isfinite(p.x) || !isfinite(p.y) || !isfinite(p.z)
                    || max({abs(p.x - .5f), abs(p.y - .5f), abs(p.z - .5f)}) > .015f) return false;
            const auto surface_pixel = find_if(raw.begin(), raw.end(), [](const auto& p) { return p.w > 0; });
            if (surface_pixel == raw.end() || (last_x != 0 && last_x * surface_pixel->x >= 0)) return false;
            last_x = surface_pixel->x;
        }
        freeze.motion_range = .1f;
        freeze.motion_include_jitter = true;
        if (!render(device, context, freeze, 1.0f / 60)) return false;
        const auto with_jitter = read_pixels(device, context, m_diagnostic);
        if (with_jitter.empty()) return false;
        const auto colored = count_if(with_jitter.begin(), with_jitter.end(), [](const auto& p)
        {
            return max({p.x, p.y, p.z}) - min({p.x, p.y, p.z}) > .5f;
        });
        if (colored < 100) return false;
    }
    // After freezing the sample phase too, display-only controls must leave both raw
    // vectors unchanged and the accumulated output stable (history weight 1, zero motion).
    freeze.paused = true;
    freeze.history_weight = 1;
    freeze.reject_depth = false;
    if (!render(device, context, freeze, 0) || !render(device, context, freeze, 0)) return false;
    const auto raw_before = read_pixels(device, context, m_motion);
    const auto temporal_before = read_pixels(device, context, m_temporal);
    freeze.motion_include_jitter = false;
    freeze.motion_range = 8;
    if (!render(device, context, freeze, 0)) return false;
    const auto raw_after = read_pixels(device, context, m_motion);
    const auto temporal_after = read_pixels(device, context, m_temporal);
    if (raw_before.empty() || temporal_before.empty() || raw_before.size() != raw_after.size()
        || temporal_before.size() != temporal_after.size()) return false;
    // Linear texture fetches can introduce rounding even at a stationary pixel center.
    for (size_t i = 0; i < raw_before.size(); ++i)
        if (memcmp(&raw_before[i], &raw_after[i], sizeof(XMFLOAT4)) != 0) return false;
    for (size_t i = 0; i < temporal_before.size(); ++i)
        if (max({abs(temporal_before[i].x - temporal_after[i].x),
                 abs(temporal_before[i].y - temporal_after[i].y),
                 abs(temporal_before[i].z - temporal_after[i].z)}) > .0001f) return false;
    // Same-scene A/B comparisons: equal with jitter disabled, different with it enabled.
    freeze.paused = false;
    freeze.history_weight = .85f;
    freeze.reject_depth = freeze.reproject = freeze.jitter_comparison = true;
    const auto rgb_difference = [](const vector<XMFLOAT4>& a, const vector<XMFLOAT4>& b)
    {
        if (a.empty() || a.size() != b.size()) return -1.0;
        double sum = 0;
        for (size_t i = 0; i < a.size(); ++i)
            sum += abs(a[i].x - b[i].x) + abs(a[i].y - b[i].y) + abs(a[i].z - b[i].z);
        return sum / (3 * a.size());
    };
    for (int resolution = 0; resolution < 3; ++resolution)
    {
        freeze.resolution = resolution;
        freeze.jitter = false;
        reset_history();
        if (!render(device, context, freeze, 1.0f / 60)) return false;
        auto analysis = analyze_jitter(device, context);
        if (!analysis.valid || analysis.sampling_difference > .00001f) return false;
        freeze.jitter = true;
        reset_history();
        if (!render(device, context, freeze, 1.0f / 60)) return false;
        const auto first = read_pixels(device, context, m_current);
        const auto off = read_pixels(device, context, m_unjittered_output);
        const auto reference = read_pixels(device, context, m_reference);
        if (rgb_difference(first, read_pixels(device, context, m_temporal)) > .00001) return false;
        if (!render(device, context, freeze, 1.0f / 60)) return false;
        const auto second = read_pixels(device, context, m_current);
        if (rgb_difference(first, second) <= .0001
            || rgb_difference(off, read_pixels(device, context, m_unjittered_output)) > .00001
            || rgb_difference(reference, read_pixels(device, context, m_reference)) > .00001
            || rgb_difference(second, read_pixels(device, context, m_temporal)) <= .00001) return false;
        analysis = analyze_jitter(device, context);
        if (!analysis.valid || analysis.sampling_difference <= .0001f) return false;
        freeze.history_weight = 0;
        if (!render(device, context, freeze, 1.0f / 60)
            || rgb_difference(read_pixels(device, context, m_current), read_pixels(device, context, m_temporal)) > .00001) return false;
        freeze.history_weight = .85f;
    }
    freeze.jitter_comparison = false;
    if (!render(device, context, freeze, 1.0f / 60) || view(4) || analyze_jitter(device, context).valid) return false;
    return true;
}

bool VillageScene::verify_paths()
{
    return VillageSimulation::verify();
}
} // namespace Village
