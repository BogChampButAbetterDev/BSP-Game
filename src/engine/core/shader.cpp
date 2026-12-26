#include "shader.hpp"

SDL_GPUShader *Shader::loadShader(SDL_GPUDevice *device, const char *path, SDL_GPUShaderStage stage,  Uint32 uniformBuffers, Uint32 numSamplers)
{
    size_t size = 0;
    void* code = SDL_LoadFile(path, &size);
    if (!code) return nullptr;

    SDL_GPUShaderCreateInfo info{};
    info.code       = static_cast<const Uint8*>(code);
    info.code_size  = size;
    info.entrypoint = "main";
    info.format = SDL_GPU_SHADERFORMAT_DXBC;
    info.num_uniform_buffers = uniformBuffers;
    info.num_samplers = numSamplers;
    info.stage      = stage;

    SDL_GPUShader* shader = SDL_CreateGPUShader(device, &info);
    SDL_free(code);
    return shader;
}
