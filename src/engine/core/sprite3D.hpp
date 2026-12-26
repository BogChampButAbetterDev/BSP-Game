#pragma once
#include "engine/resource/anim_clip.hpp"
#include "engine/math/vectors.hpp"
#include "engine/resource/resource_manager.hpp"
#include "mapLoader.hpp"

constexpr float CLIP_NEAR = 1e-5f;

struct Sprite3D
{
    int texId = -1;
    Vector3 pos = {};

    float height = 0.0f;
    float width = 0.0f;

    float perPixelQuadSize = 0.0f; // width/height

    int clipId = -1;
    AnimPlayer anim;

    uint32_t renderTint = 0xFFFFFFFF;

    void play(int id)
    {
        if (id == clipId) return;
        clipId = id;
        anim.reset();
    }
};

inline void updateSprites(std::vector<Sprite3D>& sprites, const AnimLibrary& lib ,float dt)
{
    for (Sprite3D& s : sprites)
    {
        if (s.clipId >= 0) s.anim.update(lib.get(s.clipId), dt);
    }
}
