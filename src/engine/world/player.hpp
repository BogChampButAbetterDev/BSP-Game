#pragma once

#include <iostream>
#include <memory>

#include <SDL3/SDL.h>

#include "engine/core/collision.hpp"
#include "engine/core/raycast.hpp"
#include "camera.hpp"

#include "entity_manager.hpp"

#include "engine/resource/animation.hpp"

enum class AnimState { HAND_IDLE, SPELL_BASIC };

class Player
{
public:
    Player() {}
    Player(Vector3 pos, SDL_Renderer* SDLRen, DebugTraceBuffer& traceBuf, EntityManager* eMan);

    Camera& getCam() const { return *m_cam; }

    void setWorld(const CollisionWorld* w) { m_world = w; }
    void setRayWorld(const RayWorld* r)    { m_rayWorld = r; }
    void setDebugTraces(DebugTraceBuffer* b) { m_debugTraces = b; }

    void update(float delta);
    void render();

    void snapToFloor();

private:
    SDL_Renderer* m_ren = nullptr;
    std::unique_ptr<Camera> m_cam;

    const CollisionWorld* m_world = nullptr;
    CollisionParams m_col;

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

    EntityManager* m_eMan;
};
