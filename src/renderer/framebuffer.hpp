#pragma once
#include <iostream>
#include <SDL3/SDL.h>
#include <vector>

#include "engine/world/camera.hpp"

#include "globals/globals.hpp"
#include "globals/color.hpp"

constexpr float CLIP_NEAR = 1e-5f;

struct Framebuffer
{   
    SDL_Texture* tex = nullptr;

    std::vector<uint32_t> pixels;
    std::vector<uint8_t> covered;
    std::vector<int16_t> sectorAt;
    std::vector<float> depth;

    int camSector = -1;
    int drawSector = -1;

    Camera* activeCamera = nullptr;

    uint32_t current_color = rgb(0x00, 0x00, 0x00);

    Framebuffer() {}

    bool sectorMatches(int i) const
    {
        if (drawSector < 0) return true;
        int s = sectorAt[i];
        if (s < 0) s = camSector;
        return s == drawSector;
    }

    void create(SDL_Renderer* ren)
    {
        tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, DEF_WIN_WIDTH, DEF_WIN_HEIGHT);
        SDL_SetTextureScaleMode(tex, SDL_SCALEMODE_NEAREST);
        pixels.resize(DEF_WIN_WIDTH * DEF_WIN_HEIGHT);
        covered.resize(DEF_WIN_WIDTH * DEF_WIN_HEIGHT);
        sectorAt.resize(DEF_WIN_WIDTH * DEF_WIN_HEIGHT);
        depth.resize(DEF_WIN_WIDTH * DEF_WIN_HEIGHT);
    }

    void setActiveCamera(Camera* cam)
    {
        activeCamera = cam;
    }

    void clear(uint32_t color)
    {
        std::fill(pixels.begin(), pixels.end(), color);
        std::fill(covered.begin(), covered.end(), 0);
        std::fill(sectorAt.begin(), sectorAt.end(), (int16_t)-1);
        std::fill(depth.begin(), depth.end(), 0.0f);
    }

    void setDrawColor(uint32_t color)
    {
        current_color = color;
    }

    bool isCovered(int x, int y) const 
    {
        return covered[y * DEF_WIN_WIDTH + x] != 0;
    }

    void plotFree(int x, int y, uint32_t color)
    {
        int i = y * DEF_WIN_WIDTH + x;
        pixels[i] = color;
        covered[i] = 1;
    }

    void setPixel(int x, int y)
    {
        if (x < 0 || x >= DEF_WIN_WIDTH || y < 0 || y >= DEF_WIN_HEIGHT)
        {
            return;
        }

        pixels[y * DEF_WIN_WIDTH + x] = current_color;
    }

    void setPixelColor(int x, int y, uint32_t color)
    {
        if (x < 0 || x >= DEF_WIN_WIDTH || y < 0 || y >= DEF_WIN_HEIGHT)
        {
            return;
        }

        pixels[y * DEF_WIN_WIDTH + x] = color;
    }

    void present(SDL_Renderer* ren)
    {
        SDL_UpdateTexture(tex, nullptr, pixels.data(), DEF_WIN_WIDTH * sizeof(uint32_t));
        SDL_RenderTexture(ren, tex, nullptr, nullptr);
    }
};
