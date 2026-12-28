#pragma once
#include "engine/resource/resource_manager.hpp"
#include "world.hpp"
#include "entity.hpp"

class EntityManager;

class Actor
{
public:
    virtual void init(ResourceManager& res) = 0;

    // called by the entity manager 
    virtual void update(float dt, WorldContext& worldCtx) = 0;

    virtual void takeDamage(float amount)
    {
        float newHealth = self.health - amount;

        if (newHealth <= 0.0f) 
        {
            self.pendingRemove = true;
            return;
        }
        
        self.health = newHealth;

        this->onDamage();
    }

    virtual void onInteract() {};
    virtual void onDamage() {};

    virtual void onTouch(Actor& other) {}

    virtual ~Actor() = default;

    Entity self;

    int doorSectorTarget = -1;
};

class DecalActor : public Actor
{  
public:
    DecalActor()
    {
        self.renderKind = RenderKind::DECAL;
        self.solid = false;
    }

    virtual void init(ResourceManager& res) = 0;
    virtual void update(float dt, WorldContext& worldCtx) = 0;
};
