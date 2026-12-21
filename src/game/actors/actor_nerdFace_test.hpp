#pragma once
#include "engine/world/actor.hpp"
#include "engine/resource/anim_clip.hpp"

constexpr float NERD_PER_PIXEL = 2.0f / 57.0f;

class NerdFace : public DecalActor
{
public:
    NerdFace() : DecalActor() {}

    void init(ResourceManager& res) override;

    void update(float dt, WorldContext& worldCtx) override;

    void onInteract() override;

private:
    ResourceManager* m_res = nullptr;

    AnimationClip m_default;
    int m_defaultId = -1;

    AnimationClip m_interact;
    int m_interactId = -1;

    float m_angryTimer = 0.0f;
    const float m_angryMaxTime = 3.0f;

    void initAnimFrames();
};
