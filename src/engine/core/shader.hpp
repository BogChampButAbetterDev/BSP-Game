#pragma once
#include <SDL3/SDL.h>

namespace Shader
{
    SDL_GPUShader* loadShader(SDL_GPUDevice* device, const char* path, SDL_GPUShaderStage stage, Uint32 uniformBuffers = 0, Uint32 numSamplers = 0);
};
