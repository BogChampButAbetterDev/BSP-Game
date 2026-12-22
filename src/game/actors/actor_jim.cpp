#include "actor_jim.hpp"
#include "engine/world/player.hpp"
#include "engine/core/AiFunctions.hpp"
#include "globals/color.hpp"

void Jim::init(ResourceManager &res)
{
    m_res = &res;

    self.sprite.texId = m_res->loadSpriteTexture("assets/people/wizard char walk.png");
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
}

void Jim::update(float dt, WorldContext &worldCtx)
{
    Vector3 fromPlayer = worldCtx.player->getCam().getPos() - self.pos;
    float distance = Vector2{fromPlayer.x, fromPlayer.z}.length();

    if (AiFunction::canSee(worldCtx, distance, SIGHT_RANGE, self, EYE_HEIGHT_FRACTION))
    {
        setAiState(JimAiState::CHASE);
        if (distance <= ATTACK_RANGE)
            setAiState(JimAiState::ATTACK);
    }
    else setAiState(JimAiState::IDLE);

    if (m_state == JimAiState::ATTACK) m_attackTimer += dt;

    if (m_takeDamageTimer > 0.0f) m_takeDamageTimer -= dt;
    if (m_takeDamageTimer <= 0.0f)
    {
        self.sprite.renderTint = argb(0xFF, 0xFF, 0xFF, 0xFF);
        m_takeDamageTimer = 0.0f;
    }

    runAiState(worldCtx, dt);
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
    wrl.player->takeDamage(DAMAGE_AMOUNT);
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
        case JimAiState::ATTACK: tryAttack(wrl); break;
    }
}
