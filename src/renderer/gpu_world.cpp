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

bool GpuWorld::setMap(SDL_GPUDevice *dev, const Map &map, const DirectionalLight &light)
{
    std::vector<Vertex> mesh = buildMapMesh(map, light);
    if (mesh.empty()) return false;
    Uint32 bytes = Uint32(mesh.size() * sizeof(Vertex));

    if (vertices) SDL_ReleaseGPUBuffer(dev, vertices);
    SDL_GPUBufferCreateInfo bi{};
    bi.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
    bi.size = bytes;
    vertices = SDL_CreateGPUBuffer(dev, &bi);

    SDL_GPUTransferBufferCreateInfo ti{};
    ti.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    ti.size = bytes;
    SDL_GPUTransferBuffer* tb = SDL_CreateGPUTransferBuffer(dev, &ti);
    if (!vertices || !tb) return false;

    void* dst = SDL_MapGPUTransferBuffer(dev, tb, false);
    if (!dst) return false;
    SDL_memcpy(dst, mesh.data(), bytes);
    SDL_UnmapGPUTransferBuffer(dev, tb);

    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(dev);
    if (!cmd) return false;
    SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTransferBufferLocation from{ tb, 0 };
    SDL_GPUBufferRegion to{ vertices, 0, bytes };
    SDL_UploadToGPUBuffer(copy, &from, &to, false);
    SDL_EndGPUCopyPass(copy);
    bool ok = SDL_SubmitGPUCommandBuffer(cmd);
    SDL_ReleaseGPUTransferBuffer(dev, tb);
    vertCount = Uint32(mesh.size());
    return ok;
}

bool GpuWorld::init(SDL_GPUDevice *dev, SDL_Window *win)
{
    SDL_GPUShader* vs = Shader::loadShader(dev, "shaders/world.vert.dxbc", SDL_GPU_SHADERSTAGE_VERTEX, 1);
    SDL_GPUShader* fs = Shader::loadShader(dev, "shaders/world.frag.dxbc", SDL_GPU_SHADERSTAGE_FRAGMENT);
    if (!vs || !fs)
    {
        if (vs) SDL_ReleaseGPUShader(dev, vs);
        if (fs) SDL_ReleaseGPUShader(dev, fs);
        return false;
    }

    SDL_GPUVertexBufferDescription vb{};
    vb.pitch = sizeof(Vertex);
    vb.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;

    SDL_GPUVertexAttribute attr[2] = 
    {
        { 0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, 0 },
        { 1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, 3 * sizeof(float) },
    };

    SDL_GPUColorTargetDescription target{};
    target.format = SDL_GetGPUSwapchainTextureFormat(dev, win);

    SDL_GPUGraphicsPipelineCreateInfo info{};
    info.vertex_shader = vs;
    info.fragment_shader = fs;
    info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    info.vertex_input_state = { &vb, 1, attr, 2 };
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

    return true;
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
    SDL_DrawGPUPrimitives(pass, vertCount, 1, 0, 0);
    SDL_EndGPURenderPass(pass);
}

void GpuWorld::destroy(SDL_GPUDevice* dev)
{
    if (depth) SDL_ReleaseGPUTexture(dev, depth);
    if (vertices) SDL_ReleaseGPUBuffer(dev, vertices);
    if (pipeline) SDL_ReleaseGPUGraphicsPipeline(dev, pipeline);
}
