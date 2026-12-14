#pragma once
#include <memory>
#include "engine/world/actor.hpp"

class Jim : public Actor
{
public:
    void init(ResourceManager& res) override
    {
        m_res = &res;

        self.sprite.texId = m_res->loadSpriteTexture("assets/people/wizard char walk.png");
        initAnimFrames();

        self.sprite.height = 4.0f * 24.0f / 32.0f;
        self.sprite.width  = 2.0f;
        self.sprite.play(m_idleId);

        self.radius = 0.8f;
        self.height = self.sprite.height;
        self.health = 50.0f;
    }

    void initAnimFrames()
    {  
        m_idle.frameTime = 0.05f;
        m_idle.addFrame({19, 18, 24, 32});
        m_idleId = m_res->addClip(m_idle);

        m_fWalk.frameTime = 0.1f;
        m_fWalk.addFrame({19, 18, 24, 32});
        m_fWalk.addFrame({100, 17, 22, 32});
        m_fWalk.addFrame({181, 18, 20, 32});
        m_fWalk.addFrame({256, 18, 24, 32});
        m_fWalk.addFrame({336, 17, 22, 32});
        m_fWalk.addFrame({415, 18, 19, 32});
        m_fWalkId = m_res->addClip(m_fWalk);
    }

    void update(float dt) override
    {
        if (self.sprite.clipId != m_fWalkId)
            self.sprite.play(m_fWalkId);
    }

private:
    ResourceManager* m_res = nullptr;

    AnimationClip m_idle;
    int m_idleId = -1;

    AnimationClip m_fWalk;
    int m_fWalkId = -1;
}; 
