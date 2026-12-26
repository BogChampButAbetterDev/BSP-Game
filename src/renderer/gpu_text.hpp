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

struct Label
{
    TTF_Font* font;
    TTF_Text* text;
    float ax, ay;  
    float ox, oy; 
    Uint32 color; 
    float outline;
    bool hide = false;
};

struct GpuText
{
    TTF_TextEngine* engine = nullptr;
    std::vector<Label> labels;

    bool init(SDL_GPUDevice* dev)
    {
        if (!TTF_Init()) return false;
        engine = TTF_CreateGPUTextEngine(dev);
        return engine != nullptr;
    }

    int add(const std::string& str, float size, float ax, float ay, float ox, float oy, Uint32 color = 0xFF0000FF, float outline = 5.0f)
    {
        TTF_Font* font = TTF_OpenFont("assets/fonts/CannedPixels.ttf", size);
        if (!font) return -1;
        TTF_Text* text = TTF_CreateText(engine, font, str.c_str(), 0);
        if (!text) { TTF_CloseFont(font); return -1; }
        labels.push_back({ font, text, ax, ay, ox, oy, color, outline });
        return int(labels.size()) - 1;
    }

    Label& get(int id) { return labels.at(id); }
    void setText(int id, const std::string& s) { TTF_SetTextString(get(id).text, s.c_str(), 0); }

    std::vector<TextItem> items()
    {
        std::vector<TextItem> out;
        for (const Label& l : labels)
        {
            if (l.hide) continue;
            int w = 0, h = 0;
            TTF_GetTextSize(l.text, &w, &h);
            float x = (DEF_WIN_WIDTH - w) * l.ax + l.ox;
            float y = (DEF_WIN_HEIGHT - h) * l.ay + l.oy;

            if (l.outline > 0)
                for (int dy = -1; dy <= 1; dy++)
                    for (int dx = -1; dx <= 1; dx++)
                        if (dx || dy) out.push_back({ l.text, x + dx * l.outline, y + dy * l.outline, 0xFF000000 });
            out.push_back({ l.text, x, y, l.color });
        }
        return out;
    }

    void destroy()
    {
        for (Label& l : labels) { TTF_DestroyText(l.text); TTF_CloseFont(l.font); }
        labels.clear();
        if (engine) TTF_DestroyGPUTextEngine(engine);
        TTF_Quit();
    }
};
