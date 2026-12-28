#include "actor_light_projectile.hpp"
#include "engine/world/entity_manager.hpp"
#include "engine/core/raycast.hpp"
#include "engine/world/player.hpp"

using namespace Light;

void LightProjectile::init(ResourceManager &res)
{
    m_res = &res;
    self.sprite.texId = m_res->loadSpriteTexture("assets/SpellVFX/ExplosionsAndDarts/SPRITESHEET_Files/SmallStar_64x64.png");
    m_explosionTexId = m_res->loadSpriteTexture("assets/SpellVFX/ExplosionsAndDarts/SPRITESHEET_Files/HolyExplosion_96x96.png");
    initAnimFrames();

    self.sprite.height = 2.0f * 98.0f / 96.0f;
    self.sprite.width = 2.0f;

    self.sprite.perPixelQuadSize = LIGHT_PER_PIXEL_SIZE;

    appliedDamage = LIGHT_DAMAGE_AMOUNT;

    self.solid = false;

    // offset anchor to center I suppose we can use a magic 0.5 here
    self.pos.y -= self.sprite.height * 0.5;

    self.sprite.play(m_activeId);
}

void LightProjectile::update(float dt, WorldContext &worldCtx)
{
    lifetime -= dt;
    if (lifetime <= 0.0f)
    {
        self.sprite.texId = m_explosionTexId;
        self.sprite.play(m_explodeId);
        self.pendingRemove = true;
        return;
    }

    if (self.sprite.clipId == m_explodeId)
    {
        if (self.sprite.anim.finished(m_res->getAnims().get(m_explodeId)))
            self.pendingRemove = true;
        return;
    }

    physicsUpdate(dt, worldCtx);

    m_damageTimer -= dt;
    if (m_damageTimer >= 0.0f)
        return;
    m_damageTimer = damageRateTime;
}

void LightProjectile::physicsUpdate(float dt, WorldContext &ctx)
{
    Vector3 direction = velocity.normalized();
    Vector3 step = velocity * dt;
    float stepLen = step.length();

    Ray ray = {stepLen, direction, self.pos};
    RayHit hit = ctx.rays->castRay(ray);

    if (hit)
    {
        self.pos = hit.point;

        if (hit.type == HitType::WALL)
            self.pos -= direction * EXPLOSION_WALL_OFFSET;

        explode(ctx);
        return;
    }

    Vector3 next = self.pos + step;
    if (touchingEntity(ctx, next))
    {
        self.pos = next;
        explode(ctx);
        return;
    }

    self.pos += step;
}

void LightProjectile::explode(WorldContext &ctx)
{
    const SDL_FRect currentFrame = self.sprite.anim.rect(m_res->getAnims().get(self.sprite.clipId));
    const float projHeight = currentFrame.h * self.sprite.perPixelQuadSize;
    
    const float projBottom = self.pos.y;
    const float projTop = self.pos.y + projHeight;

    if (ownerId != PLAYER_OWNED && (ctx.player->getCam().getPos() - self.pos).length() <= damageRadius)
        ctx.player->takeDamage(LIGHT_DAMAGE_AMOUNT);

    ctx.entities->forLivingEntities([&](const Entity &other)
    {
        if (!other.solid || other.id == ownerId || other.id == self.id) return;

        const float otherBottom = other.pos.y;
        const float otherTop = other.pos.y + other.height;

        // get the gap between the two vertical spans
        float distanceY = std::max(0.0f, std::max(otherBottom - projTop, projBottom - otherTop));

        float distanceX = other.pos.x - self.pos.x;
        float distanceZ = other.pos.z - self.pos.z;
        float reach = damageRadius + other.radius;

        if (distanceX * distanceX + distanceY * distanceY + distanceZ * distanceZ > reach * reach) return;

        ctx.entities->damage(other.id, appliedDamage); 
    });

    self.sprite.texId = m_explosionTexId;
    self.sprite.play(m_explodeId);
}

bool LightProjectile::touchingEntity(WorldContext &ctx, const Vector3 &pos)
{
    const SDL_FRect frame = self.sprite.anim.rect(m_res->getAnims().get(self.sprite.clipId));
    const float projBottom = pos.y;
    const float projTop = pos.y + frame.h * self.sprite.perPixelQuadSize;
    const float projRadius = 0.5f; // check closer radius for aplplying damage on direct hit

    bool touching = false;
    if (ownerId != PLAYER_OWNED)
    {
        Vector3 playerPos = ctx.player->getCam().getPos();
        float distX = playerPos.x - pos.x;
        float distZ = playerPos.z - pos.z;
        float rad = ctx.player->getColRad() + projRadius;
        bool overlapY = projBottom <= playerPos.y && projTop >= playerPos.y - ctx.player->getCam().getEyeHeight();
        if ((distX * distX + distZ * distZ <= rad * rad) && overlapY) 
        {
            return true;
        }
    }
    ctx.entities->forLivingEntities([&](const Entity &other)
    {
        if (touching) return;
        if (!other.solid || other.id == ownerId || other.id == self.id) return;

        float dx = other.pos.x - pos.x;
        float dz = other.pos.z - pos.z;
        float r = other.radius + projRadius;
        if (dx * dx + dz * dz > r * r) return;

        if (projTop < other.pos.y || projBottom > other.pos.y + other.height) return;
        touching = true;
    });

    return touching;
}

void LightProjectile::initAnimFrames()
{
    if (s_activeId < 0)
    {
        m_active.frameTime = 0.01f;
        m_active.addFrame({14, 14, 34, 35});
        m_active.addFrame({77, 17, 36, 28});
        m_active.addFrame({143, 18, 32, 29});
        m_active.addFrame({207, 16, 32, 32});
        m_active.addFrame({270, 18, 34, 27});
        m_active.addFrame({332, 17, 37, 30});
        m_active.addFrame({401, 15, 29, 33});
        m_active.addFrame({465, 15, 28, 34});
        m_active.addFrame({527, 14, 31, 36});
        m_active.addFrame({592, 20, 32, 25});
        m_active.addFrame({654, 18, 34, 27});
        m_active.addFrame({718, 18, 35, 27});
        m_active.addFrame({783, 18, 31, 29});
        m_active.addFrame({847, 16, 32, 32});
        m_active.addFrame({911, 17, 33, 30});
        m_active.addFrame({973, 16, 36, 32});
        m_active.addFrame({1042, 15, 28, 34});
        m_active.addFrame({1103, 13, 32, 36});
        m_active.addFrame({1166, 16, 34, 31});
        m_active.addFrame({1231, 17, 32, 31});
        m_active.addFrame({1293, 16, 35, 33});
        m_active.addFrame({1357, 18, 37, 26});
        m_active.addFrame({1424, 19, 31, 28});
        m_active.addFrame({1485, 16, 34, 32});
        m_active.addFrame({1550, 18, 34, 27});
        m_active.addFrame({1613, 20, 36, 24});
        m_active.addFrame({1678, 18, 36, 27});
        m_active.addFrame({1742, 16, 34, 30});
        m_active.addFrame({1804, 19, 38, 27});
        m_active.addFrame({1873, 17, 28, 31});
        m_active.addFrame({1936, 15, 30, 34});
        m_active.addFrame({1999, 14, 32, 36});
        m_active.addFrame({2062, 19, 35, 26});
        m_active.addFrame({2125, 18, 36, 28});
        m_active.addFrame({2191, 17, 32, 30});
        m_active.addFrame({2257, 16, 30, 32});
        m_active.addFrame({2319, 16, 33, 33});
        m_active.addFrame({2382, 17, 35, 30});
        m_active.addFrame({2445, 16, 37, 32});
        m_active.addFrame({2511, 15, 32, 34});
        m_active.addFrame({2574, 20, 34, 25});
        m_active.addFrame({2638, 19, 36, 26});
        m_active.addFrame({2703, 18, 33, 28});
        m_active.addFrame({2766, 16, 35, 32});
        m_active.addFrame({2830, 15, 34, 34});
        m_active.addFrame({2897, 15, 29, 35});
        m_active.addFrame({2959, 20, 32, 23});
        m_active.addFrame({3022, 20, 34, 24});
        m_active.addFrame({3086, 19, 36, 26});
        m_active.addFrame({3150, 17, 34, 29});
        m_active.addFrame({3213, 20, 39, 25});
        m_active.addFrame({3278, 19, 35, 26});
        m_active.addFrame({3345, 19, 28, 28});
        m_active.addFrame({3408, 18, 31, 30});
        m_active.addFrame({3469, 17, 35, 30});
        m_active.addFrame({3533, 17, 37, 31});
        m_active.addFrame({3600, 15, 30, 34});
        m_active.addFrame({3663, 17, 32, 30});
        m_active.addFrame({3726, 15, 34, 33});
        m_active.addFrame({3792, 14, 31, 35});
        s_activeId = m_res->addClip(m_active);

        m_explode.frameTime = 0.01f;
        m_explode.loops = false;
        m_explode.addFrame({25, 26, 47, 45});
        m_explode.addFrame({121, 25, 47, 46});
        m_explode.addFrame({217, 24, 47, 47});
        m_explode.addFrame({314, 25, 46, 46});
        m_explode.addFrame({409, 25, 47, 46});
        m_explode.addFrame({507, 25, 45, 46});
        m_explode.addFrame({601, 24, 48, 47});
        m_explode.addFrame({697, 23, 48, 49});
        m_explode.addFrame({791, 20, 51, 53});
        m_explode.addFrame({887, 21, 52, 53});
        m_explode.addFrame({981, 20, 55, 57});
        m_explode.addFrame({1075, 18, 59, 59});
        m_explode.addFrame({1171, 17, 60, 61});
        m_explode.addFrame({1265, 16, 63, 63});
        m_explode.addFrame({1359, 16, 66, 64});
        m_explode.addFrame({1456, 14, 66, 67});
        m_explode.addFrame({1456, 14, 66, 67});
        m_explode.addFrame({1551, 13, 69, 69});
        m_explode.addFrame({1644, 12, 73, 73});
        m_explode.addFrame({1740, 10, 74, 75});
        m_explode.addFrame({1835, 9, 76, 78});
        m_explode.addFrame({1928, 9, 81, 79});
        m_explode.addFrame({2023, 6, 83, 83});
        m_explode.addFrame({2118, 6, 86, 84});
        m_explode.addFrame({2212, 4, 88, 87});
        m_explode.addFrame({2306, 3, 91, 90});
        m_explode.addFrame({2404, 2, 91, 93});
        m_explode.addFrame({2497, 0, 94, 96});
        m_explode.addFrame({2590, 0, 98, 96});
        s_explodeId = m_res->addClip(m_explode);
    }

    m_activeId = s_activeId;
    m_explodeId = s_explodeId;
}
