#pragma once
#include <algorithm>
#include <limits>
#include <vector>
#include <span>

#include "collision.hpp"

#include "engine/math/vectors.hpp"
#include "engine/math/geometry.hpp"

#include "globals/build_info.hpp"

inline constexpr float DEBUG_TRACE_LIFETIME = 2.0f;

inline constexpr int MAX_STEPS = 256;

// why is this here??????? what were you thinking????????
constexpr float PROJECTILE_EYE_DIST = 1.0f;

enum class HitType
{
    NONE,
    WALL,
    FLOOR,
    CEILING,
    ENTITY
};

struct Ray
{
    float maxDist = 0.0f;
    Vector3 dir  = { 0.0f, 0.0f, 0.0f };
    Vector3 origin = { 0.0f, 0.0f, 0.0f };

    bool debugVis = false;
};

struct RayHit
{
    HitType type = HitType::NONE;
    Vector3 point{};
    float distance = 0.0f;
    int sector = -1;
    int wall = -1;
    explicit operator bool() const { return type != HitType::NONE; }
};

inline std::vector<std::vector<int>> buildSectorWalls(const std::vector<Wall>& walls, size_t sectorCount)
{
    std::vector<std::vector<int>> out(sectorCount);
    for (int i = 0; i < (int)walls.size(); i++)
    {
        const Wall& w = walls[i];
        if (w.frontSect >= 0) out[w.frontSect].push_back(i);
        if (w.backSect >= 0 && w.backSect != w.frontSect) out[w.backSect].push_back(i);
    }
    return out; 
}

inline RayHit cast(const std::vector<Wall> &walls, const std::vector<Sector> &sectors, const std::vector<std::vector<int>> &sectorWalls, const Ray &ray, int startSector)
{
    if (startSector < 0) return {};

    ray.dir.normalized();

    Vector3 o = ray.origin;
    Vector3 d = ray.dir.normalized();
    float len = ray.maxDist;

    float currentRayPos = 0;
    int lastCrossedWall = -1;

    Line rayXZ = Line({o.x, o.z}, {o.x + d.x * len, o.z + d.z * len});

    auto makeHit = [&](HitType hit, float t, int sector, int wall) -> RayHit
    {
        RayHit out;
        out.type = hit;
        out.point = {o.x + d.x * (len * t), o.y + d.y * (len * t), o.z + d.z * (len * t)};
        out.distance = t * len;
        out.sector = sector;
        out.wall = wall;
        return out;
    };

    auto posAt = [&](float t) { return Vector2(o.x + d.x * (len * t), o.z + d.z * (len * t)); };
    auto yAt = [&](float t) -> float { return o.y + d.y * (len * t); };

    int sec = startSector;

    for (int step = 0; step < MAX_STEPS; step++)
    {
        float closestWall = 1.0f;
        int hitWall = -1;

        for (int wIdx : sectorWalls[sec])
        {
            if (wIdx == lastCrossedWall) continue;
            float t, u;
            if (rayXZ.intersect(walls[wIdx].line, t, u))
            {
                if (t > currentRayPos && t < closestWall)
                {
                    closestWall = t;
                    hitWall = wIdx;
                }
            }
        }

        auto floorGap = [&](float t) -> float { return yAt(t) - sectors[sec].floorAt(posAt(t)); };
        auto ceilGap = [&](float t) -> float { return sectors[sec].ceilAt(posAt(t)) - yAt(t); }; // (-) up

        float floorCrossPoint = std::numeric_limits<float>::infinity();
        float f0 = floorGap(currentRayPos);
        float f1 = floorGap(closestWall);
        if (f0 >= 0 && f1 < 0)
            floorCrossPoint = currentRayPos + (closestWall - currentRayPos) * f0 / (f0 - f1);

        float ceilingCrossPoint = std::numeric_limits<float>::infinity();
        float c0 = ceilGap(currentRayPos);
        float c1 = ceilGap(closestWall);
        if (c0 >= 0 && c1 < 0)
            ceilingCrossPoint = currentRayPos + (closestWall - currentRayPos) * c0 / (c0 - c1);

        if (floorCrossPoint <= ceilingCrossPoint && floorCrossPoint <= closestWall)
            return makeHit(HitType::FLOOR, floorCrossPoint, sec, -1);

        if (ceilingCrossPoint < floorCrossPoint && ceilingCrossPoint <= closestWall)
        {
            if (sectors[sec].sky)
                return {};
            return makeHit(HitType::CEILING, ceilingCrossPoint, sec, -1);
        }
        
        if (hitWall < 0) return {};
        if (walls[hitWall].backSect < 0) return makeHit(HitType::WALL, closestWall, sec, hitWall);

        int other = (walls[hitWall].frontSect == sec) ? walls[hitWall].backSect : walls[hitWall].frontSect;
        Vector2 posXZ = posAt(closestWall);
        float y = yAt(closestWall);
        
        float lo  = std::max(sectors[sec].floorAt(posXZ), sectors[other].floorAt(posXZ));
        float hi = std::min(sectors[sec].ceilAt(posXZ), sectors[other].ceilAt(posXZ));

        bool skyGap = sectors[sec].sky && sectors[other].sky and y > hi;
        if ((y >= lo && y <= hi) || skyGap)
        {
            sec = other;
            lastCrossedWall = hitWall;
            currentRayPos = closestWall;
            continue;
        }
        else
        {
            return makeHit(HitType::WALL, closestWall, sec, hitWall);
        }
    }

    return {};
}

// should only know that the map exists and not entities
class RayWorld
{
public:
    RayWorld() {}

    void init(const std::vector<Wall> *walls, const std::vector<Sector> *sectors, const CollisionWorld *col)
    {
        m_walls = walls;
        m_sectors = sectors;
        m_col = col;
        m_sectorWalls = buildSectorWalls(*walls, sectors->size());
    }

    RayHit castRay(const Ray& ray) const 
    {
        if (!m_walls) return {};
        const Sector* s = m_col->sectorAt({ray.origin.x, ray.origin.z});
        int sec = s ? (int)(s - m_sectors->data()) : -1;
        return cast(*m_walls, *m_sectors, m_sectorWalls, ray, sec);
    }

private:
    const std::vector<Wall>* m_walls = nullptr;
    const std::vector<Sector>* m_sectors = nullptr;
    const CollisionWorld* m_col = nullptr;
    std::vector<std::vector<int>> m_sectorWalls;
};

struct DebugTrace
{
    Vector3 start;
    Vector3 end;
    Vector3 hitPoint;
    bool hit = false;
    HitType type = HitType::NONE;
    float life = IS_DEBUG ? DEBUG_TRACE_LIFETIME : 0.0f;
};

inline DebugTrace makeTrace(const Ray& ray, const RayHit& hit)
{
    if constexpr (IS_DEBUG)
    {
        Vector3 d = ray.dir.normalized();
        DebugTrace t;
        t.start = ray.origin;
        t.end = ray.origin + d * ray.maxDist;
        t.hit = (bool)hit;
        t.type = hit.type;
        t.hitPoint = hit.point;
        return t;
    }

    return {};
}

class DebugTraceBuffer
{
public:
    void add(const DebugTrace& t) { if constexpr (IS_DEBUG) m_traces.push_back(t); }

    void update(float dt)
    {
        std::erase_if(m_traces, [&](DebugTrace& t) { t.life -= dt; return t.life <= 0.0f; });
    }

    std::span<const DebugTrace> traces() const { return m_traces; }

private:
    std::vector<DebugTrace> m_traces;
};
