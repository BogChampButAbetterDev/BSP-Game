#pragma once

#include <iostream>
#include <memory>
#include <vector>
#include <SDL3/SDL.h>

#include "engine/core/collision.hpp"
#include "engine/core/raycast.hpp"
#include "camera.hpp"
#include "renderer/quad2d.hpp"
#include "engine/resource/animation.hpp"

#include "game/actors/actor_spell_charge.hpp"

enum class AnimState { HAND_IDLE_LEFT, SPELL_BASIC_LEFT, HAND_IDLE_RIGHT, SPELL_BASIC_RIGHT };

class EntityManager;
class ResourceManager;

struct CastButton
{
    bool wasDown = false;
    float heldTime = 0.0f;
    SpellCharge* charge = nullptr;
};

class Player
{
public:
    Player() {}
    Player(Vector3 pos, DebugTraceBuffer& traceBuf, EntityManager* eMan, ResourceManager* res, int hudId);

    Camera& getCam() const { return *m_cam; }

    void setWorld(const CollisionWorld* w) { m_world = w; }
    void setRayWorld(const RayWorld* r)    { m_rayWorld = r; }
    void setDebugTraces(DebugTraceBuffer* b) { m_debugTraces = b; }
    void setHUDLabel(int id) { m_healthHUDId = id; }

    float getHealth() { return m_health; }

    float getDamageFlash() const { return m_damageFlashTimer; }

    float getColRad() { return m_col.radius; }

    void update(float delta);
    std::vector<Quad2D> getQuads();

    bool isDead() { return m_dead; }

    void snapToFloor();

    void takeDamage(float amount);

private:
    std::unique_ptr<Camera> m_cam = nullptr;

    const CollisionWorld* m_world = nullptr;
    CollisionParams m_col; // uses all default values and not explicity initialized

    const RayWorld* m_rayWorld = nullptr;
    DebugTraceBuffer* m_debugTraces = nullptr;

    void fireTrace();

    void updateVertical(float delta);

    int m_healthHUDId = -1;
    float m_currentMaxHealth = 20.0f;
    float m_health = 0.0f;

    float m_damageFlashTimer = 0.0f;

    float m_feetY = 0.0f;
    Vector2 m_vel = { 0.0f, 0.0f };
    float m_velY = 0.0f;
    bool  m_grounded = false;
    bool m_prevJump = false;

    CastButton m_castL;
    CastButton m_castR;

    bool m_dead = false;

    void initAnims();

    void updateCast(CastButton& btn, bool down, float side, SpellType spell, float delta);
    void castBasic(SpellType spell, float appliedDamage);

    AnimState m_statLeft = AnimState::HAND_IDLE_LEFT;
    AnimState m_statRight = AnimState::HAND_IDLE_RIGHT;
    Animation& currAnimLeft() 
    { 
        switch (m_statLeft)
        {
            case AnimState::HAND_IDLE_LEFT:
                return l_handIdle;
            case AnimState::SPELL_BASIC_LEFT:
                return l_spellBasic;
            default:
                return l_handIdle;
        }
    }
    Animation& currAnimRight() 
    { 
        switch (m_statRight)
        {
            case AnimState::HAND_IDLE_RIGHT:
                return r_handIdle;
            case AnimState::SPELL_BASIC_RIGHT:
                return r_spellBasic;
            default:
                return r_handIdle;
        }
    }

    Animation r_handIdle;
    Animation r_spellBasic;

    Animation l_handIdle;
    Animation l_spellBasic;

    Animation crosshair;

    ResourceManager* m_res = nullptr;
    EntityManager* m_eMan = nullptr;
};
