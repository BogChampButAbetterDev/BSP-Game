#pragma once
#include <SDL3/SDL.h>

struct Input
{
    bool w = false;
    bool a = false;
    bool s = false;
    bool d = false;
    bool arL = false;
    bool arR = false;
    bool arUp = false;
    bool arDown = false;
    bool space = false;

    bool lmb = false;
    bool rmb = false;

    float mX = 0.0f;
    float mY = 0.0f;
    float m_RX = 0.0f;
    float m_RY = 0.0f;
};

inline void pollInput(SDL_Event e, Input* in)
{
    if (e.type == SDL_EVENT_KEY_DOWN)
    {
        if (e.key.scancode == SDL_SCANCODE_W)
        {
            in->w = true;
        }
        if (e.key.scancode == SDL_SCANCODE_A)
        {
            in->a = true;
        }
        if (e.key.scancode == SDL_SCANCODE_S)
        {
            in->s = true;
        }
        if (e.key.scancode == SDL_SCANCODE_D)
        {
            in->d = true;
        }
        if (e.key.scancode == SDL_SCANCODE_SPACE)
        {
            in->space = true;
        }
        if (e.key.scancode == SDL_SCANCODE_LEFT)
        {
            in->arL = true;
        }
        if (e.key.scancode == SDL_SCANCODE_RIGHT)
        {
            in->arR = true;
        }
        if (e.key.scancode == SDL_SCANCODE_UP)
        {
            in->arUp = true;
        }
        if (e.key.scancode == SDL_SCANCODE_DOWN)
        {
            in->arDown = true;
        }
    }
    if (e.type == SDL_EVENT_KEY_UP)
    {
        if (e.key.scancode == SDL_SCANCODE_W)
        {
            in->w = false;
        }
        if (e.key.scancode == SDL_SCANCODE_A)
        {
            in->a = false;
        }
        if (e.key.scancode == SDL_SCANCODE_S)
        {
            in->s = false;
        }
        if (e.key.scancode == SDL_SCANCODE_D)
        {
            in->d = false;
        }
        if (e.key.scancode == SDL_SCANCODE_SPACE)
        {
            in->space = false;
        }
        if (e.key.scancode == SDL_SCANCODE_LEFT)
        {
            in->arL = false;
        }
        if (e.key.scancode == SDL_SCANCODE_RIGHT)
        {
            in->arR = false;
        }
        if (e.key.scancode == SDL_SCANCODE_UP)
        {
            in->arUp = false;
        }
        if (e.key.scancode == SDL_SCANCODE_DOWN)
        {
            in->arDown = false;
        }
    }
    if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN)
    {
        if (e.button.button == SDL_BUTTON_LEFT) 
        {
            in->lmb = true;
        }
        if (e.button.button == SDL_BUTTON_RIGHT) 
        {
            in->rmb = true;
        }
    }
    if (e.type == SDL_EVENT_MOUSE_BUTTON_UP)
    {
        if (e.button.button == SDL_BUTTON_LEFT) 
        {
            in->lmb = false;
        }
        if (e.button.button == SDL_BUTTON_RIGHT) 
        {
            in->rmb = false;
        }
    }
    if (e.type == SDL_EVENT_MOUSE_MOTION)
    {
        in->mX = e.motion.x;
        in->mY = e.motion.y;
        in->m_RX = e.motion.xrel;
        in->m_RY = e.motion.yrel;
    }
}
