#pragma once
#include "engine/core/sprite3D.hpp"
#include "engine/core/wall_decal.hpp"
#include "engine/math/vectors.hpp"

enum class RenderKind { NONE, SPRITE, DECAL };

struct Entity
{
    RenderKind renderKind = RenderKind::SPRITE;

    Vector3 pos;

    float health = 0.0f;
    float radius = 0.0f;
    float height = 0.0f;

    Sprite3D sprite;
    Decal decal;

    bool solid = true; 

    bool alive = true;
    bool canTakeDamage = true;

    bool pendingRemove = false;

    int id;
};
