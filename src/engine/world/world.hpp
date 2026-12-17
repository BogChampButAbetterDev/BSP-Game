#pragma once

struct Map;
class  CollisionWorld;
class  RayWorld;
class  EntityManager;
class  Player;

struct WorldContext
{
    const Map* map = nullptr;
    CollisionWorld* collision = nullptr;
    RayWorld* rays = nullptr;
    EntityManager* entities = nullptr;
    Player* player = nullptr;
};
