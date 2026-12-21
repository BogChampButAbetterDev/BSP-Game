#include "decal_renderer.hpp"
#include "rasterizer.hpp"
#include "globals/build_info.hpp"

constexpr int MIN_VERT_COUNT = 3;

namespace
{
    constexpr float DECAL_SURFACE_PUSH = 0.01f; // how far to push decals out of a wall so they are visible  
} 

void DecalRenderer::render(Framebuffer& buf, const std::vector<Decal>& decals, const Map& map, const ResourceManager& res, const DirectionalLight& light)
{
    Camera* cam = buf.activeCamera;
    Vector3 cp  = cam->getPos();
    Vector2 camXZ{ cp.x, cp.z };

    for (const Decal& d : decals)
    {
        if (d.wall < 0 || d.wall >= (int)map.walls.size() || d.texId < 0) continue;
        const Wall& w = map.walls[d.wall];

        bool camOnFront = w.line.sideOf(camXZ) > 0.0f;
        if (camOnFront == d.onBackside) continue;

        const Texture& tex = res.fetchSpriteTex(d.texId);

        float u0 = 0, v0 = 0, u1 = 1, v1 = 1;
        float pw = getDecalWorldSize(d, res.getAnims()).x;
        float ph = getDecalWorldSize(d, res.getAnims()).y;
        if (d.clipId >= 0)
        {
            SDL_FRect r = d.anim.rect(res.getAnims().get(d.clipId));
            u0 = r.x / tex.floatWidth;  u1 = (r.x + r.w) / tex.floatWidth;
            v0 = r.y / tex.floatHeight; v1 = (r.y + r.h) / tex.floatHeight;
            if (d.perPixelQuadSize > 0.0f) { pw = r.w * d.perPixelQuadSize; ph = r.h * d.perPixelQuadSize; }
        }

        Vector2 a = w.line.start, b = w.line.end;
        float len = (b - a).length();
        Vector2 dir = (b - a) / len;
        float s = d.u * len;
        Vector2 mid = a + dir * s;
        Vector2 n   = { -dir.y, dir.x };
        if (w.line.sideOf(mid + n) < 0.0f) n = n * -1.0f;
        if (d.onBackside) n = n * -1.0f;

        Vector2 off   = n * DECAL_SURFACE_PUSH;
        Vector2 left  = a + dir * (s - pw * 0.5f) + off;
        Vector2 right = a + dir * (s + pw * 0.5f) + off;
        float yBot = d.pos.y - ph * 0.5f;
        float yTop = d.pos.y + ph * 0.5f;

        float uL = d.onBackside ? u1 : u0;
        float uR = d.onBackside ? u0 : u1;

        ClipVertex corners[4] =
        {
            { cam->toCamSpace({left.x,  yTop, left.y }), uL, v0 },
            { cam->toCamSpace({right.x, yTop, right.y}), uR, v0 },
            { cam->toCamSpace({right.x, yBot, right.y}), uR, v1 },
            { cam->toCamSpace({left.x,  yBot, left.y }), uL, v1 },
        };

        ScreenVertex screenVerts[12];
        int count = clipProjectCorners(cam, corners, screenVerts);
        if (count < MIN_VERT_COUNT) continue;

        int sec = d.onBackside ? w.backSect : w.frontSect;
        if (sec < 0) sec = w.frontSect;
        auto normal = d.onBackside ? -w.normal : w.normal;
        float shadeF = shade(normal, light) * map.sectors[sec].light;

        fillDecalPolygon(&buf, std::span<const ScreenVertex>(screenVerts, count), tex, shadeToFixed(shadeF));
    }
}
