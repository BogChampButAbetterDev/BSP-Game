#include "player.hpp"
#include "engine/resource/resource_manager.hpp"
#include "engine/world/entity_manager.hpp"
#include "globals/factory_names.hpp"
#include "game/actors/actor_fire_projectile.hpp"
#include "game/actors/actor_light_projectile.hpp"
#include "game/actors/actor_spell_charge.hpp"

#include "engine/math/geometry.hpp"

static constexpr float GRAVITY              = 25.0f;
static constexpr float STEP_UP_SPEED        = 15.0f;
static constexpr float JUMP_STRENGTH        = 8.0f;
static constexpr float GROUND_ACCEL_RATE    = 60.0f;
static constexpr float GROUND_DECEL_RATE    = 90.0f;
static constexpr float AIR_ACCEL_RATE       = 8.0f;
static constexpr float AIR_DECEL_RATE       = 1.0f;

inline constexpr SDL_FRect HAND_IDLE_FRAME = { 48, 2, 45, 36 };
inline constexpr SDL_FRect CROSSHAIR_FRAME = { 0, 0, 32, 32 };

inline constexpr float HAND_RENDER_SCALE        = 8.5f;
inline constexpr float CROSSHAIR_RENDER_SCALE   = 1.0f;

inline constexpr float HAND_OVERHANG_RIGHT  = 32.5f;
inline constexpr float HAND_OVERHANG_BOTTOM = 1.0f;

inline constexpr float GMOV_TEXT_SIZE = 64.0f;
inline constexpr float GMOV_MARGIN    = 24.0f;

inline constexpr float GMOV_ANCHOR_X = GMOV_MARGIN;
inline constexpr float GMOV_ANCHOR_Y = DEF_WIN_HEIGHT - GMOV_MARGIN - GMOV_TEXT_SIZE;

inline constexpr float HAND_ANCHOR_X = DEF_WIN_WIDTH  + HAND_OVERHANG_RIGHT;
inline constexpr float HAND_ANCHOR_Y = DEF_WIN_HEIGHT + HAND_OVERHANG_BOTTOM;

inline constexpr float CROSSHAIR_ANCHOR_X = HALF_WID - ((CROSSHAIR_FRAME.w * CROSSHAIR_RENDER_SCALE) * 0.5);
inline constexpr float CROSSHAIR_ANCHOR_Y = HALF_HT  - ((CROSSHAIR_FRAME.h * CROSSHAIR_RENDER_SCALE) * 0.5);

static constexpr float TRACE_MAX_DIST = 100.0f;

Player::Player(Vector3 pos,DebugTraceBuffer& traceBuf, EntityManager* eMan, ResourceManager* res, int hudId)
{
    m_cam = std::make_unique<Camera>(pos);
    m_debugTraces = &traceBuf;

    m_res = res;
    m_eMan = eMan;

    initAnims();

    m_health = m_currentMaxHealth;
    m_healthHUDId = hudId;
}

void Player::snapToFloor()
{
    if (!m_world) return;
    if (const Sector* s = m_world->sectorAt({m_cam->m_pos.x, m_cam->m_pos.z}))
    {
        m_feetY = s->floorAt({m_cam->m_pos.x, m_cam->m_pos.z});
        m_velY = 0.0f;
        m_grounded = true;
        m_cam->m_pos.y = m_feetY + m_cam->getEyeHeight();
    }
}

void Player::takeDamage(float amount)
{
    if (m_dead) return;
    m_damageFlashTimer = 1.0f;

    float newHealth = m_health - amount;
    if (newHealth <= 0.0f)
    {
        m_dead = true;
    }
    m_health = newHealth;
}

void Player::fireTrace()
{
    if (!m_rayWorld) return;

    Ray ray { TRACE_MAX_DIST, m_cam->getLookDir(), m_cam->getPos() };
    RayHit best = m_rayWorld->castRay(ray);

    float limit = best ? (best.point - ray.origin).length() : TRACE_MAX_DIST;

    EntityRayHit entity = m_eMan->raycast(ray, limit);
    if (entity.id >= 0)
    {
        //m_eMan->damage(entity.id, 10.0f);

        best.type = HitType::ENTITY;
        best.point = ray.origin + ray.dir * entity.t;
    }
    else if (best.type == HitType::WALL && best.wall >= 0)
    {
        DecalRayHit decal = m_eMan->raycastDecal(ray, best, *m_eMan->walls, *m_eMan->anims);
        if (decal.id >= 0)
        {
            m_eMan->interact(decal.id);
        }  
        else
        {
            const Wall& w = (*m_eMan->walls)[best.wall];
            for (int s : { w.frontSect, w.backSect })
            {
                auto it = m_eMan->doorBySector.find(s);
                if (it != m_eMan->doorBySector.end())
                    m_eMan->interact(it->second);
            }
        }
    }

    if (m_debugTraces)
        m_debugTraces->add(makeTrace(ray, best));
}

void Player::updateVertical(float delta)
{
    if (!m_world) return;
    Vector2 posXZ{m_cam->m_pos.x, m_cam->m_pos.z};
    const Sector* s = m_world->sectorAt(posXZ);
    if (!s) return;

    float fl = s->floorAt(posXZ), cl = s->ceilAt(posXZ);
    float prevFeetY = m_feetY;
    bool wasGrounded = m_grounded;

    m_velY -= GRAVITY * delta;
    m_feetY += m_velY * delta;

    if (wasGrounded && m_velY <= 0.0f && m_feetY > fl && m_feetY - fl < m_col.stepHeight)
    {
        m_feetY = fl;
        m_velY = 0.0f;
    }

    if (m_feetY + m_col.height > cl)
    {
        m_feetY = cl - m_col.height;
        if (m_velY > 0.0f) m_velY = 0.0f;
    }

    if (m_feetY < fl)
    {
        if (prevFeetY >= fl - 0.01f) m_feetY = fl;
        else m_feetY = std::min(fl, prevFeetY + STEP_UP_SPEED * delta);
        m_velY = 0.0f;
    }

    m_grounded = m_feetY <= fl + 0.01f;
    m_cam->m_pos.y = m_feetY + m_cam->getEyeHeight();
}

void Player::update(float delta)
{
    m_cam->m_direction = {0, 0, 0};

    if (m_cam->in.w)      { m_cam->m_direction.z = 1; }
    if (m_cam->in.s)      { m_cam->m_direction.z = -1; }
    if (m_cam->in.a)      { m_cam->m_direction.x = -1; }
    if (m_cam->in.d)      { m_cam->m_direction.x = 1; }
    if (m_cam->in.arL)    { m_cam->m_yaw -= m_cam->m_rotSpeed * delta; }
    if (m_cam->in.arR)    { m_cam->m_yaw += m_cam->m_rotSpeed * delta; }
    if (m_cam->in.arUp)   { m_cam->m_pitch -= m_cam->m_rotSpeed * delta; }
    if (m_cam->in.arDown) { m_cam->m_pitch += m_cam->m_rotSpeed * delta; }

    m_cam->m_yaw += m_cam->in.m_RX * MOUSE_SENSITIVITY;
    m_cam->m_pitch += m_cam->in.m_RY * MOUSE_SENSITIVITY;

    m_cam->m_pitch = std::clamp(m_cam->m_pitch, -89.0f, 89.0f);

    m_cam->in.m_RX = 0.0f;
    m_cam->in.m_RY = 0.0f;

    m_cam->m_direction = m_cam->m_direction.normalized();

    Vector3 desired = m_cam->computeMove(1.0f);
    Vector2 target = { desired.x, desired.z };

    bool hasInput = target.len_squared() > 1e-6f;
    float rate = m_grounded ? (hasInput ? GROUND_ACCEL_RATE : GROUND_DECEL_RATE) : (hasInput ? AIR_ACCEL_RATE : AIR_DECEL_RATE);

    m_vel = approach(m_vel, target, rate * delta);

    m_damageFlashTimer = std::max(0.0f, m_damageFlashTimer - delta * 2.0f); 

    if (m_world)
    {
        Vector2 prev{ m_cam->m_pos.x, m_cam->m_pos.z };
        Vector2 p = m_world->move(prev, m_vel * delta, m_feetY, m_col);
        m_cam->m_pos.x = p.x;
        m_cam->m_pos.z = p.y;
        if (delta > 0.0f)
            m_vel = (p - prev) / delta;

        bool jumpPressed = m_cam->in.space && !m_prevJump;
        m_prevJump = m_cam->in.space;
        if (jumpPressed && m_grounded) 
        {
            m_velY = JUMP_STRENGTH; 
            m_grounded = false;
        }

        updateVertical(delta);
    }
    else
    {
        m_cam->m_pos.x += m_vel.x * delta;
        m_cam->m_pos.z += m_vel.y * delta;
    }

    updateCast(m_castL, m_cam->in.lmb, 1.0f, SpellType::LIGHT, delta);
    updateCast(m_castR, m_cam->in.rmb, -1.0f, SpellType::FIREBALL, delta);

    if (m_statLeft == AnimState::SPELL_BASIC_LEFT && currAnimLeft().isFinished())
    {
        m_statLeft = AnimState::HAND_IDLE_LEFT;
        l_handIdle.reset();
    }
    if (m_statRight == AnimState::SPELL_BASIC_RIGHT && currAnimRight().isFinished())
    {
        m_statRight = AnimState::HAND_IDLE_RIGHT;
        r_handIdle.reset();
    }

    currAnimLeft().update(delta);
    currAnimRight().update(delta);
}

std::vector<Quad2D> Player::getQuads()
{
    const float leftX = HAND_IDLE_FRAME.w * HAND_RENDER_SCALE - HAND_OVERHANG_RIGHT;

    return {
        flipX(currAnimLeft().quadAnchored(leftX, HAND_ANCHOR_Y)),
        currAnimRight().quadAnchored(HAND_ANCHOR_X, HAND_ANCHOR_Y),
        crosshair.quadAt(CROSSHAIR_ANCHOR_X, CROSSHAIR_ANCHOR_Y)
    };
}

void Player::initAnims()
{
    r_handIdle.setImage("assets/hands/weaponspell1.png", *m_res);
    r_handIdle.setRenderScale(HAND_RENDER_SCALE);
    r_handIdle.setFrameTime(1.7);
    r_handIdle.setLooping(true);
    r_handIdle.addFrame(HAND_IDLE_FRAME);

    l_handIdle.setImage("assets/hands/weaponspell1.png", *m_res);
    l_handIdle.setRenderScale(HAND_RENDER_SCALE);
    l_handIdle.setFrameTime(1.7);
    l_handIdle.setLooping(true);
    l_handIdle.addFrame(HAND_IDLE_FRAME);

    r_spellBasic.setImage("assets/hands/weaponspell1.png", *m_res);
    r_spellBasic.setRenderScale(HAND_RENDER_SCALE);
    r_spellBasic.setFrameTime(0.1f);
    r_spellBasic.setLooping(false);
    r_spellBasic.addFrame({ 48, 2, 45, 36 });
    r_spellBasic.addFrame({ 10, 45, 47, 41 });
    r_spellBasic.addFrame({ 10, 45, 47, 41 });
    r_spellBasic.addFrame({ 96, 41, 49, 44 });

    l_spellBasic.setImage("assets/hands/weaponspell1.png", *m_res);
    l_spellBasic.setRenderScale(HAND_RENDER_SCALE);
    l_spellBasic.setFrameTime(0.1f);
    l_spellBasic.setLooping(false);
    l_spellBasic.addFrame({ 48, 2, 45, 36 });
    l_spellBasic.addFrame({ 10, 45, 47, 41 });
    l_spellBasic.addFrame({ 10, 45, 47, 41 });
    l_spellBasic.addFrame({ 96, 41, 49, 44 });

    crosshair.setImage("assets/crosshair/1.png", *m_res);
    crosshair.setRenderScale(CROSSHAIR_RENDER_SCALE);
    crosshair.addFrame(CROSSHAIR_FRAME);
}

void Player::updateCast(CastButton &btn, bool down, float side, SpellType spell, float delta)
{
    static constexpr float HOLD_THRESHOLD = 0.2f;
    static constexpr float SIDE_OFFSET = 0.4f;
    static constexpr float DOWN_OFFSET = 0.3f;

    if (down)
    {
        btn.heldTime += delta;

        if (btn.heldTime >= HOLD_THRESHOLD)
        {
            Vector3 fwd = m_cam->getLookDir();
            Vector3 right = Vector3{ -fwd.z, 0.0f, fwd.x }.normalized();
            Vector3 pos = m_cam->getPos() + fwd * PROJECTILE_EYE_DIST + right * (side * SIDE_OFFSET);
            pos.y -= DOWN_OFFSET;

            if (!btn.charge)
            {
                btn.charge = dynamic_cast<SpellCharge*>(m_eMan->spawn(CHARGE_FACTORY, *m_res, pos));
                if (btn.charge) btn.charge->setSpell(spell);
            }

            if (btn.charge)
            {
                pos.y -= btn.charge->self.sprite.height * 0.5;
                btn.charge->self.pos = pos;
            }
        }
    }
    else if (btn.wasDown)
    {
        if (btn.charge)
        {
            btn.charge->self.pendingRemove = true;
            btn.charge = nullptr;

            if (side > 0) castBasic(spell, Light::LIGHT_HOLD_DAMAGE);
            else castBasic(spell, FIRE_HOLD_DAMGE);
        }
        else 
        {
            if (side > 0) castBasic(spell, Light::LIGHT_DAMAGE_AMOUNT);
            else castBasic(spell, FIRE_DAMAGE_AMOUNT);
        }

        btn.heldTime = 0.0f;
    }

    btn.wasDown = down;
}

void Player::castBasic(SpellType spell, float appliedDamage)
{
    bool left = (spell == SpellType::LIGHT);
    AnimState& state = left ? m_statLeft : m_statRight;
    AnimState casting = left ? AnimState::SPELL_BASIC_LEFT : AnimState::SPELL_BASIC_RIGHT;

    if (state == casting) return;
    state = casting;
    (left ? l_spellBasic : r_spellBasic).reset();
    fireTrace();

    Vector3 dir = m_cam->getLookDir();
    Vector3 pos = m_cam->getPos() + dir * PROJECTILE_EYE_DIST;

    if (left)
    {
        if (auto* proj = dynamic_cast<LightProjectile*>(m_eMan->spawn(LIGHT_PROJECTILE_FACTORY, *m_res, pos)))
        {
            proj->velocity = dir * Light::LIGHT_SPEED;
            proj->ownerId = -1;
            proj->appliedDamage = appliedDamage;
        }
    }
    else
    {
        if (auto* proj = dynamic_cast<FireProjectile*>(m_eMan->spawn(FIRE_PROJECTILE_FACTORY, *m_res, pos)))
        {
            proj->velocity = dir * FIRE_SPEED;
            proj->ownerId = -1;
            proj->appliedDamage = appliedDamage;
        }
    }
}
