#pragma once
#include <SDL3/SDL.h>
#include "engine/world/camera.hpp"
#include "engine/world/map.hpp"
#include "engine/world/lighting.hpp"

struct GpuWorld
{
    SDL_GPUGraphicsPipeline* pipeline = nullptr;
    SDL_GPUBuffer* vertices = nullptr;
    SDL_GPUTexture* depth = nullptr;
    Uint32 depthW = 0, depthH = 0;
    Uint32 vertCount = 0;
    
    bool setMap(SDL_GPUDevice* dev, const Map& map, const DirectionalLight& light);

    bool init(SDL_GPUDevice* dev, SDL_Window* win);
    void draw(SDL_GPUDevice* dev, SDL_GPUCommandBuffer* cmd, SDL_GPUTexture* screen, Uint32 w, Uint32 h, const Camera& cam);
    void destroy(SDL_GPUDevice* dev);
};
