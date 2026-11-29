#pragma once
#include "engine/resource/resource_manager.hpp"
#include "engine/resource/entity_manager.hpp"

class Jim
{
public:
    Jim() {}

    void init(ResourceManager* res, EntityManager* eMan)
    {
        Sprite3D jim;
        jim.texId = res->loadSpriteTexture("assets/people/wizard char walk.png");
        AnimationClip idle;
        idle.frameTime = 0.15f;
        idle.addFrame({19, 18, 24, 32});
        int idleId = res->addClip(idle);

        jim.height = 4.0f * 24.0f / 32.0f;
        jim.width = 2.0f;
        jim.pos = { 0, 0.0, 8 };
        jim.play(idleId);
        eMan->addSprite(jim);
    }
}; 
