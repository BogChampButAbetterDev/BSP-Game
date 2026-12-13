#include "entity_manager.hpp"

Actor *EntityManager::spawn(const std::string &name, ResourceManager &res, Vector3 pos)
{
    auto fac = m_factories.find(name);
    if (fac == m_factories.end()) return nullptr;

    auto actor = fac->second();
    actor->self.pos = pos;
    actor->init(res);
    actor->self.id = m_nextId++;

    Actor* actorRaw = actor.get();
    m_gameObjects.push_back(std::move(actor));
    // at this point actor = nullptr use actorRaw
    return actorRaw;
}

void EntityManager::updateEntities(float dt, const AnimLibrary &anims)
{
    m_sprites.clear();

    for (auto& actor : m_gameObjects)
    {
        actor->update(dt);

        Entity& currentEntity = actor->self;
        if (currentEntity.sprite.clipId >= 0)
            currentEntity.sprite.anim.update(anims.get(currentEntity.sprite.clipId), dt);
        
        currentEntity.sprite.pos = currentEntity.pos;
        if (currentEntity.alive) m_sprites.push_back(currentEntity.sprite);
    }
}
