#pragma once
#include "engine/resource/resource_manager.hpp"
#include "entity.hpp"

class Actor
{
public:
    virtual void init(ResourceManager& res) = 0;

    // called by the entity manager 
    virtual void update(float dt) = 0;

    virtual ~Actor() = default;

    Entity self;
};
