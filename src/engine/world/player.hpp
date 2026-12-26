#pragma once

#include <iostream>
#include <memory>
#include <vector>
#include <SDL3/SDL.h>

#include "engine/core/collision.hpp"
#include "engine/core/raycast.hpp"
#include "camera.hpp"
#include "renderer/text_renderer.hpp"
#include "renderer/quad2d.hpp"

#include "engine/resource/animation.hpp"

enum class AnimState { HAND_IDLE, SPELL_BASIC };

class EntityManager;
class ResourceManager;

class Player
{
public:
    Player() {}
    Player(Vector3 pos, SDL_Renderer* ren, TextRender* texRen, DebugTraceBuffer& traceBuf, EntityManager* eMan, ResourceManager* res, int hudId);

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
    SDL_Renderer* m_ren = nullptr;
    std::unique_ptr<Camera> m_cam = nullptr;

    const CollisionWorld* m_world = nullptr;
    CollisionParams m_col; // uses all default values and not explicity initialized

    const RayWorld* m_rayWorld = nullptr;
    DebugTraceBuffer* m_debugTraces = nullptr;

    void fireTrace();

    void updateVertical(float delta);

    void updateHealthHUD();

    TextRender* m_textRen = nullptr;
    int m_healthHUDId = -1;
    float m_currentMaxHealth = 20.0f;
    float m_health = 0.0f;

    float m_damageFlashTimer = 0.0f;

    float m_feetY = 0.0f;
    Vector2 m_vel = { 0.0f, 0.0f };
    float m_velY = 0.0f;
    bool  m_grounded = false;
    bool m_prevJump = false;

    bool m_dead = false;

    void initAnims();

    AnimState m_stat = AnimState::HAND_IDLE;
    Animation& currAnim() { return m_stat == AnimState::HAND_IDLE ? handIdle : spellBasic; }

    Animation handIdle;
    Animation spellBasic;
    Animation crosshair;

    ResourceManager* m_res = nullptr;
    EntityManager* m_eMan = nullptr;
};
