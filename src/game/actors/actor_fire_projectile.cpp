#include "actor_fire_projectile.hpp"
#include "engine/world/player.hpp"
#include "engine/world/entity_manager.hpp"

void FireProjectile::init(ResourceManager &res)
{
    m_res = &res;
    self.sprite.texId = m_res->loadSpriteTexture("assets/SpellVFX/Fires/Jumping_Small_Fireball_14x45.png");
    initAnimFrames();

    self.sprite.height = 4.0f * 12.0f / 20.0f;
    self.sprite.width = 2.0f;

    self.sprite.perPixelQuadSize = FIRE_PER_PIXEL_SIZE;

    // offset anchor to center I suppose we can use a magic 0.5 here
    self.pos.y -= self.sprite.height * 0.5;

    self.sprite.play(m_activeId);
}

void FireProjectile::update(float dt, WorldContext &worldCtx)
{
    lifetime -= dt;
    if (lifetime <= 0.0f) 
    {
        self.pendingRemove = true;
        return;
    }

    physicsUpdate(dt, worldCtx);

    m_damageTimer -= dt;
    if (m_damageTimer >= 0.0f) return;
    m_damageTimer = damageRateTime;

    worldCtx.entities->forLivingEntities([&](const Entity& other)
    {
        if (other.id == ownerId || other.id == self.id) return;

        float distanceX = other.pos.x - self.pos.x;
        float distanceZ = other.pos.z - self.pos.z;
        float reach = damageRadius + other.radius;
        if (distanceX * distanceX + distanceZ * distanceZ > reach * reach) return;

        worldCtx.entities->damage(other.id, FIRE_DAMAGE_AMOUNT);
    });
}

void FireProjectile::physicsUpdate(float dt, WorldContext &ctx)
{
    Camera cam = ctx.player->getCam();
    direction.x = cam.getCosYaw() * cam.getCosPitch();
    direction.y = cam.getSinPitch();
    direction.z = cam.getSinYaw() * cam.getCosPitch();

    self.pos.x += direction.x * FIRE_SPEED * dt;
    self.pos.y += direction.y * FIRE_SPEED * dt;
    self.pos.z += direction.z * FIRE_SPEED * dt;
}

void FireProjectile::initAnimFrames()
{
    m_active.frameTime = 0.04f;
    m_active.addFrame({ 1, 204, 12, 20 });
    m_active.addFrame({ 15, 204, 12, 20 });
    m_active.addFrame({ 29, 204, 12, 20 });
    m_active.addFrame({ 43, 203, 12, 21 });
    m_active.addFrame({ 57, 201, 12, 23 });
    m_active.addFrame({ 71, 199, 12, 26 });
    m_active.addFrame({ 84, 198, 13, 27 });
    m_active.addFrame({ 98, 195, 14, 30 });
    m_active.addFrame({ 111, 194, 14, 30 });
    m_active.addFrame({ 126, 192, 13, 33 });
    m_activeId = m_res->addClip(m_active);
}
