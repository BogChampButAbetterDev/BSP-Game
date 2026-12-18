#pragma once
#include "engine/resource/resource_manager.hpp"
#include "engine/resource/anim_clip.hpp"
#include "engine/world/actor.hpp"
#include "engine/math/vectors.hpp"

constexpr float FIRE_PER_PIXEL_SIZE = 0.1f;

constexpr float FIRE_SPEED = 25.0f; 
constexpr float FIRE_DAMAGE_AMOUNT = 10.0f;

class FireProjectile : public Actor
{
public:
    void init(ResourceManager& res) override;
    void update(float dt, WorldContext& worldCtx) override;

    void physicsUpdate(float dt, WorldContext& ctx);

    int ownerId = -1;
    float damageRadius = 5.0f;
    float damageRateTime = 0.5f;
    float lifetime = 5.0f;

private:
    float m_damageTimer = 0.0f;

    ResourceManager* m_res;

    void initAnimFrames();

    AnimationClip m_active;
    int m_activeId = 0;

    Vector3 direction;
};
