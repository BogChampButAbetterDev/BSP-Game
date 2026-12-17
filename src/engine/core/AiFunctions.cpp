#include "AiFunctions.hpp"
#include "engine/world/player.hpp"
#include "engine/core/raycast.hpp"
#include "engine/world/entity_manager.hpp"

#include "engine/core/AiConstants.hpp"

bool AiFunction::canSee(WorldContext &wrlCtx, float dist, float sightRange, const Entity& self, float eyeHeightFraction)
{
    if (dist > sightRange) return false;

    Vector3 selfEyePos = { self.pos.x, self.pos.y + self.height * eyeHeightFraction, self.pos.z };
    Vector3 targetPos = wrlCtx.player->getCam().getPos();
    Vector3 rayDir = (targetPos - selfEyePos).normalized();
    float len = (targetPos - selfEyePos).length();

    Ray ray{ len, rayDir, selfEyePos };
    RayHit hit = wrlCtx.rays->castRay(ray);
    return !hit;
}

void AiFunction::chasePlayer(WorldContext &wrlCtx, Entity& self, float speed, CollisionParams& col, float dt)
{
    Vector3 playerPos = wrlCtx.player->getCam().getPos();
    Vector2 selfPosXZ = { self.pos.x, self.pos.z };
    Vector2 dirToPlayer = (Vector2{ playerPos.x, playerPos.z } - selfPosXZ).normalized();
    Vector2 push = seperate(wrlCtx, self, AiConstants::SEPERATION_PADDING);
    Vector2 dir = (dirToPlayer + push * AiConstants::SEPERATION_STRENGTH).normalized();

    Vector2 nextWorld = wrlCtx.collision->move(selfPosXZ, dir * speed * dt, self.pos.y, col);
    self.pos.x = nextWorld.x;
    self.pos.z = nextWorld.y;

    // if the actor crosses into another sector, make sure y pos is updated to floor height
    if (const Sector* s = wrlCtx.collision->sectorAt(nextWorld))
        self.pos.y = s->floorAt(nextWorld);
}

Vector2 AiFunction::seperate(WorldContext &wrlCtx, Entity &self, float personalSpace)
{
    Vector2 pushDir{ 0.0f, 0.0f };

    wrlCtx.entities->forLivingEntities([&](const Entity& other)
    {
        if (other.id == self.id) return;

        Vector2 awayDir = {self.pos.x - other.pos.x, self.pos.z - other.pos.z };
        float dist = awayDir.length();
        float minDist = self.radius + other.radius + personalSpace;
        if (dist >= minDist) return;

        if (dist < AiConstants::ENTITY_OVERLAP_EPS)
            awayDir = AiFunction::getAwayDirection(self.id);
        
        float strength = (minDist - dist) / minDist;
        pushDir = pushDir + awayDir.normalized() * strength;
    });

    return pushDir;
}

Vector2 AiFunction::getAwayDirection(int id)
{
    return { (id % 2 == 0) ? 1.0f : -1.0f, 0.0f };
}
