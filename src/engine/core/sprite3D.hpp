#pragma once

#include "renderer/framebuffer.hpp"
#include "renderer/rasterizer.hpp"
#include "engine/resource/anim_clip.hpp"
#include "engine/math/vectors.hpp"
#include "engine/resource/resource_manager.hpp"
#include "mapLoader.hpp"

struct Sprite3D
{
    int texId = -1;
    Vector3 pos = {};

    float height = 0.0f;
    float width = 0.0f;

    float perPixelQuadSize = 0.0f; // width/height

    int clipId = -1;
    AnimPlayer anim;

    uint32_t renderTint = 0xFFFFFFFF;

    void play(int id)
    {
        if (id == clipId) return;
        clipId = id;
        anim.reset();
    }
};

inline void updateSprites(std::vector<Sprite3D>& sprites, const AnimLibrary& lib ,float dt)
{
    for (Sprite3D& s : sprites)
    {
        if (s.clipId >= 0) s.anim.update(lib.get(s.clipId), dt);
    }
}

inline void drawSprite(Framebuffer* buf, const Sprite3D& s, Vector3 c, const ResourceManager& res, float shade)
{
    if (s.texId < 0 || s.texId >= res.spriteTexSize()) return;
    const Texture& tex = res.fetchSpriteTex(s.texId);

    SDL_FRect r;
    float worldW = s.width; float worldH = s.height;

    float u0 = 0, v0 = 0, u1 = 1, v1 = 1;
    if (s.clipId >= 0)
    {
        
        r = s.anim.rect(res.getAnims().get(s.clipId));
        if (s.perPixelQuadSize > 0.0f && s.clipId >= 0)
        {
            worldW = r.w * s.perPixelQuadSize;
            worldH = r.h * s.perPixelQuadSize;
        }

        u0 = r.x / tex.floatWidth; u1 = (r.x + r.w) / tex.floatWidth;
        v0 = r.y / tex.floatHeight; v1 = (r.y + r.h) / tex.floatHeight;
    }

    Camera* cam = buf->activeCamera;
    Vector2 p = cam->projectCamSpace(c);
    float halfW = 0.5f * worldW  * cam->getFocal() / c.z;
    float h = worldH * cam->getFocal() / c.z;

    fillDepthQuadTex(buf, (int)(p.x - halfW), (int)(p.y - h), (int)(p.x + halfW), (int)p.y, 1.0f / c.z, tex, shade, u0, v0, u1, v1, s.renderTint);
}

inline void renderSprites(Framebuffer* buf, const ResourceManager& res, const std::vector<Sprite3D> &sprites, const Map& map)
{
    Camera* cam = buf->activeCamera;

    struct Item { const Sprite3D* s; Vector3 camSpacePos; };
    std::vector<Item> items;

    for (const auto& s : sprites)
    {
        Vector3 c = cam->toCamSpace(s.pos);
        if (c.z < CLIP_NEAR) continue;
        items.push_back({&s, c});
    }

    std::sort(items.begin(), items.end(), [](const Item& a, const Item& b) { return a.camSpacePos.z > b.camSpacePos.z; });

    for (const auto& it : items)
    {
        int sec = map.sectorAt({ it.s->pos.x, it.s->pos.z });
        uint32_t light = (sec >= 0) ? shadeToFixed(map.sectors[sec].light) : shadeToFixed(1.0f);
        drawSprite(buf, *it.s, it.camSpacePos, res, light);
    }
}
