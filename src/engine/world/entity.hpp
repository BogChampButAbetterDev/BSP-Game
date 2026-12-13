#pragma once
#include "engine/core/sprite3D.hpp"
#include "engine/math/vectors.hpp"

struct Entity
{
    Vector3 pos;
    float health = 0.0f;
    float radius = 0.0f;
    float height = 0.0f;
    Sprite3D sprite;
    bool alive = true;

    bool pendingRemove = false;

    int id;
};
