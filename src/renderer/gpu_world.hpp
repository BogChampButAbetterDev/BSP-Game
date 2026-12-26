#pragma once
#include <SDL3/SDL.h>
#include <unordered_map>
#include "engine/core/sprite3D.hpp"
#include "engine/world/camera.hpp"
#include "engine/resource/resource_manager.hpp"
#include "renderer/map_mesh.hpp"
#include "renderer/quad2d.hpp"
#include "renderer/gpu_text.hpp"

struct GpuWorld
{
    SDL_GPUGraphicsPipeline* pipeline = nullptr;
    SDL_GPUSampler* sampler = nullptr;
    SDL_GPUBuffer* vertices = nullptr;
    SDL_GPUTexture* depth = nullptr;
    Uint32 depthW = 0, depthH = 0;
    std::vector<Batch> batches;
    std::unordered_map<int, SDL_GPUTexture*> textures;

    static constexpr Uint32 MAX_SPRITES = 512;
    SDL_GPUBuffer* spriteBuf = nullptr;
    SDL_GPUTransferBuffer* spriteTransfer = nullptr;
    std::unordered_map<int, SDL_GPUTexture*> spriteTextures;
    std::vector<int> spriteDraws;

    static constexpr Uint32 MAX_DECALS = 256;
    SDL_GPUGraphicsPipeline* decalPipeline = nullptr;
    SDL_GPUBuffer* decalBuf = nullptr;
    SDL_GPUTransferBuffer* decalTransfer = nullptr;
    std::vector<int> decalDraws;

    static constexpr Uint32 MAX_HUD = 16;
    SDL_GPUGraphicsPipeline* hudPipeline = nullptr;
    SDL_GPUBuffer* hudBuf = nullptr;
    SDL_GPUTransferBuffer* hudTransfer = nullptr;

    SDL_GPUGraphicsPipeline* skyPipeline = nullptr;
    SDL_GPUSampler* skySampler = nullptr;
    SDL_GPUTexture* skyTex = nullptr;

    std::vector<float> sectorHeights;

    bool syncMap(SDL_GPUDevice* dev, const Map& map, const ResourceManager& res, const DirectionalLight& light);
    bool updateGeometry(SDL_GPUDevice* dev, const Map& map, const ResourceManager& res, const DirectionalLight& light);

    struct HudDraw { SDL_GPUTexture* tex; SDL_GPUSampler* sampler; Uint32 first, count; };
    static constexpr Uint32 MAX_HUD_VERTS = 4096;
    std::vector<HudDraw> hudDraws;
    SDL_GPUTexture* vignette = nullptr;
    SDL_GPUSampler* linearSampler = nullptr;

    void uploadHud(SDL_GPUDevice* dev, SDL_GPUCommandBuffer* cmd, const ResourceManager& res, const std::vector<Quad2D>& quads, const std::vector<TextItem>& text, float flash);

    void uploadSprites(SDL_GPUDevice* dev, SDL_GPUCommandBuffer* cmd, const Map& map, const ResourceManager& res, const std::vector<Sprite3D>& sprites, const Camera& cam);
    void uploadDecals(SDL_GPUDevice* dev, SDL_GPUCommandBuffer* cmd, const Map& map, const ResourceManager& res, const std::vector<Decal>& actorDecals, const Camera& cam, DirectionalLight light);

    bool init(SDL_GPUDevice* dev, SDL_Window* win);
    bool setMap(SDL_GPUDevice* dev, const Map& map, const ResourceManager& res, const DirectionalLight& light);
    void draw(SDL_GPUDevice* dev, SDL_GPUCommandBuffer* cmd, SDL_GPUTexture* screen, Uint32 w, Uint32 h, const Camera& cam);
    void destroy(SDL_GPUDevice* dev);
};
