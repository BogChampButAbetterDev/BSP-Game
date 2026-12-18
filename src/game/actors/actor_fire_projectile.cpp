#include "actor_fire_projectile.hpp"

void FireProjectile::init(ResourceManager &res)
{
    m_res = &res;
    self.sprite.texId = m_res->loadSpriteTexture("assets/SpellVFX/Fires/Jumping_Small_Fireball_14x45.png");
    initAnimFrames();

    self.sprite.height = 4.0f * 12.0f / 20.0f;
    self.sprite.width = 2.0f;

    self.sprite.perPixelQuadSize = FIRE_PER_PIXEL_SIZE;

    self.sprite.play(m_activeId);
}

void FireProjectile::update(float dt, WorldContext &worldCtx)
{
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
