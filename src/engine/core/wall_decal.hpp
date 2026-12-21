#pragma once

#include "engine/math/vectors.hpp"
#include "engine/resource/anim_clip.hpp"

struct Decal
{
    int wall = -1;
    bool onBackside = false;
    float u = 0.0f;
    float v = 0.0f;

    int texId = -1;
    std::string texPath;

    Vector3 pos = {};

    float height = 0.0f;
    float width = 0.0f;

    float perPixelQuadSize = 0.0f; // width/height

    int clipId = -1;
    AnimPlayer anim;

    void play(int id)
    {
        if (id == clipId) return;
        clipId = id;
        anim.reset();
    }
};

inline Vector2 getDecalWorldSize(const Decal& dec, const AnimLibrary& anims)
{
    if (dec.clipId >= 0 && dec.perPixelQuadSize > 0.0f)
    {
        SDL_FRect r = dec.anim.rect(anims.get(dec.clipId));
        return { r.w * dec.perPixelQuadSize, r.h * dec.perPixelQuadSize };
    }
    return { dec.width, dec.height };
}
