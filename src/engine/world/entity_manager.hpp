#pragma once
#include <unordered_map>
#include <vector>
#include <functional>
#include <memory>
#include <concepts>

#include "engine/core/sprite3D.hpp"
#include "engine/core/raycast.hpp"
#include "actor.hpp"

using ActorFactory = std::function<std::unique_ptr<Actor>()>;

struct EntityRayHit 
{ 
    int id = -1; 
    float t = 0.0f; 
};

struct DecalRayHit 
{
    int id = -1;
};

class EntityManager
{
public: // engine level functionality
    EntityManager() {}
    EntityManager(std::vector<Wall>& p_walls, const AnimLibrary& p_anims);

    // mutable
    std::vector<Sprite3D>& getAllSprites() { return m_sprites; }
    // read only
    const std::vector<Sprite3D>& getAllSprites() const { return m_sprites; }

    const std::vector<Decal>& getAllDecals() const { return m_decals; }

    Sprite3D getSprite(int id) const { return m_sprites.at(id); }
    void addSprite(const Sprite3D& sprite) { m_sprites.push_back(sprite); }

    Actor* findActor(int id) const{
        auto actorIt = m_actorById.find(id);
        return actorIt == m_actorById.end() ? nullptr : actorIt->second;
    }

    template <class ActorType>
    void registerType(const std::string& name) // naming convention is camel case: <actor name>Factory 
    {
        m_factories[name] = [] { return std::make_unique<ActorType>(); };
    }

    Actor* spawn(const std::string& name, ResourceManager& res, Vector3 pos);
    Actor* spawnDecal(const std::string& name, ResourceManager& res, const Decal& placement);

    void setWalls(std::vector<Wall>& p_walls);
    void setAnims(const AnimLibrary& p_lib);

    void updateEntities(float dt, const AnimLibrary& anims, WorldContext& world);

    template <std::invocable<const Entity&> Visitor>
    void forLivingEntities(Visitor&& visit)
    {
        for (const auto& actor : m_gameObjects)
            if (actor->self.alive) visit(actor->self);
    }

    std::vector<Wall>* walls = nullptr;
    const AnimLibrary* anims = nullptr; 

    std::unordered_map<int, int> doorBySector;

private:
    void removeDead()
    {
        std::erase_if(m_gameObjects, [&](const std::unique_ptr<Actor>& a)
        {
            if (!a->self.pendingRemove) return false;
            m_actorById.erase(a->self.id);
            return true;
        });
    }

public: // game functionality
    EntityRayHit raycast(const Ray& ray, float maxT, int ignoreEntityId = -1) const;
    DecalRayHit raycastDecal(const Ray& ray, const RayHit& wallHit, const std::vector<Wall>& walls, const AnimLibrary& anims) const;

    void interact(int id);
    void damage(int id, float amount) 
    { 
        if (Actor* a = findActor(id)) 
        {
            if (a->self.canTakeDamage) a->takeDamage(amount);
        } 
    }

private:
    std::vector<Sprite3D> m_sprites;
    std::vector<Decal> m_decals;

    std::vector<std::unique_ptr<Actor>> m_gameObjects;
    std::unordered_map<int, Actor*> m_actorById; // doesn't own actors, just looks up actors

    std::unordered_map<std::string, ActorFactory> m_factories;

    // next Id given to an actor
    int m_nextId = 0;
};
