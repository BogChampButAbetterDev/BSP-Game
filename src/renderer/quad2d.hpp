#pragma once 
#include <SDL3/SDL.h>

struct Quad2D
{
    int texId = 0;
    SDL_FRect src, dst;
};
