#pragma once
#include <iostream>

#include "engine/world/world.hpp"
#include "engine/world/actor.hpp"

// a radius
constexpr float PROXIMITY_OPEN_THRESH = 5.0f;
constexpr float PROXIMITY_HEIGHT = 4.5f;

enum class DoorState
{
    OPEN,
    CLOSED,
    OPENING,
    CLOSING
};

enum class TriggerTypes
{
    PROXIMITY = 1,
    INTERACT = 2,
    SPELL = 4,
    SWITCH = 8,
    ITEM = 16
};

struct Map;
struct DoorSpawn;

class Door : public Actor
{
public:
    Door() {}

    void init(ResourceManager& res) override;
    void completeSetup(Map* map);

    void update(float dt, WorldContext& worldCtx) override;

    void onInteract() override;

    void tryOpen(TriggerTypes usedTrigger);

    void configure(const DoorSpawn& d);

private:
    DoorState m_state = DoorState::CLOSED;
    int m_sectorSlot = 0;
    float m_closedHt = 0.0f;
    float m_openHT = 0.0f;
    float m_speed = 2.0f;

    //float holdTime = -1.0f;

    Map* m_map = nullptr;

    int m_trigger;
    std::string m_requiredItem = "";

    bool m_ready = false;

    bool triggeredBy(TriggerTypes trigger);
};
