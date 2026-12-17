#pragma once
#include "engine/world/world.hpp"
#include "engine/math/vectors.hpp"
#include "engine/world/entity.hpp"
#include "collision.hpp"

namespace AiFunction
{
    bool canSee(WorldContext& wrlCtx, float dist, float sightRange, const Entity& self, float eyeHeightFraction);
    void chasePlayer(WorldContext& wrlCtx, Entity& self, float speed, CollisionParams& col, float dt);
    Vector2 seperate(WorldContext& wrlCtx, Entity& self, float personalSpace);

    // calculate direction to move away from other entity
    Vector2 getAwayDirection(int id);
}
