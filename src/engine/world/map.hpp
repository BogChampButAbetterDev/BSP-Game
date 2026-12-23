#pragma once
#include <iostream>
#include <vector>
#include <unordered_map>

#include "engine/math/geometry.hpp"
#include "engine/bsp/bsp.hpp"
#include "camera.hpp"
#include "engine/core/wall_decal.hpp"

struct EntitySpawn
{
    std::string name;   // the name registered with EntityManager::registerType
    Vector3 pos;
};

struct DoorSpawn
{
    int sectorId;
    int trigger;
    float speed;
    std::string item;

    float hold = -1.0f;
};

struct DecalSpawn
{
    std::string name; 
    int doorId = -1;
    Decal decal;
};

struct Map
{
    std::string name = "";
    Vector3 playerPos = {0, 0, 0};
    std::vector<Wall> walls;

    std::vector<Sector> sectors;

    std::vector<EntitySpawn> entities;
    std::vector<DoorSpawn> doors;
    std::vector<Decal> decals; // static decals non actors;
    std::vector<DecalSpawn> decalSpawns;

    std::unordered_map<int, int> sectorSlotById;

    int slotOfSector(int id) const
    {
        auto it = sectorSlotById.find(id);
        return it == sectorSlotById.end() ? -1 : it->second;
    }

    std::vector<std::string> texturePaths;
    std::vector<std::string> skyPaths;

    BSPTree tree;

    void onLoad(Camera& cam)
    {
        cam.setPos(playerPos);
    }

    int sectorAt(Vector2 p) const
    {
        m_parity.assign(sectors.size(), 0); 
        for (const Wall& w : walls)
        {
            if (w.backSect < 0 && w.doubleSided) continue;
            Vector2 a = w.line.start, b = w.line.end;
            if ((a.y > p.y) == (b.y > p.y)) continue;
            float x = a.x + (p.y - a.y) / (b.y - a.y) * (b.x - a.x);
            if (x <= p.x) continue;
            if (w.frontSect >= 0) m_parity[w.frontSect] ^= 1;
            if (w.backSect  >= 0) m_parity[w.backSect]  ^= 1;
        }
        for (size_t i = 0; i < m_parity.size(); i++)
            if (m_parity[i]) return (int)i;
        return -1;
    }

    bool inSector(int s, Vector2 p) const
    {
        bool inside = false;
        for (const Wall& w : walls)
        {
            if (w.backSect < 0 && w.doubleSided) continue;
            Vector2 a = w.line.start, b = w.line.end;
            if ((a.y > p.y) == (b.y > p.y)) continue;
            float x = a.x + (p.y - a.y) / (b.y - a.y) * (b.x - a.x);
            if (x <= p.x) continue;
            if (w.frontSect == s) inside = !inside;
            if (w.backSect  == s) inside = !inside;
        }
        return inside;
    }

    Vector2 sectorCenter(int slot) const
    {
        float x0 = 1e30f, x1 = -1e30f, z0 = 1e30f, z1 = -1e30f;
        bool any = false;

        for (const Wall& w : walls)
        {
            if (w.frontSect != slot && w.backSect != slot) continue;
            for (Vector2 p : { w.line.start, w.line.end })
            {
                x0 = std::min(x0, p.x); x1 = std::max(x1, p.x);
                z0 = std::min(z0, p.y); z1 = std::max(z1, p.y);
                any = true;
            }
        }
        return any ? Vector2{ (x0 + x1) * 0.5f, (z0 + z1) * 0.5f } : Vector2{};
    }

private:
    mutable std::vector<uint8_t> m_parity;
};
