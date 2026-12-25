#include "text_renderer.hpp"

TextRender::~TextRender()
{
    for (const auto& label : m_labels)
    {
        TTF_CloseFont(label.font);
        SDL_DestroyTexture(label.tex);
        if (label.outlineTex) SDL_DestroyTexture(label.outlineTex);
    }
}

bool TextRender::init()
{
    if (!TTF_Init()) 
    {
        SDL_Log("TTF_Init failed: %s", SDL_GetError());
        return false;
    }

    return true;
}

bool TextRender::setFont(const std::string &path, float pointSize, TextLabel& label)
{
    label.font = TTF_OpenFont(path.c_str(), pointSize);
    if (!label.font)
    {
        SDL_Log("TTF_OpenFont failed: %s", SDL_GetError());
        return false;
    }

    return true;
}

void TextRender::setTexture(SDL_Renderer* ren, TextLabel& label)
{
    if (!ren || !label.font || label.text.empty()) return;

    if (label.tex) { SDL_DestroyTexture(label.tex); label.tex = nullptr; }
    if (label.outlineTex) { SDL_DestroyTexture(label.outlineTex); label.outlineTex = nullptr; }

    TTF_SetFontOutline(label.font, 0);
    if (SDL_Surface* fillSurf = TTF_RenderText_Blended(label.font, label.text.c_str(), 0, label.color))
    {
        label.tex = SDL_CreateTextureFromSurface(ren, fillSurf);
        SDL_DestroySurface(fillSurf);
    }

    if (label.outlinePx > 0)
    {
        TTF_SetFontOutline(label.font, label.outlinePx);
        SDL_Color outlineColor{0, 0, 0, static_cast<Uint8>(label.color.a ? label.color.a : 255)};
        if (SDL_Surface* outSurf = TTF_RenderText_Blended(label.font, label.text.c_str(), 0, outlineColor))
        {
            label.outlineTex = SDL_CreateTextureFromSurface(ren, outSurf);
            SDL_DestroySurface(outSurf);
        }
        TTF_SetFontOutline(label.font, 0);
    }
}

void TextRender::updateText(TextLabel &label, SDL_Renderer* ren)
{
    if (label.tex)
    {
        SDL_DestroyTexture(label.tex);
        label.tex = nullptr;
    }
    setTexture(ren, label);
}

void TextRender::clearLables()
{
    for (const auto& label : m_labels)
    {
        TTF_CloseFont(label.font);
        SDL_DestroyTexture(label.tex);
        SDL_DestroyTexture(label.outlineTex);
    }
    m_labels.clear();
}

void TextRender::render(SDL_Renderer *ren)
{
    for (const auto& label : m_labels)
    {
        if (label.font == nullptr || label.tex == nullptr) continue;
        if (label.hide) continue;
        
        const SDL_FRect* srcPtr = label.src ? &*label.src : nullptr;
        const SDL_FRect* dstPtr = label.dst ? &*label.dst : nullptr;

        if (label.outlineTex && dstPtr)
        {
            float pad = static_cast<float>(label.outlinePx);
            SDL_FRect outDst{dstPtr->x - pad, dstPtr->y - pad, dstPtr->w + pad * 2.0f, dstPtr->h + pad * 2.0f};
            SDL_RenderTexture(ren, label.outlineTex, nullptr, &outDst);
        }

        SDL_RenderTexture(ren, label.tex, srcPtr, dstPtr);
    }
}
