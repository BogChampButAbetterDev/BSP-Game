#pragma once

#include <SDL3/SDL.h>

namespace Platform
{
    bool init();

    SDL_Window* create_window(int width, int height);
    void destroy_window(SDL_Window* window);

    SDL_GPUDevice* create_gpu_device(SDL_Window* window);
    void destroy_gpu_device(SDL_GPUDevice* device, SDL_Window* window);

    void shutdown();
}
