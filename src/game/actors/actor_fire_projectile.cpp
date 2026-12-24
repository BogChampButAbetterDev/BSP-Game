#include "actor_fire_projectile.hpp"
#include "engine/world/entity_manager.hpp"
#include "engine/core/raycast.hpp"
#include "engine/world/player.hpp"

void FireProjectile::init(ResourceManager &res)
{
    m_res = &res;
    self.sprite.texId = m_res->loadSpriteTexture("assets/SpellVFX/Fires/Jumping_Small_Fireball_14x45.png");
    m_explosionTexId = m_res->loadSpriteTexture("assets/SpellVFX/ExplosionsAndDarts/SPRITESHEET_Files/FireBurst_64x64.png");
    initAnimFrames();

    self.sprite.height = 4.0f * 12.0f / 20.0f;
    self.sprite.width = 2.0f;

    self.sprite.perPixelQuadSize = FIRE_PER_PIXEL_SIZE;

    self.solid = false;

    // offset anchor to center I suppose we can use a magic 0.5 here
    self.pos.y -= self.sprite.height * 0.5;

    self.sprite.play(m_activeId);
}

void FireProjectile::update(float dt, WorldContext &worldCtx)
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

void FireProjectile::physicsUpdate(float dt, WorldContext &ctx)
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

void FireProjectile::explode(WorldContext &ctx)
{
    const SDL_FRect currentFrame = self.sprite.anim.rect(m_res->getAnims().get(self.sprite.clipId));
    const float projHeight = currentFrame.h * self.sprite.perPixelQuadSize;
    
    const float projBottom = self.pos.y;
    const float projTop = self.pos.y + projHeight;

    if (ownerId != PLAYER_OWNED && (ctx.player->getCam().getPos() - self.pos).length() <= damageRadius)
        ctx.player->takeDamage(FIRE_DAMAGE_AMOUNT);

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

        ctx.entities->damage(other.id, FIRE_DAMAGE_AMOUNT); 
    });

    self.sprite.texId = m_explosionTexId;
    self.sprite.play(m_explodeId);
}

bool FireProjectile::touchingEntity(WorldContext &ctx, const Vector3 &pos)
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
        //if (other.renderKind == RenderKind::DECAL)

        float dx = other.pos.x - pos.x;
        float dz = other.pos.z - pos.z;
        float r = other.radius + projRadius;
        if (dx * dx + dz * dz > r * r) return;

        if (projTop < other.pos.y || projBottom > other.pos.y + other.height) return;
        touching = true;
    });

    return touching;
}

void FireProjectile::initAnimFrames()
{
    if (s_activeId < 0)
    {
        m_active.frameTime = 0.04f;
        m_active.loops = false;
        m_active.addFrame({1, 204, 12, 20});
        m_active.addFrame({15, 204, 12, 20});
        m_active.addFrame({29, 204, 12, 20});
        m_active.addFrame({43, 203, 12, 21});
        m_active.addFrame({57, 201, 12, 23});
        m_active.addFrame({71, 199, 12, 26});
        m_active.addFrame({84, 198, 13, 27});
        m_active.addFrame({98, 195, 14, 30});
        m_active.addFrame({111, 194, 14, 30});
        m_active.addFrame({126, 192, 13, 33});
        s_activeId = m_res->addClip(m_active);

        m_explode.frameTime = 0.01f;
        m_explode.loops = false;
        m_explode.addFrame({20, 43, 22, 20});
        m_explode.addFrame({84, 40, 23, 22});
        m_explode.addFrame({148, 38, 22, 22});
        m_explode.addFrame({212, 36, 22, 22});
        m_explode.addFrame({276, 36, 24, 21});
        m_explode.addFrame({339, 34, 25, 22});
        m_explode.addFrame({403, 32, 25, 22});
        m_explode.addFrame({467, 31, 25, 22});
        m_explode.addFrame({532, 28, 25, 24});
        m_explode.addFrame({595, 27, 26, 23});
        m_explode.addFrame({659, 25, 26, 24});
        m_explode.addFrame({723, 24, 26, 24});
        m_explode.addFrame({786, 22, 28, 25});
        m_explode.addFrame({850, 20, 27, 24});
        m_explode.addFrame({915, 19, 27, 25});
        m_explode.addFrame({978, 17, 28, 26});
        m_explode.addFrame({1042, 16, 29, 26});
        m_explode.addFrame({1106, 13, 29, 28});
        m_explode.addFrame({1169, 13, 30, 26});
        m_explode.addFrame({1233, 11, 30, 27});
        m_explode.addFrame({1297, 10, 30, 27});
        m_explode.addFrame({1361, 8, 31, 28});
        m_explode.addFrame({1425, 6, 31, 29});
        m_explode.addFrame({1489, 5, 31, 29});
        m_explode.addFrame({1553, 4, 31, 29});
        m_explode.addFrame({1615, 2, 33, 30});
        m_explode.addFrame({1681, 1, 32, 30});
        m_explode.addFrame({1744, 3, 33, 24});
        m_explode.addFrame({1809, 4, 28, 23});
        s_explodeId = m_res->addClip(m_explode);
    }

    m_activeId = s_activeId;
    m_explodeId = s_explodeId;
}
