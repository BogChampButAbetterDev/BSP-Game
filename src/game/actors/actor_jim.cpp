#include "actor_jim.hpp"
#include "engine/world/player.hpp"
#include "engine/world/entity_manager.hpp"
#include "engine/core/AiFunctions.hpp"
#include "globals/color.hpp"
#include "actor_fire_projectile.hpp"
#include "globals/factory_names.hpp"
#include "engine/core/AiConstants.hpp"

void Jim::init(ResourceManager &res)
{
    m_res = &res;

    self.sprite.texId = m_res->loadSpriteTexture("assets/people/wizard char.png");
    initAnimFrames();

    self.sprite.height = 4.0f * 24.0f / 32.0f;
    self.sprite.width = 2.0f;
    self.sprite.perPixelQuadSize = JIM_PER_PIXEL_SIZE;

    self.sprite.play(m_idleId);

    self.radius = 0.8f;
    self.height = self.sprite.height;
    self.health = 50.0f;

    m_col.height = self.height;
    m_col.radius = self.radius;
}

void Jim::initAnimFrames()
{
    m_idle.frameTime = 0.05f;
    m_idle.addFrame({19, 18, 24, 32});
    m_idleId = m_res->addClip(m_idle);

    m_fWalk.frameTime = 0.1f;
    m_fWalk.addFrame({19, 18, 24, 32});
    m_fWalk.addFrame({100, 17, 22, 32});
    m_fWalk.addFrame({181, 18, 20, 32});
    m_fWalk.addFrame({256, 18, 24, 32});
    m_fWalk.addFrame({336, 17, 22, 32});
    m_fWalk.addFrame({415, 18, 19, 32});
    m_fWalkId = m_res->addClip(m_fWalk);

    m_attack.frameTime = 0.1f;
    m_attack.loops = false;
    m_attack.addFrame({2547, 18, 36, 30});
    m_attack.addFrame({2626, 18, 33, 39});
    m_attack.addFrame({2704, 18, 34, 39});
    m_attack.addFrame({2778, 18, 29, 38});
    m_attackId = m_res->addClip(m_attack);
}

void Jim::update(float dt, WorldContext &worldCtx)
{
    Vector3 fromPlayer = worldCtx.player->getCam().getPos() - self.pos;
    float distance = Vector2{fromPlayer.x, fromPlayer.z}.length();

    bool sees = AiFunction::canSee(worldCtx, distance, SIGHT_RANGE, self, EYE_HEIGHT_FRACTION);
    bool inRange = sees && distance <= ATTACK_RANGE;
    bool midSwing = m_state == JimAiState::ATTACK && !self.sprite.anim.finished(m_attack);

    if (m_state == JimAiState::CHASE)
    {
        Vector3 dir = (worldCtx.player->getCam().getPos() - self.pos);
        dir.y = 0;
        dir = dir.normalized();

        Ray checkJump = { JUMP_RAY_LEN, dir, {self.pos.x, self.pos.y + CHEST_HEIGHT, self.pos.z}};
        RayHit hit = worldCtx.rays->castRay(checkJump);
        if (hit.type == HitType::WALL)
        {
            m_velY = JUMP_STRENGTH;
            m_grounded = false;
        }
    }

    if (!midSwing)
    {
        if (inRange) setAiState(JimAiState::ATTACK);
        else if (sees) setAiState(JimAiState::CHASE);
        else setAiState(JimAiState::IDLE);
    }
    else
    {
        if (self.sprite.anim.reachedFrame(SHOOT_FRAME) && m_pendingFireball)
        {
            ShootFireball(worldCtx);
            m_pendingFireball = false;
        }
    }

    if (m_attackTimer > 0.0f) m_attackTimer -= dt; 
    if (m_state == JimAiState::ATTACK && inRange) tryAttack(worldCtx);

    if (m_takeDamageTimer > 0.0f) m_takeDamageTimer -= dt;
    if (m_takeDamageTimer <= 0.0f)
    {
        self.sprite.renderTint = argb(0xFF, 0xFF, 0xFF, 0xFF);
        m_takeDamageTimer = 0.0f;
    } 

    runAiState(worldCtx, dt);

    Vector2 posXZ = { self.pos.x, self.pos.z };
    if (const Sector* s = worldCtx.collision->sectorAt(posXZ))
    {
        m_velY -=  AiConstants::GRAVITY * dt;
        self.pos.y += m_velY * dt;

        float floorY = s->floorAt(posXZ);
        m_grounded = self.pos.y <= floorY;
        if (m_grounded)
        {
            self.pos.y = floorY;
            m_velY = 0.0f;
        }
    }
}

void Jim::onDamage()
{
    if (m_takeDamageTimer > 0.0f) return;
    self.sprite.renderTint = argb(0xFF, 0xFF, 0x00, 0x00);
    m_takeDamageTimer = m_damageTime;
}

void Jim::tryAttack(WorldContext &wrl)
{
    if (m_attackTimer > 0.0f) return;
    m_attackTimer = ATTACK_COOLDOWN;

    self.sprite.anim.reset();
    self.sprite.play(m_attackId);
    m_pendingFireball = true;
}

void Jim::ShootFireball(WorldContext &ctx)
{
    Vector3 from = self.pos;
    from.y += self.height * CHEST_HEIGHT;

    Vector3 target = ctx.player->getCam().getPos();
    target.y -= 0.5; // 0.5 to aim below eyes. you should make this a constant

    Actor* a = ctx.entities->spawn(FIRE_PROJECTILE_FACTORY, *m_res, from);
    auto* fire = dynamic_cast<FireProjectile*>(a);
    if (!fire) return;

    fire->ownerId = self.id;
    fire->velocity = (target - from).normalized() * FIRE_SPEED;
}

void Jim::setAiState(JimAiState s)
{
    if (s == m_state) return;
    m_state = s;
    switch (s)
    {
        case JimAiState::IDLE: self.sprite.play(m_idleId); break;
        case JimAiState::CHASE: self.sprite.play(m_fWalkId); break;
        case JimAiState::ATTACK: break;
    }
}

void Jim::runAiState(WorldContext &wrl, float dt)
{
    switch (m_state)
    {
        case JimAiState::IDLE: break;
        case JimAiState::CHASE: AiFunction::chasePlayer(wrl, self, SPEED, m_col, dt); break;
        case JimAiState::ATTACK: break;
    }
}
