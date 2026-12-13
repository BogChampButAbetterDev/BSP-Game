#include "world_renderer.hpp"

void WorldRenderer::render(Framebuffer &buf, const Map &map, const ResourceManager &res, const DirectionalLight &light)
{
    Vector3 currentPos = buf.activeCamera->getPos();
    Vector2 camPosXZ = { currentPos.x, currentPos.z };

    int camSector = findCameraSector(map, camPosXZ);
    buf.camSector = camSector;

    drawWalls(buf, map, res, light, camPosXZ, camSector);

    buf.drawSector = -1;
    drawFlats(buf, map, res, camSector);
}

int WorldRenderer::findCameraSector(const Map& map, Vector2 p)
{
    if (m_lastCamSector >= 0 && map.inSector(m_lastCamSector, p))
        return m_lastCamSector;

    int s = map.sectorAt(p);
    if (s >= 0) m_lastCamSector = s;
    return m_lastCamSector;
}

void WorldRenderer::drawWalls(Framebuffer& buf, const Map& map, const ResourceManager& res, const DirectionalLight& light, Vector2 camPos, int camSector)
{
    constexpr uint32_t UNTEXTURED = 0xFFFFFFFFu;

    m_order.clear();
    BSPTraverse(map.tree, map.tree.root, camPos, m_order);

    struct Piece { float bS, bE, tS, tE; };

    for (const Wall& w : m_order)
    {
        float side = w.line.sideOf(camPos);
        if (side == 0) continue;

        bool frontFacing = side > 0;
        bool portal      = w.backSect >= 0;
        if (!portal && !w.doubleSided && !frontFacing) continue;

        int nearIdx, farIdx;
        if (w.doubleSided && !portal) { nearIdx = w.frontSect; farIdx = -1; }
        else
        {
            nearIdx = frontFacing ? w.frontSect : w.backSect;
            farIdx  = frontFacing ? w.backSect  : w.frontSect;
        }
        buf.drawSector = nearIdx;

        Wall draw = w;
        if (!frontFacing) { std::swap(draw.UStart, draw.UEnd); draw.normal = -draw.normal; }

        const Sector& nearSec = map.sectors[nearIdx];
        float s = shade(draw.normal, light) * nearSec.light;

        Vector2 a = w.line.start, b = w.line.end;
        float nfA = nearSec.floorAt(a), nfB = nearSec.floorAt(b);
        float ncA = nearSec.ceilAt(a),  ncB = nearSec.ceilAt(b);

        Piece pieces[2];
        int pieceCount = 0;

        if (farIdx < 0)
        {
            pieces[pieceCount++] = { nfA, nfB, ncA, ncB };
        }
        else
        {
            const Sector& farSec = map.sectors[farIdx];
            float ffA = farSec.floorAt(a), ffB = farSec.floorAt(b);
            float fcA = farSec.ceilAt(a),  fcB = farSec.ceilAt(b);

            if (ffA > nfA || ffB > nfB)
                pieces[pieceCount++] = { nfA, nfB, std::max(ffA, nfA), std::max(ffB, nfB) };

            bool bothSky = nearSec.sky && farSec.sky;
            if (!bothSky && (fcA < ncA || fcB < ncB))
                pieces[pieceCount++] = { std::min(fcA, ncA), std::min(fcB, ncB), ncA, ncB };

            float obA = std::max(nfA, ffA), obB = std::max(nfB, ffB);
            float otA = std::min(ncA, fcA), otB = std::min(ncB, fcB);
            if (otA > obA || otB > obB)
                markOpening(&buf, draw, obA, obB, otA, otB, nearIdx, farIdx, camSector);
        }

        for (int i = 0; i < pieceCount; i++)
        {
            const Piece& p = pieces[i];
            if (res.hasWall(w.texId))
            {
                fillWallTextured(&buf, draw, res.fetchWallTex(w.texId), s, p.bS, p.bE, p.tS, p.tE);
            }
            else
            {
                draw.bottom = p.bS;
                draw.top    = p.tS;
                buf.setDrawColor(applyLighting(UNTEXTURED, light, draw));
                fillWall(&buf, draw);
            }
        }
    }
}

void WorldRenderer::drawFlats(Framebuffer& buf, const Map& map, const ResourceManager& res, int camSector)
{
    Camera* cam   = buf.activeCamera;
    Vector3 pos   = cam->getPos();
    Vector3 fwd   = cam->camToWorldDir({0, 0, 1});
    Vector3 right = cam->camToWorldDir({1, 0, 0});
    Vector3 up    = cam->camToWorldDir({0, 1, 0});
    const float f = (float)HALF_WID;
    const SkyBox& sky = res.fetchActiveSky();

    m_light256.resize(map.sectors.size());
    for (size_t k = 0; k < map.sectors.size(); k++)
        m_light256[k] = shadeToFixed(map.sectors[k].light);

    for (int y = 0; y < DEF_WIN_HEIGHT; y++)
    {
        float yn = (HALF_HT - (y + 0.5f)) / f;

        for (int x = 0; x < DEF_WIN_WIDTH; x++)
        {
            int i = y * DEF_WIN_WIDTH + x;
            if (buf.covered[i]) continue;

            int sec = buf.sectorAt[i];
            if (sec < 0) sec = camSector;
            if (sec < 0) continue;

            const Sector& S = map.sectors[sec];
            float xn = (x + 0.5f - HALF_WID) / f;
            Vector3 dir = fwd + right * xn + up * yn;

            auto hit = [&](float h0, Vector2 g, Vector2 o, float& denom) -> float
            {
                denom = dir.y - g.x * dir.x - g.y * dir.z;
                if (std::abs(denom) < 1e-6f) return -1.0f;
                float num = h0 + g.x * (pos.x - o.x) + g.y * (pos.z - o.y) - pos.y;
                return num / denom;
            };

            float dF, dC;
            float tf = hit(S.floorHt,   S.floorGrad, S.floorOrigin, dF);
            float tc = hit(S.ceilingHt, S.ceilGrad,  S.ceilOrigin,  dC);

            bool floorOK = tf > 0 && dF < 0;
            bool ceilOK  = tc > 0 && dC > 0;

            bool useCeil;
            if (floorOK && (!ceilOK || tf < tc))
                useCeil = false;
            else if (ceilOK)
                useCeil = true;
            else
            {
                if (S.sky) buf.pixels[i] = sky.sample(dir);
                continue;
            }

            if (useCeil && S.sky)
            {
                buf.pixels[i] = sky.sample(dir);
                continue;
            }

            float t  = useCeil ? tc : tf;
            float wx = pos.x + dir.x * t;
            float wz = pos.z + dir.z * t;

            const Texture& tex = useCeil ? res.fetchCeilTex(S.ceilingTexId) : res.fetchFloorTex(S.floorTexId);
            buf.pixels[i] = scaleColorFixed(tex.sample(wx / TEX_WORLD_H, wz / TEX_WORLD_H), m_light256[sec]);
            buf.depth[i]  = 1.0f / t;
        }
    }
}
