#include "rasterizer.hpp"
#include "debug_view.hpp"

namespace
{
    constexpr uint32_t TRACE_HIT  = rgb(255, 60, 60);
    constexpr uint32_t TRACE_MISS = rgb(60, 255, 60);
    constexpr int      MARKER_RADIUS = 3;

    uint32_t hitColor(HitType t)
    {
        switch (t)
        {
            case HitType::WALL:    return rgb(255, 80, 80);
            case HitType::FLOOR:   return rgb(80, 255, 80);
            case HitType::CEILING: return rgb(80, 160, 255);
            case HitType::ENTITY:  return rgb(255, 238, 0);
            case HitType::NONE:    return rgb(255, 255, 255);
            default:               return rgb(160, 160, 160);
        }
    }

    void drawWorldLine(Framebuffer& buf, Vector3 from, Vector3 to, uint32_t color)
    {
        Camera* cam = buf.activeCamera;
        const float nearZ = cam->getNear();

        Vector3 a = cam->toCamSpace(from);
        Vector3 b = cam->toCamSpace(to);
        if (a.z < nearZ && b.z < nearZ) return;
        if (a.z < nearZ) a = a + (b - a) * ((nearZ - a.z) / (b.z - a.z));
        if (b.z < nearZ) b = b + (a - b) * ((nearZ - b.z) / (a.z - b.z));

        Vector2 pa = cam->projectCamSpace(a);
        Vector2 pb = cam->projectCamSpace(b);
        if (!clipLineToScreen(pa, pb)) return;

        buf.setDrawColor(color);
        drawLine(&buf, pa, pb);
    }

    void drawWorldMarker(Framebuffer& buf, Vector3 p, uint32_t color, int radius)
    {
        Camera* cam = buf.activeCamera;
        Vector3 cs = cam->toCamSpace(p);
        if (cs.z < cam->getNear()) return;

        Vector2 s = cam->projectCamSpace(cs);
        for (int dy = -radius; dy <= radius; dy++)
            for (int dx = -radius; dx <= radius; dx++)
                buf.setPixelColor((int)s.x + dx, (int)s.y + dy, color);
    }
}

void DebugRenderer::traces(Framebuffer& buf, std::span<const DebugTrace> list)
{
    if constexpr (!IS_DEBUG) return;

    for (const DebugTrace& t : list)
    {
        if (t.hit)
        {
            drawWorldLine(buf, t.start,    t.hitPoint, TRACE_HIT);
            drawWorldLine(buf, t.hitPoint, t.end,      TRACE_MISS);
            drawWorldMarker(buf, t.hitPoint, hitColor(t.type), MARKER_RADIUS);
        }
        else
        {
            drawWorldLine(buf, t.start, t.end, TRACE_MISS);
        }
    }
}

void DebugRenderer::view2D(Framebuffer& buf, const Map& map)
{
    //DebugRenderer::render(&buf, map.walls);
}
