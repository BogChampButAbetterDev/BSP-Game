#pragma once
#include "engine/resource/resource_manager.hpp"
#include "world.hpp"
#include "entity.hpp"

class Actor
{
public:
    virtual void init(ResourceManager& res) = 0;

    // called by the entity manager 
    virtual void update(float dt, WorldContext& worldCtx) = 0;

    virtual void takeDamage(float amount)
    {
        if (self.health <= 0.0f) 
        {
            self.pendingRemove = true;
            return;
        }
        
        self.health -= amount;

        this->onDamage();
    }

    virtual void onDamage() {};

    virtual void onTouch(Actor& other) {}

    virtual ~Actor() = default;

    Entity self;
};
