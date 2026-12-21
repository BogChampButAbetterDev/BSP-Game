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

struct DecalSpawn
{
    std::string name; 
    Decal decal;
};

struct Map
{
    std::string name = "";
    Vector3 playerPos = {0, 0, 0};
    std::vector<Wall> walls;

    std::vector<Sector> sectors;

    std::vector<EntitySpawn> entities;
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

private:
    mutable std::vector<uint8_t> m_parity;
};
