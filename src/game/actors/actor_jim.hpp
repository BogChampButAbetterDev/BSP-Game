#pragma once
#include "renderer/renderer.hpp"

class Jim
{
public:
    Jim() {}

    void init(Renderer* ren)
    {
        Sprite3D jim;
        jim.texId = ren->loadSpriteImage("assets/people/wizard char walk.png");
        AnimationClip idle;
        idle.frameTime = 0.15f;
        idle.addFrame({19, 18, 24, 32});
        int idleId = ren->addClip(idle);

        jim.height = 4.0f * 24.0f / 32.0f;
        jim.width = 2.0f;
        jim.pos = { 0, 0.0, 8 };
        jim.play(idleId);
        ren->addSprite(jim);
    }
}; 
