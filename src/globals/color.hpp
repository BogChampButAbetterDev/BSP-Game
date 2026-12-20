#pragma once
#include <cstdint>
#include <algorithm>

struct Color
{
    uint8_t r = 0;  
    uint8_t g = 0; 
    uint8_t b = 0;   
};

// 0xAABBGGRR
constexpr uint32_t rgb(uint8_t r, uint8_t g, uint8_t b)
{
    return 0xFF000000u | (uint32_t(b) << 16) | (uint32_t(g) << 8) | r;
}

constexpr uint32_t argb(uint8_t a, uint8_t r, uint8_t g, uint8_t b)
{
    return 0x00000000u | (uint32_t(a) << 24) | (uint32_t(b) << 16) | (uint32_t(g) << 8) | r;
}

constexpr Color unpackRGB(uint32_t color)
{
    Color out;
    out.r = (uint8_t)(color & 0x000000FFu);
    out.g = (uint8_t)((color >> 8) & 0xFFu);
    out.b = (uint8_t)((color >> 16) & 0xFFu); 
    return out;
}

inline uint32_t debugColor(int i)
{
    return rgb(60 + (i * 37) % 195, 60 + (i * 71) % 195, 60 + (i * 113) % 195);
}

// slow
inline uint32_t scaleColor(uint32_t color, float s)
{
    Color c = unpackRGB(color);

    uint8_t r = (uint8_t)std::clamp(c.r * s, 0.0f, 255.0f);
    uint8_t g = (uint8_t)std::clamp(c.g * s, 0.0f, 255.0f);
    uint8_t b = (uint8_t)std::clamp(c.b * s, 0.0f, 255.0f);

    return rgb(r, g, b);
}

inline uint32_t shadeToFixed(float s)
{
    return (uint32_t)(std::clamp(s, 0.0f, 1.0f) * 256.0f + 0.5f);
}

inline uint32_t scaleColorFixed(uint32_t c, uint32_t shade256)
{
    uint32_t rb = (((c & 0x00FF00FFu) * shade256) >> 8) & 0x00FF00FFu;
    uint32_t g = (((c & 0x0000FF00u) * shade256) >> 8) & 0x0000FF00u;
    return (c & 0xFF000000) | rb | g;
}

inline uint32_t modulateColor(uint32_t c, uint32_t tint)
{
    uint32_t a = (((c >> 24) & 0xFFu) * ((tint >> 24) & 0xFFu) + 127u) / 255u;
    uint32_t r = (((c >> 16) & 0xFFu) * ((tint >> 16) & 0xFFu) + 127u) / 255u;
    uint32_t g = (((c >>  8) & 0xFFu) * ((tint >>  8) & 0xFFu) + 127u) / 255u;
    uint32_t b = (( c        & 0xFFu) * ( tint        & 0xFFu) + 127u) / 255u;
    return (a << 24) | (r << 16) | (g << 8) | b;
}
