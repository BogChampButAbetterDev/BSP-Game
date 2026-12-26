#pragma once 
#include <SDL3/SDL.h>

struct Quad2D
{
    int texId = 0;
    SDL_FRect src, dst;
};

inline Quad2D flipX(Quad2D q) { q.src.x += q.src.w; q.src.w = -q.src.w; return q; }
inline Quad2D flipY(Quad2D q) { q.src.y += q.src.h; q.src.h = -q.src.h; return q; }
