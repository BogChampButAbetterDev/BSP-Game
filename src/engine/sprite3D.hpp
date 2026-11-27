#pragma once

#include "anim_clip.hpp"
#include "math/vectors.hpp"

struct Sprite3D
{
    int texId = -1;
    Vector3 pos = {};

    float height = 0.0f;
    float width = 0.0f;

    int clipId = -1;
    AnimPlayer anim;

    void play(int id)
    {
        if (id == clipId) return;
        clipId = id;
        anim.reset();
    }
};
