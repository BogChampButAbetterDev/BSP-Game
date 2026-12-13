#pragma once
#include <memory>
#include "engine/world/actor.hpp"

class Jim : public Actor
{
public:
    void init(ResourceManager& res) override
    {
        self.sprite.texId = res.loadSpriteTexture("assets/people/wizard char walk.png");

        AnimationClip idle;
        idle.frameTime = 0.15f;
        idle.addFrame({19, 18, 24, 32});
        int idleId = res.addClip(idle);

        self.sprite.height = 4.0f * 24.0f / 32.0f;
        self.sprite.width  = 2.0f;
        self.sprite.play(idleId);

        self.pos    = { 0, 0, 8 };
        self.radius = 0.8f;
        self.height = self.sprite.height;
        self.health = 50.0f;
    }

    void update(float dt) override
    {
    }
}; 
