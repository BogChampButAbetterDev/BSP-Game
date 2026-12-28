#pragma once
#include "engine/resource/resource_manager.hpp"
#include "engine/resource/anim_clip.hpp"
#include "engine/world/actor.hpp"
#include "engine/math/vectors.hpp"

#include "engine/core/collision.hpp"

namespace Light
{
constexpr float LIGHT_PER_PIXEL_SIZE = 0.1f;

constexpr float LIGHT_SPEED = 50.0f; 
constexpr float LIGHT_DAMAGE_AMOUNT = 2.0f;
constexpr float LIGHT_HOLD_DAMAGE = 6.0f;

constexpr int PLAYER_OWNED = -1;

constexpr float EXPLOSION_WALL_OFFSET = 0.5f; // if an explosion happens in a wall, move away from it a bit so the animation is visible

// make the animations the same for all instances of this class
static inline int s_activeId = -1;
static inline int s_explodeId = -1;
};

class LightProjectile : public Actor
{
public:
    void init(ResourceManager& res) override;
    void update(float dt, WorldContext& worldCtx) override;

    int ownerId = -1;
    float damageRadius = 2.0f;
    float damageRateTime = 0.5f;
    float lifetime = 5.0f;

    float appliedDamage = 0.0f;

    Vector3 velocity;

private:
    float m_damageTimer = 0.0f;

    ResourceManager* m_res;

    void initAnimFrames();

    int m_explosionTexId = -1;

    AnimationClip m_active;
    AnimationClip m_explode;

    int m_activeId = 0;
    int m_explodeId = 0;

    void physicsUpdate(float dt, WorldContext& ctx);

    void explode(WorldContext& ctx);
    bool touchingEntity(WorldContext& ctx, const Vector3& pos);
};
