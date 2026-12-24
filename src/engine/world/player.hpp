#pragma once

#include <iostream>
#include <memory>

#include <SDL3/SDL.h>

#include "engine/core/collision.hpp"
#include "engine/core/raycast.hpp"
#include "camera.hpp"

#include "engine/resource/animation.hpp"

enum class AnimState { HAND_IDLE, SPELL_BASIC };

class EntityManager;
class ResourceManager;

class Player
{
public:
    Player() {}
    Player(Vector3 pos, SDL_Renderer* SDLRen, DebugTraceBuffer& traceBuf, EntityManager* eMan, ResourceManager* res);

    Camera& getCam() const { return *m_cam; }

    void setWorld(const CollisionWorld* w) { m_world = w; }
    void setRayWorld(const RayWorld* r)    { m_rayWorld = r; }
    void setDebugTraces(DebugTraceBuffer* b) { m_debugTraces = b; }

    float getColRad() { return m_col.radius; }

    void update(float delta);
    void render();

    void snapToFloor();

    void takeDamage(float amount)
    {
        std::cout << "player took " << amount << " points of damage\n";
    }

private:
    SDL_Renderer* m_ren = nullptr;
    std::unique_ptr<Camera> m_cam = nullptr;

    const CollisionWorld* m_world = nullptr;
    CollisionParams m_col; // uses all default values and not explicity initialized

    const RayWorld* m_rayWorld = nullptr;
    DebugTraceBuffer* m_debugTraces = nullptr;

    void fireTrace();

    void updateVertical(float delta);

    float m_feetY = 0.0f;
    Vector2 m_vel = { 0.0f, 0.0f };
    float m_velY = 0.0f;
    bool  m_grounded = false;
    bool m_prevJump = false;

    void initAnims();

    AnimState m_stat = AnimState::HAND_IDLE;
    Animation& currAnim() { return m_stat == AnimState::HAND_IDLE ? handIdle : spellBasic; }

    Animation handIdle;
    Animation spellBasic;
    Animation crosshair;

    ResourceManager* m_res = nullptr;
    EntityManager* m_eMan = nullptr;
};
