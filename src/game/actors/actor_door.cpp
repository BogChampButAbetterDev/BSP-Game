#include "actor_door.hpp"
#include "engine/world/map.hpp"
#include "engine/math/geometry.hpp"
#include "globals/build_info.hpp"
#include "engine/world/map.hpp"

#include "engine/world/player.hpp"

void Door::init(ResourceManager &res)
{
    self.canTakeDamage = false;
    self.renderKind = RenderKind::NONE;
}

void Door::completeSetup(Map *map)
{
    m_sectorSlot = map->sectorAt({self.pos.x, self.pos.z});

    if (m_sectorSlot < 0  || m_sectorSlot >= (int)map->sectors.size()) return;

    Sector& sec = map->sectors[m_sectorSlot];
    m_closedHt = sec.floorHt;
    m_openHT = sec.ceilingHt;
    sec.ceilingHt = m_closedHt;
    
    Vector2 center = map->sectorCenter(m_sectorSlot);
    self.pos = {center.x, m_closedHt, center.y};

    m_map = map;
    m_ready = true;
}

void Door::update(float dt, WorldContext &worldCtx)
{
    if (!m_ready) 
    {
        std::cerr << "ERROR: update called on an incomplete door\n";
        return;
    }

    if (triggeredBy(TriggerTypes::PROXIMITY) && (m_state != DoorState::OPENING))
    {
        Vector3 playerPos = worldCtx.player->getCam().getPos();
        Vector3 distance = playerPos - (self.pos);
        float distSquare = distance.x * distance.x + distance.z * distance.z;
        float vertDist = std::abs(playerPos.y - m_closedHt);

        if (distSquare <= PROXIMITY_OPEN_THRESH * PROXIMITY_OPEN_THRESH && ((vertDist <= PROXIMITY_HEIGHT)))
        {
            m_state = DoorState::OPENING;
        }
        else 
        {
            if (m_state == DoorState::OPEN) m_state = DoorState::CLOSING;
        }
    }

    if (m_state == DoorState::OPENING)
    {
        if (self.pos.y < m_openHT)
            self.pos.y += m_speed * dt;

        if (self.pos.y >= m_openHT)
        {
            self.pos.y = m_openHT;
            m_state = DoorState::OPEN;
        }
    }
    else if (m_state == DoorState::CLOSING)
    {
        if (self.pos.y > m_closedHt)
            self.pos.y -= m_speed * dt;

        if (self.pos.y <= m_closedHt)
        {
            self.pos.y = m_closedHt;
            m_state = DoorState::CLOSED;
        }
    }

    m_map->sectors[m_sectorSlot].ceilingHt = self.pos.y;
}

void Door::onInteract()
{
    if (m_state != DoorState::CLOSED) return;

    this->tryOpen(TriggerTypes::INTERACT);
}

void Door::tryOpen(TriggerTypes usedTrigger)
{
    if (m_state != DoorState::CLOSED) return;

    if (triggeredBy(usedTrigger)) m_state = DoorState::OPENING;
    else if (triggeredBy(TriggerTypes::PROXIMITY)) return;
    else LOG("You need to find another way to open that door");
}

bool Door::triggeredBy(TriggerTypes trigger)
{
    return (m_trigger & static_cast<int>(trigger)) != 0;
}

void Door::configure(const DoorSpawn &d)
{
    m_trigger = d.trigger;
    m_speed = d.speed;
    m_requiredItem = (d.item == "none") ? "" : d.item;
}
