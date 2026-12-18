#pragma once
#include "engine/resource/resource_manager.hpp"
#include "engine/resource/anim_clip.hpp"
#include "engine/world/actor.hpp"

class FireProjectile : public Actor
{
public:
    void init(ResourceManager& res) override;
    void update(float dt, WorldContext& worldCtx) override;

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
};
