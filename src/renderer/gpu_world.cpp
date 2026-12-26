#include "renderer/gpu_world.hpp"
#include "engine/core/shader.hpp"
#include "map_mesh.hpp"
#include <cmath>

namespace
{
    void viewProj(const Camera& cam, float m[16])
    {
        float cy = cam.getCosYaw(), sy = cam.getSinYaw();
        float cp = cam.getCosPitch(), sp = -cam.getSinPitch();
        Vector3 p = cam.getPos();

        float view[3][4] = {
            { cy,       0,  -sy,      0 },
            { -sp * sy, cp, -sp * cy, 0 },
            { cp * sy,  sp, cp * cy,  0 },
        };
        for (auto& r : view) r[3] = -(r[0] * p.x + r[1] * p.y + r[2] * p.z);

        const float n = cam.getNear(), f = 1000.0f;
        const float scaleX = cam.getFocal() / HALF_WID;
        const float scaleY = cam.getFocal() / HALF_HT;
        const float a = f / (f - n);

        for (int c = 0; c < 4; c++)
        {
            m[c * 4 + 0] = view[0][c] * scaleX;
            m[c * 4 + 1] = view[1][c] * scaleY;
            m[c * 4 + 2] = view[2][c] * a - (c == 3 ? a * n : 0.0f);
            m[c * 4 + 3] = view[2][c];
        }
    }
}

namespace
{
    // Uploads to a texture if tex is set, otherwise to buf
    bool upload(SDL_GPUDevice* dev, const void* data, Uint32 bytes, SDL_GPUBuffer* buf, SDL_GPUTexture* tex, Uint32 w = 0, Uint32 h = 0, Uint32 layer = 0)
    {
        SDL_GPUTransferBufferCreateInfo ti{};
        ti.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
        ti.size = bytes;
        SDL_GPUTransferBuffer* tb = SDL_CreateGPUTransferBuffer(dev, &ti);
        if (!tb) return false;
        void* dst = SDL_MapGPUTransferBuffer(dev, tb, false);
        SDL_GPUCommandBuffer* cmd = dst ? SDL_AcquireGPUCommandBuffer(dev) : nullptr;
        if (!cmd) { SDL_ReleaseGPUTransferBuffer(dev, tb); return false; }
        SDL_memcpy(dst, data, bytes);
        SDL_UnmapGPUTransferBuffer(dev, tb);

        SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(cmd);
        if (tex)
        {
            SDL_GPUTextureTransferInfo from{};
            from.transfer_buffer = tb;
            SDL_GPUTextureRegion to{};
            to.texture = tex;
            to.layer = layer;
            to.w = w; to.h = h; to.d = 1;
            SDL_UploadToGPUTexture(copy, &from, &to, false);
        }
        else
        {
            SDL_GPUTransferBufferLocation from{ tb, 0 };
            SDL_GPUBufferRegion to{ buf, 0, bytes };
            SDL_UploadToGPUBuffer(copy, &from, &to, false);
        }
        SDL_EndGPUCopyPass(copy);
        bool ok = SDL_SubmitGPUCommandBuffer(cmd);
        SDL_ReleaseGPUTransferBuffer(dev, tb);
        return ok;
    }

    SDL_GPUTexture* makeSky(SDL_GPUDevice* dev, const SkyBox& sky)
    {
        int n = sky.faces[0].width;
        SDL_GPUTextureCreateInfo info{};
        info.type = SDL_GPU_TEXTURETYPE_CUBE;
        info.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
        info.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
        info.width = info.height = n;
        info.layer_count_or_depth = 6;
        info.num_levels = 1;
        SDL_GPUTexture* t = SDL_CreateGPUTexture(dev, &info);
        if (!t) return nullptr;

        std::vector<uint32_t> px(size_t(n) * n);
        for (Uint32 face = 0; face < 6; face++)
        {
            for (int y = 0; y < n; y++)
                for (int x = 0; x < n; x++)
                {
                    float s = 2.0f * (x + 0.5f) / n - 1.0f;
                    float v = 2.0f * (y + 0.5f) / n - 1.0f;
                    const Vector3 dirs[6] = {
                        { 1, -v, -s}, {-1, -v,  s}, { s,  1,  v},
                        { s, -1, -v}, { s, -v,  1}, {-s, -v, -1},
                    };
                    px[size_t(y) * n + x] = sky.sample(dirs[face]);
                }
            if (!upload(dev, px.data(), Uint32(px.size() * 4), nullptr, t, n, n, face))
            {
                SDL_ReleaseGPUTexture(dev, t);
                return nullptr;
            }
        }
        return t;
    }

    SDL_GPUTexture* makeTexture(SDL_GPUDevice* dev, const Texture& src)
    {
        SDL_GPUTextureCreateInfo info{};
        info.type = SDL_GPU_TEXTURETYPE_2D;
        info.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
        info.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
        info.width = src.width;
        info.height = src.height;
        info.layer_count_or_depth = 1;
        info.num_levels = 1;
        SDL_GPUTexture* t = SDL_CreateGPUTexture(dev, &info);
        if (t && !upload(dev, src.pixels.data(), Uint32(src.pixels.size() * 4), nullptr, t, src.width, src.height))
        {
            SDL_ReleaseGPUTexture(dev, t);
            return nullptr;
        }
        return t;
    }
}

bool GpuWorld::setMap(SDL_GPUDevice* dev, const Map& map, const ResourceManager& res, const DirectionalLight& light)
{
    for (auto& [id, t] : textures) SDL_ReleaseGPUTexture(dev, t);
    textures.clear();
    if (vertices) SDL_ReleaseGPUBuffer(dev, vertices);
    vertices = nullptr;

    if (skyTex) SDL_ReleaseGPUTexture(dev, skyTex);
    skyTex = nullptr;
    const SkyBox& sky = res.fetchActiveSky();
    if (sky.valid && !(skyTex = makeSky(dev, sky))) return false;

    MapMesh mesh = buildMapMesh(map, light, res.wallTexSize());
    if (mesh.vertices.empty()) return false;
    batches = mesh.batches;

    Texture white;
    white.width = white.height = 1;
    white.pixels = { 0xFFFFFFFFu };

    for (const Batch& b : batches)
    {
        const Texture& src = b.tex >= 0 ? res.fetchWallTex(b.tex) : b.tex == TEX_FLOOR ? res.m_defFloor : b.tex == TEX_CEIL ? res.m_defCeil : white;
        SDL_GPUTexture* t = makeTexture(dev, src);
        if (!t) return false;
        textures[b.tex] = t;
    }

    Uint32 bytes = Uint32(mesh.vertices.size() * sizeof(Vertex));
    SDL_GPUBufferCreateInfo bi{};
    bi.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
    bi.size = bytes;
    vertices = SDL_CreateGPUBuffer(dev, &bi);
    return vertices && upload(dev, mesh.vertices.data(), bytes, vertices, nullptr);
}

bool GpuWorld::init(SDL_GPUDevice *dev, SDL_Window *win)
{
    SDL_GPUShader* vs = Shader::loadShader(dev, "shaders/world.vert.dxbc", SDL_GPU_SHADERSTAGE_VERTEX, 1, 1);
    SDL_GPUShader* fs = Shader::loadShader(dev, "shaders/world.frag.dxbc", SDL_GPU_SHADERSTAGE_FRAGMENT, 0, 1);
    if (!vs || !fs)
    {
        if (vs) SDL_ReleaseGPUShader(dev, vs);
        if (fs) SDL_ReleaseGPUShader(dev, fs);
        return false;
    }

    SDL_GPUVertexBufferDescription vb{};
    vb.pitch = sizeof(Vertex);
    vb.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;

    SDL_GPUVertexAttribute attr[3] = 
    {
        { 0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, 0 },
        { 1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, 3 * sizeof(float) },
        { 2, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT,  5 * sizeof(float) },
    };

    SDL_GPUColorTargetDescription target{};
    target.format = SDL_GetGPUSwapchainTextureFormat(dev, win);

    SDL_GPUGraphicsPipelineCreateInfo info{};
    info.vertex_shader = vs;
    info.fragment_shader = fs;
    info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    info.vertex_input_state = { &vb, 1, attr, 3 };
    info.depth_stencil_state.enable_depth_test = true;
    info.depth_stencil_state.enable_depth_write = true;
    info.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS;
    info.target_info.color_target_descriptions = &target;
    info.target_info.num_color_targets = 1;
    info.target_info.has_depth_stencil_target = true;
    info.target_info.depth_stencil_format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT;

    pipeline = SDL_CreateGPUGraphicsPipeline(dev, &info);
    SDL_ReleaseGPUShader(dev, vs);
    SDL_ReleaseGPUShader(dev, fs);
    if (!pipeline) return false;

    SDL_GPUShader* svs = Shader::loadShader(dev, "shaders/sky.vert.dxbc", SDL_GPU_SHADERSTAGE_VERTEX, 1);
    SDL_GPUShader* sfs = Shader::loadShader(dev, "shaders/sky.frag.dxbc", SDL_GPU_SHADERSTAGE_FRAGMENT, 0, 1);
    if (svs && sfs)
    {
        info.vertex_shader = svs;
        info.fragment_shader = sfs;
        info.vertex_input_state = {};
        info.depth_stencil_state.enable_depth_write = false;
        info.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS_OR_EQUAL;
        skyPipeline = SDL_CreateGPUGraphicsPipeline(dev, &info);
    }
    if (svs) SDL_ReleaseGPUShader(dev, svs);
    if (sfs) SDL_ReleaseGPUShader(dev, sfs);
    if (!skyPipeline) return false;

    SDL_GPUSamplerCreateInfo ci{};
    ci.address_mode_u = ci.address_mode_v = ci.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    skySampler = SDL_CreateGPUSampler(dev, &ci);
    if (!skySampler) return false;

    SDL_GPUSamplerCreateInfo si{};
    si.address_mode_u = si.address_mode_v = si.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_REPEAT;
    sampler = SDL_CreateGPUSampler(dev, &si);
    return sampler != nullptr;
}

void GpuWorld::draw(SDL_GPUDevice* dev, SDL_GPUCommandBuffer* cmd, SDL_GPUTexture* screen, Uint32 w, Uint32 h, const Camera& cam)
{
    if (!depth || w != depthW || h != depthH)
    {
        if (depth) SDL_ReleaseGPUTexture(dev, depth);
        SDL_GPUTextureCreateInfo di{};
        di.type = SDL_GPU_TEXTURETYPE_2D;
        di.format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT;
        di.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
        di.width = w;
        di.height = h;
        di.layer_count_or_depth = 1;
        di.num_levels = 1;
        depth = SDL_CreateGPUTexture(dev, &di);
        depthW = w;
        depthH = h;
        if (!depth) return;
    }

    SDL_GPUColorTargetInfo color{};
    color.texture = screen;
    color.clear_color = { 0, 0, 0, 1 };
    color.load_op = SDL_GPU_LOADOP_CLEAR;
    color.store_op = SDL_GPU_STOREOP_STORE;

    SDL_GPUDepthStencilTargetInfo ds{};
    ds.texture = depth;
    ds.clear_depth = 1.0f;
    ds.load_op = SDL_GPU_LOADOP_CLEAR;
    ds.store_op = SDL_GPU_STOREOP_DONT_CARE;
    ds.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
    ds.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;

    float m[16];
    viewProj(cam, m);
    SDL_PushGPUVertexUniformData(cmd, 0, m, sizeof(m));

    SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(cmd, &color, 1, &ds);
    SDL_BindGPUGraphicsPipeline(pass, pipeline);
    SDL_GPUBufferBinding bind{ vertices, 0 };
    SDL_BindGPUVertexBuffers(pass, 0, &bind, 1);
    
    for (const Batch& b : batches)
    {
        SDL_GPUTextureSamplerBinding tsb{ textures.at(b.tex), sampler };
        SDL_BindGPUFragmentSamplers(pass, 0, &tsb, 1);
        SDL_DrawGPUPrimitives(pass, b.count, 1, b.first, 0);
    }

    if (skyTex)
    {
        float sx = HALF_WID / cam.getFocal(), sy = HALF_HT / cam.getFocal();
        Vector3 r = cam.camToWorldDir({1, 0, 0});
        Vector3 u = cam.camToWorldDir({0, 1, 0});
        Vector3 f = cam.camToWorldDir({0, 0, 1});
        float data[12] = { r.x * sx, r.y * sx, r.z * sx, 0, u.x * sy, u.y * sy, u.z * sy, 0, f.x, f.y, f.z, 0 };
        SDL_PushGPUVertexUniformData(cmd, 0, data, sizeof(data));
        SDL_BindGPUGraphicsPipeline(pass, skyPipeline);
        SDL_GPUTextureSamplerBinding sb{ skyTex, skySampler };
        SDL_BindGPUFragmentSamplers(pass, 0, &sb, 1);
        SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
    }

    SDL_EndGPURenderPass(pass);
}

void GpuWorld::destroy(SDL_GPUDevice* dev)
{
    for (auto& [id, t] : textures) SDL_ReleaseGPUTexture(dev, t);
    if (skyTex) SDL_ReleaseGPUTexture(dev, skyTex);
    if (skySampler) SDL_ReleaseGPUSampler(dev, skySampler);
    if (skyPipeline) SDL_ReleaseGPUGraphicsPipeline(dev, skyPipeline);
    if (sampler) SDL_ReleaseGPUSampler(dev, sampler);
    if (depth) SDL_ReleaseGPUTexture(dev, depth);
    if (vertices) SDL_ReleaseGPUBuffer(dev, vertices);
    if (pipeline) SDL_ReleaseGPUGraphicsPipeline(dev, pipeline);
}
