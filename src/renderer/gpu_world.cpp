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
    for (auto& [id, t] : spriteTextures) SDL_ReleaseGPUTexture(dev, t);
    spriteTextures.clear();
    spriteDraws.clear();
    hudDraws.clear();

    if (skyTex) SDL_ReleaseGPUTexture(dev, skyTex);
    skyTex = nullptr;
    const SkyBox& sky = res.fetchActiveSky();
    if (sky.valid && !(skyTex = makeSky(dev, sky))) return false;

    sectorHeights.clear();
    return syncMap(dev, map, res, light);
}

bool GpuWorld::init(SDL_GPUDevice *dev, SDL_Window *win)
{
    SDL_GPUBufferCreateInfo sbi{};
    sbi.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
    sbi.size = MAX_SPRITES * 6 * sizeof(Vertex);
    spriteBuf = SDL_CreateGPUBuffer(dev, &sbi);
    SDL_GPUTransferBufferCreateInfo sti{};
    sti.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    sti.size = sbi.size;
    spriteTransfer = SDL_CreateGPUTransferBuffer(dev, &sti);
    if (!spriteBuf || !spriteTransfer) return false;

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

    SDL_GPUVertexAttribute attr[4] = 
    {
        { 0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, 0 },
        { 1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, 3 * sizeof(float) },
        { 2, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT,  5 * sizeof(float) },
        { 3, 0, SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM, 6 * sizeof(float) }
    };

    SDL_GPUColorTargetDescription target{};
    target.format = SDL_GetGPUSwapchainTextureFormat(dev, win);

    SDL_GPUGraphicsPipelineCreateInfo info{};
    info.vertex_shader = vs;
    info.fragment_shader = fs;
    info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    info.vertex_input_state = { &vb, 1, attr, 4 };
    info.depth_stencil_state.enable_depth_test = true;
    info.depth_stencil_state.enable_depth_write = true;
    info.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS;
    info.target_info.color_target_descriptions = &target;
    info.target_info.num_color_targets = 1;
    info.target_info.has_depth_stencil_target = true;
    info.target_info.depth_stencil_format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT;

    pipeline = SDL_CreateGPUGraphicsPipeline(dev, &info);

    info.depth_stencil_state.enable_depth_write = false;
    info.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS_OR_EQUAL;
    info.rasterizer_state.enable_depth_bias = true;
    info.rasterizer_state.depth_bias_constant_factor = -4.0f;
    info.rasterizer_state.depth_bias_slope_factor = -1.0f;
    decalPipeline = SDL_CreateGPUGraphicsPipeline(dev, &info);
    info.depth_stencil_state.enable_depth_write = true;
    info.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS;
    info.rasterizer_state = {};

    SDL_GPUBufferCreateInfo dbi{};
    dbi.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
    dbi.size = MAX_DECALS * 6 * sizeof(Vertex);
    decalBuf = SDL_CreateGPUBuffer(dev, &dbi);
    SDL_GPUTransferBufferCreateInfo dti{};
    dti.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    dti.size = dbi.size;
    decalTransfer = SDL_CreateGPUTransferBuffer(dev, &dti);

    auto& blend = target.blend_state;
    blend.enable_blend = true;
    blend.src_color_blendfactor = blend.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
    blend.dst_color_blendfactor = blend.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    blend.color_blend_op = blend.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
    info.depth_stencil_state.enable_depth_test = false;
    info.depth_stencil_state.enable_depth_write = false;
    hudPipeline = SDL_CreateGPUGraphicsPipeline(dev, &info);
    blend = {};
    info.depth_stencil_state.enable_depth_test = true;
    info.depth_stencil_state.enable_depth_write = true;

    SDL_ReleaseGPUShader(dev, vs);
    SDL_ReleaseGPUShader(dev, fs);
    if (!pipeline) return false;

    SDL_GPUBufferCreateInfo hbi{};
    hbi.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
    hbi.size = MAX_HUD_VERTS * sizeof(Vertex);
    hudBuf = SDL_CreateGPUBuffer(dev, &hbi);
    SDL_GPUTransferBufferCreateInfo hti{};
    hti.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    hti.size = hbi.size;
    hudTransfer = SDL_CreateGPUTransferBuffer(dev, &hti);
    if (!hudPipeline || !hudBuf || !hudTransfer) return false;
    if (!decalPipeline || !decalBuf || !decalTransfer) return false;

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

    Texture v;
    v.width = v.height = 256;
    v.pixels.resize(256 * 256);
    for (int y = 0; y < 256; y++)
        for (int x = 0; x < 256; x++)
        {
            float dx = (x + 0.5f) / 256 * 2 - 1, dy = (y + 0.5f) / 256 * 2 - 1;
            float a = std::clamp((std::sqrt(dx * dx + dy * dy) - 0.5f) / 0.8f, 0.0f, 1.0f);
            v.pixels[y * 256 + x] = (Uint32(a * 255) << 24) | 200;   // red
        }
    vignette = makeTexture(dev, v);

    SDL_GPUSamplerCreateInfo li{};
    li.min_filter = li.mag_filter = SDL_GPU_FILTER_LINEAR;
    li.address_mode_u = li.address_mode_v = li.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    linearSampler = SDL_CreateGPUSampler(dev, &li);
    if (!vignette || !linearSampler) return false;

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

    if (!decalDraws.empty())
    {
        SDL_BindGPUGraphicsPipeline(pass, decalPipeline);
        SDL_GPUBufferBinding decals{ decalBuf, 0 };
        SDL_BindGPUVertexBuffers(pass, 0, &decals, 1);
        for (Uint32 i = 0; i < decalDraws.size(); i++)
        {
            SDL_GPUTextureSamplerBinding tsb{ spriteTextures.at(decalDraws[i]), sampler };
            SDL_BindGPUFragmentSamplers(pass, 0, &tsb, 1);
            SDL_DrawGPUPrimitives(pass, 6, 1, i * 6, 0);
        }
        SDL_BindGPUGraphicsPipeline(pass, pipeline);
    }

    if (!spriteDraws.empty())
    {
        SDL_GPUBufferBinding sprites{ spriteBuf, 0 };
        SDL_BindGPUVertexBuffers(pass, 0, &sprites, 1);
        for (Uint32 i = 0; i < spriteDraws.size(); i++)
        {
            SDL_GPUTextureSamplerBinding tsb{ spriteTextures.at(spriteDraws[i]), sampler };
            SDL_BindGPUFragmentSamplers(pass, 0, &tsb, 1);
            SDL_DrawGPUPrimitives(pass, 6, 1, i * 6, 0);
        }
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

    if (!hudDraws.empty())
    {
        const float identity[16] = { 1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1 };
        SDL_PushGPUVertexUniformData(cmd, 0, identity, sizeof(identity));
        SDL_BindGPUGraphicsPipeline(pass, hudPipeline);
        SDL_GPUBufferBinding hud{ hudBuf, 0 };
        SDL_BindGPUVertexBuffers(pass, 0, &hud, 1);
        for (const HudDraw& d : hudDraws)
        {
            SDL_GPUTextureSamplerBinding tsb{ d.tex, d.sampler };
            SDL_BindGPUFragmentSamplers(pass, 0, &tsb, 1);
            SDL_DrawGPUPrimitives(pass, d.count, 1, d.first, 0);
        }
    }

    SDL_EndGPURenderPass(pass);
}

void GpuWorld::destroy(SDL_GPUDevice* dev)
{
    for (auto& [id, t] : textures) SDL_ReleaseGPUTexture(dev, t);
    if (hudPipeline) SDL_ReleaseGPUGraphicsPipeline(dev, hudPipeline);
    if (hudBuf) SDL_ReleaseGPUBuffer(dev, hudBuf);
    if (hudTransfer) SDL_ReleaseGPUTransferBuffer(dev, hudTransfer);
    if (decalPipeline) SDL_ReleaseGPUGraphicsPipeline(dev, decalPipeline);
    if (vignette) SDL_ReleaseGPUTexture(dev, vignette);
    if (linearSampler) SDL_ReleaseGPUSampler(dev, linearSampler);
    if (decalBuf) SDL_ReleaseGPUBuffer(dev, decalBuf);
    if (decalTransfer) SDL_ReleaseGPUTransferBuffer(dev, decalTransfer);
    if (skyTex) SDL_ReleaseGPUTexture(dev, skyTex);
    if (skySampler) SDL_ReleaseGPUSampler(dev, skySampler);
    if (skyPipeline) SDL_ReleaseGPUGraphicsPipeline(dev, skyPipeline);
    if (sampler) SDL_ReleaseGPUSampler(dev, sampler);
    if (depth) SDL_ReleaseGPUTexture(dev, depth);
    if (vertices) SDL_ReleaseGPUBuffer(dev, vertices);
    if (pipeline) SDL_ReleaseGPUGraphicsPipeline(dev, pipeline);
}

bool GpuWorld::syncMap(SDL_GPUDevice *dev, const Map &map, const ResourceManager &res, const DirectionalLight &light)
{
    std::vector<float> current;
    for (const Sector& s : map.sectors)
    {
        current.push_back(s.floorHt);
        current.push_back(s.ceilingHt);
    }

    if (current == sectorHeights) return true;

    if (!updateGeometry(dev, map, res, light)) return false;
    sectorHeights = current;
    return true;
}

bool GpuWorld::updateGeometry(SDL_GPUDevice *dev, const Map &map, const ResourceManager &res, const DirectionalLight &light)
{
    MapMesh mesh = buildMapMesh(map, light, res.wallTexSize());
    if (mesh.vertices.empty()) return false;

    Texture white;
    white.width = white.height = 1;
    white.pixels = { 0xFFFFFFFFu };

    for (const Batch& b : mesh.batches)
    {
        if (textures.count(b.tex)) continue;
        const Texture& src = b.tex >= 0 ? res.fetchWallTex(b.tex) : b.tex == TEX_FLOOR ? res.m_defFloor : b.tex == TEX_CEIL ? res.m_defCeil : white;
        SDL_GPUTexture* t = makeTexture(dev, src);
        if (!t) return false;
        textures[b.tex] = t;
    }

    Uint32 bytes = Uint32(mesh.vertices.size() * sizeof(Vertex));
    SDL_GPUBufferCreateInfo bi{};
    bi.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
    bi.size = bytes;
    SDL_GPUBuffer* fresh = SDL_CreateGPUBuffer(dev, &bi);
    if (!fresh || !upload(dev, mesh.vertices.data(), bytes, fresh, nullptr))
    {
        if (fresh) SDL_ReleaseGPUBuffer(dev, fresh);
        return false;
    }

    if (vertices) SDL_ReleaseGPUBuffer(dev, vertices);
    vertices = fresh;
    batches = mesh.batches;
    return true;
}

void GpuWorld::uploadHud(SDL_GPUDevice* dev, SDL_GPUCommandBuffer* cmd, const ResourceManager& res, const std::vector<Quad2D>& quads, const std::vector<TextItem>& text, float flash)
{
    hudDraws.clear();
    std::vector<Vertex> verts;

    auto push = [&](float x, float y, float u, float v, Uint32 tint, float light = 1.0f)
    {
        verts.push_back({ x / DEF_WIN_WIDTH * 2 - 1, 1 - y / DEF_WIN_HEIGHT * 2, 0, u, v, light, tint });
    };
    auto quad = [&](SDL_GPUTexture* t, SDL_GPUSampler* s, SDL_FRect d, float u0, float v0, float u1, float v1, Uint32 tint)
    {
        Uint32 first = Uint32(verts.size());
        push(d.x, d.y, u0, v0, tint); push(d.x + d.w, d.y, u1, v0, tint); push(d.x + d.w, d.y + d.h, u1, v1, tint);
        push(d.x, d.y, u0, v0, tint); push(d.x + d.w, d.y + d.h, u1, v1, tint); push(d.x, d.y + d.h, u0, v1, tint);
        hudDraws.push_back({ t, s, first, 6 });
    };

    for (const Quad2D& q : quads)
    {
        if (q.texId < 0 || q.texId >= res.spriteTexSize()) continue;
        const Texture& tex = res.fetchSpriteTex(q.texId);
        SDL_GPUTexture*& gpuTex = spriteTextures[q.texId];
        if (!gpuTex) gpuTex = makeTexture(dev, tex);
        if (!gpuTex) continue;
        quad(gpuTex, sampler, q.dst, q.src.x / tex.floatWidth, q.src.y / tex.floatHeight,
             (q.src.x + q.src.w) / tex.floatWidth, (q.src.y + q.src.h) / tex.floatHeight, 0xFFFFFFFF);
    }

    if (flash > 0.0f)
    {
        Uint32 alpha = Uint32(std::min(flash, 1.0f) * 255);
        quad(vignette, linearSampler, { 0, 0, float(DEF_WIN_WIDTH), float(DEF_WIN_HEIGHT) },
             0, 0, 1, 1, (alpha << 24) | 0x00FFFFFF);
    }

    for (const TextItem& item : text)
        for (auto* seq = TTF_GetGPUTextDrawData(item.text); seq; seq = seq->next)
        {
            Uint32 first = Uint32(verts.size());
            for (int i = 0; i < seq->num_indices; i++)
            {
                int k = seq->indices[i];
                push(item.x + seq->xy[k].x, item.y - seq->xy[k].y, seq->uv[k].x, seq->uv[k].y, item.color, 2.0f);
            }
            hudDraws.push_back({ seq->atlas_texture, sampler, first, Uint32(seq->num_indices) });
        }

    if (verts.empty() || verts.size() > MAX_HUD_VERTS) { hudDraws.clear(); return; }

    void* dst = SDL_MapGPUTransferBuffer(dev, hudTransfer, true);
    if (!dst) { hudDraws.clear(); return; }
    Uint32 bytes = Uint32(verts.size() * sizeof(Vertex));
    SDL_memcpy(dst, verts.data(), bytes);
    SDL_UnmapGPUTransferBuffer(dev, hudTransfer);

    SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTransferBufferLocation from{ hudTransfer, 0 };
    SDL_GPUBufferRegion to{ hudBuf, 0, bytes };
    SDL_UploadToGPUBuffer(copy, &from, &to, true);
    SDL_EndGPUCopyPass(copy);
}
void GpuWorld::uploadSprites(SDL_GPUDevice *dev, SDL_GPUCommandBuffer *cmd, const Map &map, const ResourceManager &res, const std::vector<Sprite3D> &sprites, const Camera &cam)
{
    spriteDraws.clear();
    Vertex* out = static_cast<Vertex*>(SDL_MapGPUTransferBuffer(dev, spriteTransfer, true));
    if (!out) return;

    Vector3 right = cam.camToWorldDir({1, 0, 0});
    Vector3 up = cam.camToWorldDir({0, 1, 0});

    for (const Sprite3D& s : sprites)
    {
        if (spriteDraws.size() >= MAX_SPRITES) break;
        if (s.texId < 0 || s.texId >= res.spriteTexSize()) continue;
        const Texture& tex = res.fetchSpriteTex(s.texId);

        SDL_GPUTexture*& gpuTex = spriteTextures[s.texId];
        if (!gpuTex) gpuTex = makeTexture(dev, tex);
        if (!gpuTex) continue;

        float w = s.width, h = s.height;
        float u0 = 0, v0 = 0, u1 = 1, v1 = 1;
        if (s.clipId >= 0)
        {
            SDL_FRect r = s.anim.rect(res.getAnims().get(s.clipId));
            if (s.perPixelQuadSize > 0.0f)
            {
                w = r.w * s.perPixelQuadSize;
                h = r.h * s.perPixelQuadSize;
            }
            u0 = r.x / tex.floatWidth;  u1 = (r.x + r.w) / tex.floatWidth;
            v0 = r.y / tex.floatHeight; v1 = (r.y + r.h) / tex.floatHeight;
        }

        int sec = map.sectorAt({ s.pos.x, s.pos.z });
        float light = sec >= 0 ? std::clamp(float(map.sectors[sec].light), 0.0f, 1.0f) : 1.0f;

        auto corner = [&](float side, float rise, float u, float v)
        {
            float dx = side * w * 0.5f, dy = rise * h;
            return Vertex{ s.pos.x + right.x * dx + up.x * dy,
                           s.pos.y + right.y * dx + up.y * dy,
                           s.pos.z + right.z * dx + up.z * dy,
                           u, v, light, s.renderTint };
        };
        Vertex a = corner(-1, 0, u0, v1), b = corner(1, 0, u1, v1);
        Vertex c = corner(1, 1, u1, v0),  d = corner(-1, 1, u0, v0);
        for (const Vertex& vert : { a, b, c, a, c, d }) *out++ = vert;
        spriteDraws.push_back(s.texId);
    }

    SDL_UnmapGPUTransferBuffer(dev, spriteTransfer);
    if (spriteDraws.empty()) return;

    SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTransferBufferLocation from{ spriteTransfer, 0 };
    SDL_GPUBufferRegion to{ spriteBuf, 0, Uint32(spriteDraws.size() * 6 * sizeof(Vertex)) };
    SDL_UploadToGPUBuffer(copy, &from, &to, true);
    SDL_EndGPUCopyPass(copy);
}

void GpuWorld::uploadDecals(SDL_GPUDevice* dev, SDL_GPUCommandBuffer* cmd, const Map& map, const ResourceManager& res, const std::vector<Decal>& actorDecals, const Camera& cam, DirectionalLight light)
{
    decalDraws.clear();
    Vertex* out = static_cast<Vertex*>(SDL_MapGPUTransferBuffer(dev, decalTransfer, true));
    if (!out) return;

    light.dir = light.dir.normalized();
    Vector3 cp = cam.getPos();
    Vector2 camXZ{ cp.x, cp.z };

    for (const std::vector<Decal>* list : { &map.decals, &actorDecals })
    {
        for (const Decal& d : *list)
        {
            if (decalDraws.size() >= MAX_DECALS) break;
            if (d.wall < 0 || d.wall >= (int)map.walls.size()) continue;
            if (d.texId < 0 || d.texId >= res.spriteTexSize()) continue;
            const Wall& w = map.walls[d.wall];
            if ((w.line.sideOf(camXZ) > 0.0f) == d.onBackside) continue;

            const Texture& tex = res.fetchSpriteTex(d.texId);
            SDL_GPUTexture*& gpuTex = spriteTextures[d.texId];
            if (!gpuTex) gpuTex = makeTexture(dev, tex);
            if (!gpuTex) continue;

            Vector2 size = getDecalWorldSize(d, res.getAnims());
            float u0 = 0, v0 = 0, u1 = 1, v1 = 1;
            if (d.clipId >= 0)
            {
                SDL_FRect r = d.anim.rect(res.getAnims().get(d.clipId));
                u0 = r.x / tex.floatWidth;  u1 = (r.x + r.w) / tex.floatWidth;
                v0 = r.y / tex.floatHeight; v1 = (r.y + r.h) / tex.floatHeight;
            }

            Vector2 a = w.line.start, b = w.line.end;
            float len = (b - a).length();
            Vector2 dir = (b - a) / len;
            float s = d.u * len;
            Vector2 mid = a + dir * s;
            Vector2 n = { -dir.y, dir.x };
            if (w.line.sideOf(mid + n) < 0.0f) n = n * -1.0f;
            if (d.onBackside) n = n * -1.0f;

            Vector2 off = n * 0.01f;
            Vector2 left  = a + dir * (s - size.x * 0.5f) + off;
            Vector2 right = a + dir * (s + size.x * 0.5f) + off;
            float yBot = d.pos.y - size.y * 0.5f, yTop = d.pos.y + size.y * 0.5f;
            float uL = d.onBackside ? u1 : u0;
            float uR = d.onBackside ? u0 : u1;

            int sec = d.onBackside ? w.backSect : w.frontSect;
            if (sec < 0) sec = w.frontSect;
            auto normal = w.normal;
            if (d.onBackside) normal = -normal;
            float c = std::clamp(float(shade(normal, light) * map.sectors[sec].light), 0.0f, 1.0f);

            Vertex v00{ left.x,  yBot, left.y,  uL, v1, c }, v10{ right.x, yBot, right.y, uR, v1, c };
            Vertex v11{ right.x, yTop, right.y, uR, v0, c }, v01{ left.x,  yTop, left.y,  uL, v0, c };
            for (const Vertex& vert : { v00, v10, v11, v00, v11, v01 }) *out++ = vert;
            decalDraws.push_back(d.texId);
        }
    }

    SDL_UnmapGPUTransferBuffer(dev, decalTransfer);
    if (decalDraws.empty()) return;

    SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTransferBufferLocation from{ decalTransfer, 0 };
    SDL_GPUBufferRegion to{ decalBuf, 0, Uint32(decalDraws.size() * 6 * sizeof(Vertex)) };
    SDL_UploadToGPUBuffer(copy, &from, &to, true);
    SDL_EndGPUCopyPass(copy);
}
