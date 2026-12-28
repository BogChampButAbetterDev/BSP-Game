#pragma once
#include "engine/world/actor.hpp"
#include "engine/resource/resource_manager.hpp"
#include "engine/world/world.hpp"

constexpr float CHARGE_PER_PIX = 0.01f;

static inline int s_fireChargeId = -1;
static inline int s_lightChargeId = -1;

enum class SpellType
{
    NONE,
    FIREBALL,
    LIGHT
};

class SpellCharge : public Actor
{
public:
    void init(ResourceManager& res) override;
    void update(float dt, WorldContext& worldCtx) override;

    void setSpell(SpellType spell);

private:
    ResourceManager* m_res = nullptr;

    SpellType m_spell = SpellType::NONE;

    int m_fireTex = -1;
    int m_lightTex = -1;

    AnimationClip m_fireCharge;
    int m_fireChargeId = -1;

    AnimationClip m_lightCharge;
    int m_lightChargeId = -1;

    void initAnimFrames();
};
