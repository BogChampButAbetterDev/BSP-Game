#pragma once
#include <SDL3/SDL.h>
#include <unordered_map>
#include "engine/world/camera.hpp"
#include "engine/resource/resource_manager.hpp"
#include "renderer/map_mesh.hpp"

struct GpuWorld
{
    SDL_GPUGraphicsPipeline* pipeline = nullptr;
    SDL_GPUSampler* sampler = nullptr;
    SDL_GPUBuffer* vertices = nullptr;
    SDL_GPUTexture* depth = nullptr;
    Uint32 depthW = 0, depthH = 0;
    std::vector<Batch> batches;
    std::unordered_map<int, SDL_GPUTexture*> textures;

    SDL_GPUGraphicsPipeline* skyPipeline = nullptr;
    SDL_GPUSampler* skySampler = nullptr;
    SDL_GPUTexture* skyTex = nullptr;

    bool init(SDL_GPUDevice* dev, SDL_Window* win);
    bool setMap(SDL_GPUDevice* dev, const Map& map, const ResourceManager& res, const DirectionalLight& light);
    void draw(SDL_GPUDevice* dev, SDL_GPUCommandBuffer* cmd, SDL_GPUTexture* screen, Uint32 w, Uint32 h, const Camera& cam);
    void destroy(SDL_GPUDevice* dev);
};
