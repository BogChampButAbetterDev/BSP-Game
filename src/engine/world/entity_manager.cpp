#include "entity_manager.hpp"
#include "game/actors/actor_door.hpp"
#include "engine/world/map.hpp"

constexpr float RAY_EPSILON = 1e-8f;

EntityManager::EntityManager(std::vector<Wall> &p_walls, const AnimLibrary &p_anims)
{
    walls = &p_walls;
    anims = &p_anims;
}

Actor *EntityManager::spawn(const std::string &name, ResourceManager &res, Vector3 pos)
{
    auto fac = m_factories.find(name);
    if (fac == m_factories.end()) return nullptr;

    auto actor = fac->second();
    if (actor->self.renderKind == RenderKind::DECAL) return nullptr;

    actor->self.pos = pos;

    actor->init(res);
    actor->self.id = m_nextId++;

    Actor* actorRaw = actor.get();
    m_actorById[actor->self.id] = actorRaw;
    m_gameObjects.push_back(std::move(actor));
    // at this point actor = nullptr use actorRaw
    return actorRaw;
}

Actor *EntityManager::spawnDecal(const std::string &name, ResourceManager &res, const Decal &placement)
{
    auto fac = m_factories.find(name);
    if (fac == m_factories.end()) return nullptr;

    auto actor = fac->second();
    if (actor->self.renderKind != RenderKind::DECAL) return nullptr;
   
    actor->self.decal = placement;
    actor->self.pos = placement.pos;
    actor->init(res);
    actor->self.id = m_nextId++;

    Actor* actorRaw = actor.get();
    m_actorById[actor->self.id] = actorRaw;
    m_gameObjects.push_back(std::move(actor));
    // at this point actor = nullptr use actorRaw
    return actorRaw;
}

void EntityManager::setWalls(std::vector<Wall> &p_walls)
{
    walls = &p_walls;
}

void EntityManager::setAnims(const AnimLibrary &p_lib)
{
    anims = &p_lib;
}

void EntityManager::updateEntities(float dt, const AnimLibrary &anims, WorldContext& world)
{
    m_sprites.clear();
    m_decals.clear();

    for (int i = 0; i < m_gameObjects.size(); i++)
    {
        Actor* actor = m_gameObjects[i].get();
        actor->update(dt, world);
        Entity& currentEntity = actor->self;
        if (!currentEntity.alive) continue;

        switch (currentEntity.renderKind)
        {
            case RenderKind::SPRITE:
            {
                if (currentEntity.sprite.clipId >= 0)
                    currentEntity.sprite.anim.update(anims.get(currentEntity.sprite.clipId), dt);
                
                currentEntity.sprite.pos = currentEntity.pos;
                m_sprites.push_back(currentEntity.sprite);
                break;
            }
            case RenderKind::DECAL:
            {
                if (currentEntity.decal.clipId >= 0)
                    currentEntity.decal.anim.update(anims.get(currentEntity.decal.clipId), dt);
                m_decals.push_back(currentEntity.decal);
                break;
            }
            case RenderKind::NONE:
                break;
        }
    }

    removeDead();
}

EntityRayHit EntityManager::raycast(const Ray &ray, float maxT, int ignoreEntityId) const
{
    EntityRayHit best;
    best.t = maxT;

    for (const auto& actor : m_gameObjects)
    {
        const Entity& entity = actor->self;
        if (!entity.alive || entity.id == ignoreEntityId || !entity.solid) continue;

        // 2D circle test ray = origin + d * t
        float oX = ray.origin.x - entity.pos.x;
        float oZ = ray.origin.z - entity.pos.z;
        float A = ray.dir.x * ray.dir.x + ray.dir.z * ray.dir.z;
        if (A < RAY_EPSILON) continue;

        float B = oX * ray.dir.x + oZ * ray.dir.z;
        float C = oX * oX + oZ * oZ  - entity.radius * entity.radius;
        float disc = B * B - A * C;
        if (disc < 0.0f) continue;

        float t = (-B - std::sqrt(disc)) / A;
        if (t < 0.0f || t >= best.t) continue; // behind or out of range

        float y = ray.origin.y + ray.dir.y * t;
        if (y < entity.pos.y || y > entity.pos.y + entity.height) continue;

        best = { entity.id, t };
    }

    return best;
}

DecalRayHit EntityManager::raycastDecal(const Ray &ray, const RayHit &wallHit, const std::vector<Wall> &walls, const AnimLibrary &anims) const
{
    DecalRayHit best;
    if (wallHit.type != HitType::WALL || wallHit.wall < 0) return best;

    const Wall& w = walls[wallHit.wall];

    Vector2 a   = w.line.start;
    Vector2 ab = w.line.end - w.line.start;
    float len = ab.length();
    Vector2 dir = ab / len;
    float u = (wallHit.point.x - a.x) * dir.x + (wallHit.point.z - a.y) * dir.y;
    float y = wallHit.point.y;

    // which face did the ray arrive at?
    bool hitFront = w.line.sideOf({ ray.origin.x, ray.origin.z }) > 0.0f;

    for (const auto& actor : m_gameObjects)
    {
        const Entity& e = actor->self;
        if (!e.alive || e.renderKind != RenderKind::DECAL) continue;

        const Decal& d = e.decal;

        if (d.wall != wallHit.wall) continue;
        if (d.onBackside == hitFront) continue;

        Vector2 size = getDecalWorldSize(d, anims);
        if (std::abs(u - d.u * len) > size.x * 0.5f) continue; 
        if (std::abs(y - d.pos.y) > size.y * 0.5f) continue;

        best.id = e.id;
    }
    return best;
}

void EntityManager::interact(int id)
{
    Actor* a = findActor(id);
    if (!a) return;

    a->onInteract();

    auto it = doorBySector.find(a->doorSectorTarget);
    if (it == doorBySector.end()) return;
    
    if (auto* door = dynamic_cast<Door*>(findActor(it->second)))
        door->tryOpen(TriggerTypes::SWITCH);
}
