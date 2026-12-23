#pragma once
#include "engine/world/player.hpp"
#include "engine/world/world.hpp"
#include "engine/world/player.hpp"
#include "raycast.hpp"
#include "collision.hpp"
#include "engine/world/map.hpp"
#include "engine/world/entity_manager.hpp"

struct Scene
{
    EntityManager entities;
    WorldContext worldCtx;
    CollisionWorld world;
    RayWorld rayWorld;
    Player player;

    Map map;
};
