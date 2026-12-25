#pragma once
#include <memory>
#include "engine/world/actor.hpp"
#include "engine/core/collision.hpp"

constexpr float JIM_PER_PIXEL_SIZE = 3.0f / 32.0f;

constexpr float SIGHT_RANGE = 100.0f;
constexpr float ATTACK_RANGE = 10.0f;
constexpr float EYE_HEIGHT_FRACTION = 0.8f; // 80% up
constexpr float CHEST_HEIGHT = 0.6;
constexpr float ATTACK_COOLDOWN = 0.2f;
constexpr float DAMAGE_AMOUNT = 10.0f;

constexpr float JUMP_RAY_LEN = 3.0f;
constexpr float JUMP_STRENGTH = 10.0f;

constexpr int SHOOT_FRAME = 1;

constexpr float SPEED = 13.4;

enum class JimAiState 
{
    IDLE, 
    CHASE,
    ATTACK
};

class Jim : public Actor
{
public:
    void init(ResourceManager& res) override;

    void initAnimFrames();

    void update(float dt, WorldContext& worldCtx) override;

    void onDamage() override;

private:
    ResourceManager* m_res = nullptr;

    AnimationClip m_idle;
    int m_idleId = -1;

    AnimationClip m_fWalk;
    int m_fWalkId = -1;

    AnimationClip m_attack;
    int m_attackId = -1;

    JimAiState m_state = JimAiState::IDLE;
    float m_attackTimer = 0.0f;

    float m_velY = 0.0f;
    bool m_grounded = true;

    float m_damageTime = 0.5f; // how long to flash red for
    float m_takeDamageTimer = 0.0f;

    bool m_pendingFireball = false;

    CollisionParams m_col;

    void tryAttack(WorldContext& wrl);
    void ShootFireball(WorldContext& ctx);
    void setAiState(JimAiState s);
    void runAiState(WorldContext &wrl, float dt);
}; 
