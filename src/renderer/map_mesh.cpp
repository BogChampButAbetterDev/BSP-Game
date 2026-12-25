#include "map_mesh.hpp"
#include "third_party/earcut.hpp"
#include <SDL3/SDL.h>
#include <algorithm>
#include <array>
#include <cmath>

namespace
{
    using Point = std::array<float, 2>;
    using Loop = std::vector<Point>;

    bool same(Point a, Point b) { return std::abs(a[0] - b[0]) < 1e-3f && std::abs(a[1] - b[1]) < 1e-3f;  }
    
    bool contains(const Loop& l, Point p)
    {
        bool isIn = false;
        for (size_t i = 0, j = l.size() - 1; i < l.size(); j = i++)
        {
            if ((l[i][1] > p[1]) != (l[j][1] > p[1]) && p[0] < l[i][0] + (p[1] - l[i][1]) / (l[j][1] - l[i][1]) * (l[j][0] - l[i][0]))
                isIn = !isIn;
        }

        return isIn;
    }

    std::vector<Loop> sectorLoops(const Map& map, int s)
    {
        std::vector<std::array<Point, 2>> edges;
        for (const Wall& w : map.walls)
        {
            if (w.backSect < 0 && w.doubleSided) continue;
            if ((w.frontSect == s) == (w.backSect == s)) continue;
            edges.push_back({ Point{w.line.start.x, w.line.start.y}, Point{w.line.end.x, w.line.end.y} });
        }

        std::vector<Loop> loops;
        std::vector<bool> used(edges.size(), false);
        for (size_t i = 0; i < edges.size(); i++)
        {
            if (used[i]) continue;
            used[i] = true;
            Loop loop{ edges[i][0] };
            Point cur = edges[i][1];

            while (!same(cur, loop.front()))
            {
                size_t j = 0;
                while (j < edges.size() && (used[j] || (!same(edges[j][0], cur) && !same(edges[j][1], cur)))) j++;
                if (j == edges.size()) break;
                used[j] = true;
                loop.push_back(cur);
                cur = same(edges[j][0], cur) ? edges[j][1] : edges[j][0];
            }

            if (same(cur, loop.front()) && loop.size() >= 3) loops.push_back(loop);
            else SDL_Log("Sector %d has an open outline", s);
        }
        return loops;
    }
};

std::vector<Vertex> buildMapMesh(const Map &map, DirectionalLight light)
{
    std::vector<Vertex> out;
    light.dir = light.dir.normalized();

    auto add = [&](Point p, float y, float r, float g, float b)
    {
        out.push_back({ p[0], y, p[1], r, g, b });
    };

    for (const Wall& w : map.walls)
    {
        Point a{w.line.start.x, w.line.start.y}, b{w.line.end.x, w.line.end.y};

        auto quad = [&](float bA, float bB, float tA, float tB, float c)
        {
            add(a, bA, c, c, c); add(b, bB, c, c, c); add(b, tB, c, c, c);
            add(a, bA, c, c, c); add(b, tB, c, c, c); add(a, tA, c, c, c);
        };

        auto side = [&](int nearIdx, int farIdx, bool front)
        {
            if (nearIdx < 0) return;
            const Sector& n = map.sectors[nearIdx];
            auto normal = w.normal;
            if (!front) normal = -normal;
            float c = std::min(1.0f, shade(normal, light) * n.light);

            float nfA = n.floorAt(w.line.start), nfB = n.floorAt(w.line.end);
            float ncA = n.ceilAt(w.line.start),  ncB = n.ceilAt(w.line.end);

            if (farIdx < 0) { quad(nfA, nfB, ncA, ncB, c); return; }

            const Sector& f = map.sectors[farIdx];
            float ffA = f.floorAt(w.line.start), ffB = f.floorAt(w.line.end);
            float fcA = f.ceilAt(w.line.start),  fcB = f.ceilAt(w.line.end);

            if (ffA > nfA || ffB > nfB)
                quad(nfA, nfB, std::max(ffA, nfA), std::max(ffB, nfB), c);
            if (!(n.sky && f.sky) && (fcA < ncA || fcB < ncB))
                quad(std::min(fcA, ncA), std::min(fcB, ncB), ncA, ncB, c);
        };

        if (w.backSect >= 0)
        {
            side(w.frontSect, w.backSect, true);
            side(w.backSect, w.frontSect, false);
        }
        else side(w.frontSect, -1, true);
    }

    for (int s = 0; s < (int)map.sectors.size(); s++)
    {
        const Sector& S = map.sectors[s];
        std::vector<Loop> loops = sectorLoops(map, s);

        std::vector<int> nesting(loops.size(), 0);
        for (size_t i = 0; i < loops.size(); i++)
        {
            Point mid{ (loops[i][0][0] + loops[i][1][0]) * 0.5f, (loops[i][0][1] + loops[i][1][1]) * 0.5f };
            for (size_t j = 0; j < loops.size(); j++)
                if (i != j && contains(loops[j], mid)) nesting[i]++;
        }

        for (size_t i = 0; i < loops.size(); i++)
        {
            if (nesting[i] % 2) continue;

            std::vector<Loop> poly{ loops[i] };
            for (size_t j = 0; j < loops.size(); j++)
                if (nesting[j] == nesting[i] + 1 && contains(loops[i], loops[j][0])) poly.push_back(loops[j]);

            Loop flat;
            for (const Loop& l : poly) flat.insert(flat.end(), l.begin(), l.end());
            std::vector<uint32_t> idx = mapbox::earcut<uint32_t>(poly);

            float c = std::min(1.0f, (float)S.light);
            for (uint32_t k : idx)
                add(flat[k], S.floorAt({flat[k][0], flat[k][1]}), c * 0.45f, c * 0.35f, c * 0.25f);
            if (!S.sky)
                for (uint32_t k : idx)
                    add(flat[k], S.ceilAt({flat[k][0], flat[k][1]}), c * 0.25f, c * 0.3f, c * 0.45f);
        }
    }
    return out;
}