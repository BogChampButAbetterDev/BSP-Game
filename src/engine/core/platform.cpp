#include "platform.hpp"
#include <iostream>

#include "globals/globals.hpp"
#include "globals/build_info.hpp"

namespace Platform
{
    bool init()
    {
        if (!SDL_Init(SDL_INIT_VIDEO))
        {
            std::cerr << "SDL initialization failed: " << SDL_GetError() << '\n';
            return false;
        }
        return true;
    }

    SDL_Window *create_window(int width, int height)
    {
        int flag = 0;
        if constexpr (IS_DEMO || IS_RELEASE) flag = SDL_WINDOW_FULLSCREEN;

        SDL_Window *window = SDL_CreateWindow("BSP Renderer", width, height, flag);
        if (!window)
        {
            std::cerr << "Window creation failed: " << SDL_GetError() << '\n';
        }

        SDL_SetWindowRelativeMouseMode(window, true);
        return window;
    }

    SDL_GPUDevice *create_gpu_device(SDL_Window *window)
    {
        SDL_GPUDevice* device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL | SDL_GPU_SHADERFORMAT_MSL, IS_DEBUG, nullptr);
        if (!device) 
        {
            LOG("GPU device creation failure" << SDL_GetError());
            return nullptr;
        }

        if (!SDL_ClaimWindowForGPUDevice(device, window))
        {
            LOG("Failed to claim GPU Window" << SDL_GetError());
            SDL_DestroyGPUDevice(device);
            return nullptr;
        }

        return device;
    }

    void destroy_gpu_device(SDL_GPUDevice *device, SDL_Window *window)
    {
        if (!device) return;
        SDL_ReleaseWindowFromGPUDevice(device, window);
        SDL_DestroyGPUDevice(device);
    }

    void destroy_window(SDL_Window *window)
    {
        if (window)
        {
            SDL_DestroyWindow(window);
        }
    }
    
    void shutdown() { SDL_Quit(); }
}
