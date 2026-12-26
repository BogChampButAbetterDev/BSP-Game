#pragma once
#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <string>
#include <vector>
#include "globals/globals.hpp"

struct TextItem 
{ 
    TTF_Text* text; 
    float x, y; 
    Uint32 color; 
}; 

struct GpuText
{
    TTF_TextEngine* engine = nullptr;
    TTF_Font* font = nullptr;
    TTF_Font* edgeFont = nullptr;
    TTF_Text *hp = nullptr, *hpEdge = nullptr, *over = nullptr, *overEdge = nullptr;

    bool init(SDL_GPUDevice* dev)
    {
        if (!TTF_Init()) return false;
        engine = TTF_CreateGPUTextEngine(dev);
        font = TTF_OpenFont("assets/fonts/CannedPixels.ttf", 64.0f);
        edgeFont = TTF_OpenFont("assets/fonts/CannedPixels.ttf", 64.0f);
        if (!engine || !font || !edgeFont) return false;
        TTF_SetFontOutline(edgeFont, 10);
        hp = TTF_CreateText(engine, font, "", 0);
        hpEdge = TTF_CreateText(engine, edgeFont, "", 0);
        over = TTF_CreateText(engine, font, "Game Over", 0);
        overEdge = TTF_CreateText(engine, edgeFont, "Game Over", 0);
        return hp && hpEdge && over && overEdge;
    }

    std::vector<TextItem> items(int health, bool dead)
    {
        std::string s = "HP: " + std::to_string(health);
        TTF_SetTextString(hp, s.c_str(), 0);

        std::vector<TextItem> out;
        auto outlined = [&](TTF_Text* t, float x, float y)
        {
            constexpr float R = 5.0f;   // outline thickness in pixels
            for (int dy = -1; dy <= 1; dy++)
                for (int dx = -1; dx <= 1; dx++)
                    if (dx || dy) out.push_back({ t, x + dx * R, y + dy * R, 0xFF000000 });
            out.push_back({ t, x, y, 0xFF0000FF });   // red, drawn last
        };

        int w = 0, h = 0;
        TTF_GetTextSize(hp, &w, &h);
        outlined(hp, 24.0f, DEF_WIN_HEIGHT - 24.0f - h);

        if (dead)
        {
            TTF_GetTextSize(over, &w, &h);
            outlined(over, (DEF_WIN_WIDTH - w) * 0.5f, (DEF_WIN_HEIGHT - h) * 0.5f);
        }
        return out;
    }

    void destroy()
    {
        for (TTF_Text* t : { hp, hpEdge, over, overEdge }) if (t) TTF_DestroyText(t);
        if (engine) TTF_DestroyGPUTextEngine(engine);
        if (font) TTF_CloseFont(font);
        if (edgeFont) TTF_CloseFont(edgeFont);
        TTF_Quit();
    }
};
