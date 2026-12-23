#pragma once
#include <iostream>
#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <vector>
#include <optional>

struct TextLabel
{
    TTF_Font* font = nullptr;
    SDL_Texture* tex = nullptr;
    SDL_Texture* outlineTex = nullptr;
    std::string text = "";

    float outlinePx = 0.0f;
    float size = 16.0f;

    bool hide = false;

    std::optional<SDL_FRect> src;
    std::optional<SDL_FRect> dst;

    SDL_Color color = {0, 0, 0, 0};
};

class TextRender
{   
public:
    TextRender() {}

    ~TextRender();

    bool init();
    bool setFont(const std::string& path, float pointSize, TextLabel& label);
    void setTexture(SDL_Renderer* ren, TextLabel& label);

    void addLabel(const TextLabel& label) { m_labels.push_back(label); }


    void render(SDL_Renderer* ren);

private:
    std::vector<TextLabel> m_labels;
};
