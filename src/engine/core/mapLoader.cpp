#include "mapLoader.hpp"
#include "wall_decal.hpp"

namespace
{
    // Returns the index of `path` in the map's texture list, adding it if it's new.
    int textureIndex(Map &map, const std::string &path)
    {
        for (size_t i = 0; i < map.texturePaths.size(); i++)
        {
            if (map.texturePaths[i] == path)
                return (int)i;
        }

        map.texturePaths.push_back(path);
        return (int)map.texturePaths.size() - 1;
    }

    // Works out a decal's world position from its wall/side/u/v. False if the wall or sector is bad.
    bool placeDecalOnWall(const Map &map, Decal &d)
    {
        if (d.wall < 0 || d.wall >= (int)map.walls.size())
            return false;

        const Wall &w = map.walls[d.wall];
        float px = w.line.start.x + (w.line.end.x - w.line.start.x) * d.u;
        float pz = w.line.start.y + (w.line.end.y - w.line.start.y) * d.u;

        int sec = (d.onBackside && w.backSect >= 0) ? w.backSect : w.frontSect;
        if (sec < 0 || sec >= (int)map.sectors.size())
            return false;

        const Sector &s = map.sectors[sec];
        float floorY = s.floorHt + s.floorGrad.x * (px - s.floorOrigin.x) + s.floorGrad.y * (pz - s.floorOrigin.y);

        d.pos = {px, floorY + d.v, pz};
        d.perPixelQuadSize = 0.0f;
        return true;
    }
}

MapLoader::MapLoader(const std::string &filename)
{
    std::ifstream file(filename);
    if (file.is_open())
    {
        std::stringstream buf;

        buf << file.rdbuf();

        mapData = buf.str();

        file.close();
    }
    else
    {
        std::cerr << "Couldn't open " << filename << ".\n";
        std::cout << "Map will not load\n";
        mapData = "";
    }
}

void MapLoader::setMap(const std::string &filename)
{
    std::ifstream file(filename);
    if (file.is_open())
    {
        std::stringstream buf;

        buf << file.rdbuf();

        mapData = buf.str();

        file.close();
    }
    else
    {
        std::cerr << "Couldn't open " << filename << ".\n";
        std::cout << "Map will not load\n";
        mapData = "";
    }
}

Map MapLoader::read()
{
    if (mapData.length() <= 0)
        return {};
    int currentTexture = -1; // -1 = no TEXTURE line seen yet (flat color)

    Map out;
    std::vector<int> doorSectorIds;

    for (size_t i = 0; i < mapData.length(); i++)
    {
        unsigned char currentChar = (unsigned char)mapData[i];

        if (std::isalpha(currentChar))
        {
            std::stringstream buf;

            while (i < mapData.length() && std::isalpha((unsigned char)mapData[i]))
            {
                buf << mapData[i];
                i++;
            }

            std::string word = buf.str();

            if (word == "MAP")
            {
                m_parseState = ParseState::ExpectMapName;
            }
            else if (word == "PLAYER")
            {
                m_parseState = ParseState::ExpectPlayerPos;
                m_pendingNumbers.clear();
            }
            else if (word == "SECTOR")
            {
                m_parseState = ParseState::ExpectSectorData;
                m_pendingNumbers.clear();
            }
            else if (word == "WALL" || word == "DWALL")
            {
                m_parseState = ParseState::ExpectWallData;
                m_pendingNumbers.clear();
                m_nextDouble = (word == "DWALL"); // DWALL = visible from both sides
            }
            else if (word == "TEXTURE")
            {
                m_parseState = ParseState::None;
                m_pendingNumbers.clear();

                // Paths contain digits, dots, underscores and spaces, which the
                // tokenizer would chop up, so read the rest of the line as raw text.
                while (i < mapData.length() && (mapData[i] == ' ' || mapData[i] == '\t'))
                {
                    i++;
                }

                size_t pathStart = i;
                while (i < mapData.length() && mapData[i] != '\n' && mapData[i] != '\r')
                {
                    i++;
                }

                std::string path = mapData.substr(pathStart, i - pathStart);
                while (!path.empty() && (path.back() == ' ' || path.back() == '\t'))
                {
                    path.pop_back();
                }

                if (path.empty())
                {
                    std::cerr << "Map parse failure: TEXTURE with no path\n";
                    return {};
                }

                currentTexture = textureIndex(out, path);
            }
            else if (word == "ENTITY")
            {
                m_parseState = ParseState::None;
                m_pendingNumbers.clear();

                size_t lineStart = i;
                while (i < mapData.length() && mapData[i] != '\n' && mapData[i] != '\r')
                {
                    i++;
                }

                std::istringstream line(mapData.substr(lineStart, i - lineStart));
                EntitySpawn e;
                float x, y, z;
                if (!(line >> e.name >> x >> y >> z))
                {
                    std::cerr << "Map parse failure: bad ENTITY line\n";
                    return {};
                }
                e.pos = {x, y, z};
                out.entities.push_back(e);
            }
            else if (word == "DOOR")
            {
                m_parseState = ParseState::None;
                m_pendingNumbers.clear();

                size_t lineStart = i;
                while (i < mapData.length() && mapData[i] != '\n' && mapData[i] != '\r')
                    i++;

                std::istringstream line(mapData.substr(lineStart, i - lineStart));
                DoorSpawn d;
                if (!(line >> d.sectorId >> d.trigger >> d.speed >> d.hold)
                    || d.trigger < 0 || d.trigger > 1000)
                {
                    std::cerr << "Map parse failure: bad DOOR line: [" << line.str() << "]\n";
                    return {};
                }
                if (!(line >> d.item))
                    d.item = "none";
                out.doors.push_back(d);
            }
            else if (word == "DECAL")
            {
                m_parseState = ParseState::None;
                m_pendingNumbers.clear();

                size_t lineStart = i;
                while (i < mapData.length() && mapData[i] != '\n' && mapData[i] != '\r')
                {
                    i++;
                }

                std::istringstream line(mapData.substr(lineStart, i - lineStart));
                Decal d;
                int side = 0;
                if (!(line >> d.wall >> side >> d.u >> d.v >> d.width >> d.height))
                {
                    std::cerr << "Map parse failure: bad DECAL line\n";
                    return {};
                }
                d.onBackside = (side != 0);

                std::getline(line, d.texPath);
                size_t b = d.texPath.find_first_not_of(" \t");
                d.texPath = (b == std::string::npos) ? "" : d.texPath.substr(b);
                while (!d.texPath.empty() && (d.texPath.back() == ' ' || d.texPath.back() == '\t'))
                    d.texPath.pop_back();

                if (d.texPath.empty())
                {
                    std::cerr << "Map parse failure: DECAL with no texture path\n";
                    return {};
                }

                out.decals.push_back(d);
            }
            else if (word == "DECALENTITY")
            {
                // DECALENTITY actorName wall side u v width height [texture path]
                m_parseState = ParseState::None;
                m_pendingNumbers.clear();

                size_t lineStart = i;
                while (i < mapData.length() && mapData[i] != '\n' && mapData[i] != '\r')
                {
                    i++;
                }

                std::istringstream line(mapData.substr(lineStart, i - lineStart));
                DecalSpawn ds;
                int side = 0;
                if (!(line >> ds.name >> ds.decal.wall >> side >> ds.decal.u >> ds.decal.v >> ds.decal.width >> ds.decal.height))
                {
                    std::cerr << "Map parse failure: bad DECALENTITY line\n";
                    return {};
                }
                ds.decal.onBackside = (side != 0);

                line >> std::ws;
                if (std::isdigit(line.peek()))
                    line >> ds.doorId;

                // texture is optional: the actor can pick its own in init()
                std::getline(line, ds.decal.texPath);
                size_t b = ds.decal.texPath.find_first_not_of(" \t");
                ds.decal.texPath = (b == std::string::npos) ? "" : ds.decal.texPath.substr(b);
                while (!ds.decal.texPath.empty() && (ds.decal.texPath.back() == ' ' || ds.decal.texPath.back() == '\t'))
                    ds.decal.texPath.pop_back();

                out.decalSpawns.push_back(ds);
            }
            else if (word == "FLOORSLOPE" || word == "CEILSLOPE")
            {
                m_parseState = ParseState::ExpectSlopeData;
                m_pendingNumbers.clear();
                m_slopeCeil = (word == "CEILSLOPE");
            }
            else if (word == "SKY")
            {
                m_parseState = ParseState::ExpectSkyId;
                m_pendingNumbers.clear();
            }
            else if (word == "SKYFACE")
            {
                m_parseState = ParseState::None;
                m_pendingNumbers.clear();

                while (i < mapData.length() && (mapData[i] == ' ' || mapData[i] == '\t'))
                {
                    i++;
                }

                size_t pathStart = i;
                while (i < mapData.length() && mapData[i] != '\n' && mapData[i] != '\r')
                {
                    i++;
                }

                std::string path = mapData.substr(pathStart, i - pathStart);
                while (!path.empty() && (path.back() == ' ' || path.back() == '\t'))
                {
                    path.pop_back();
                }

                if (path.empty())
                {
                    std::cerr << "Map parse failure: SKYFACE with no path\n";
                    return {};
                }

                out.skyPaths.push_back(path);
            }
            else if (m_parseState == ParseState::ExpectMapName)
            {
                out.name = word;
                m_parseState = ParseState::None;
            }
            else
            {
                std::cout << "Unknown keyword: " << word << "\n";
            }

            i--;
        }
        else if (std::isdigit((unsigned char)mapData[i]) || mapData[i] == '-')
        {
            std::stringstream buf;

            if (mapData[i] == '-')
            {
                buf << mapData[i];
                i++;
            }

            while (i < mapData.length() && (std::isdigit((unsigned char)mapData[i]) || mapData[i] == '.'))
            {
                buf << mapData[i];
                i++;
            }

            float value = 0.0f;
            try
            {
                value = std::stof(buf.str());
            }
            catch (const std::exception &)
            {
                std::cerr << "Map parse failure due to bad number '" << buf.str() << "' at character '" << i << "\n";
                return {};
            }

            if (m_parseState == ParseState::ExpectPlayerPos)
            {
                m_pendingNumbers.push_back(value);
                if (m_pendingNumbers.size() == 3)
                {
                    out.playerPos = {m_pendingNumbers[0], m_pendingNumbers[1], m_pendingNumbers[2]};
                    m_parseState = ParseState::None;
                    m_pendingNumbers.clear();
                }
            }
            else if (m_parseState == ParseState::ExpectSectorData)
            {
                if (!parseSector(value, out))
                {
                    return {}; // error already printed
                }
            }
            else if (m_parseState == ParseState::ExpectWallData)
            {
                if (!parseWalls(value, out, currentTexture))
                {
                    return {}; // error already printed
                }
            }
            else if (m_parseState == ParseState::ExpectSlopeData)
            {
                if (!parseSlope(value, out))
                    return {};
            }
            else if (m_parseState == ParseState::ExpectSkyId)
            {
                int slot = out.slotOfSector((int)value);
                if (slot < 0)
                {
                    std::cerr << "SKY: Unknown Sector: " << value << "\n";
                    return {};
                }
                out.sectors[slot].sky = true;
                m_parseState = ParseState::None;
            }

            i--;
        }
    }

    for (size_t k = 0; k < out.decals.size(); )
    {
        if (!placeDecalOnWall(out, out.decals[k]))
        {
            std::cerr << "DECAL " << k << ": wall " << out.decals[k].wall << " doesn't exist, skipping\n";
            out.decals.erase(out.decals.begin() + k);
            continue;
        }
        k++;
    }

    for (size_t k = 0; k < out.decalSpawns.size(); )
    {
        DecalSpawn &ds = out.decalSpawns[k];
        if (!placeDecalOnWall(out, ds.decal))
        {
            std::cerr << "DECALENTITY " << ds.name << ": wall " << ds.decal.wall << " doesn't exist, skipping\n";
            out.decalSpawns.erase(out.decalSpawns.begin() + k);
            continue;
        }
        k++;
    }

    for (int id : doorSectorIds)
    {
        int slot = out.slotOfSector(id);
        if (slot < 0)
        {
            std::cerr << "DOOR: unknown sector " << id << ", skipping\n";
            continue;
        }
        Vector2 c = out.sectorCenter(slot);

        EntitySpawn e;
        e.name = "door"; // must match your registerType name
        e.pos = {c.x, out.sectors[slot].floorHt, c.y};
        out.entities.push_back(e);
    }

    return out;
}

// SECTOR id floor ceiling light
// The id is a name you choose, and walls refer to it. The loader maps it to the
// sector's slot in Map::sectors, so ids can be any order or gaps in the file.
bool MapLoader::parseSector(float value, Map &out)
{
    m_pendingNumbers.push_back(value);
    if (m_pendingNumbers.size() < 6)
        return true;

    Sector s;
    s.id = (int)m_pendingNumbers[0];
    s.floorHt = m_pendingNumbers[1];
    s.ceilingHt = m_pendingNumbers[2];
    s.light = m_pendingNumbers[3];
    s.floorTexId = (int)m_pendingNumbers[4];
    s.ceilingTexId = (int)m_pendingNumbers[5];

    if (out.sectorSlotById.count(s.id))
    {
        std::cerr << "Map parse failure: sector id " << s.id << " is defined twice\n";
        return false;
    }

    out.sectorSlotById[s.id] = (int)out.sectors.size();
    out.sectors.push_back(s);
    m_pendingNumbers.clear();
    return true;
}

// WALL x1 z1 x2 z2 frontSector backSector   (-1 = solid, no sector on that side)
// Returns false on a bad sector reference.
bool MapLoader::parseWalls(float value, Map &out, int texId)
{
    m_pendingNumbers.push_back(value);
    if (m_pendingNumbers.size() < 6)
        return true;

    Wall wall;

    wall.line.start = {m_pendingNumbers[0], m_pendingNumbers[1]}; // x1 z1
    wall.line.end = {m_pendingNumbers[2], m_pendingNumbers[3]};   // x2 z2
    wall.texId = texId;

    // The file holds sector ids. Walls store the slot in Map::sectors, so
    // drawing never needs a lookup.
    int frontId = (int)m_pendingNumbers[4];
    int backId = (int)m_pendingNumbers[5];

    wall.frontSect = out.slotOfSector(frontId);
    wall.backSect = (backId == -1) ? -1 : out.slotOfSector(backId);

    if (wall.frontSect < 0 || (backId != -1 && wall.backSect < 0))
    {
        std::cerr << "Map parse failure: wall " << out.walls.size()
                  << " uses sector id " << frontId << "/" << backId
                  << " which isn't defined above it\n";
        return false;
    }

    // Heights come from the front sector. Two-sided walls get their lower and
    // upper pieces from both sectors at draw time.
    wall.bottom = out.sectors[wall.frontSect].floorHt;
    wall.top = out.sectors[wall.frontSect].ceilingHt;

    wall.computeNormal();
    wall.doubleSided = m_nextDouble && wall.backSect < 0; // portals are already two-sided

    // u runs from length/TEX_WORLD_W at the start down to 0 at the end, so the
    // texture isn't mirrored when you face the front of the wall.
    wall.UStart = wall.line.length() / TEX_WORLD_W;
    wall.UEnd = 0.0f;

    out.walls.push_back(wall);
    m_pendingNumbers.clear();
    return true;
}

bool MapLoader::parseSlope(float value, Map &out)
{
    m_pendingNumbers.push_back(value);
    if (m_pendingNumbers.size() < 5)
        return true;

    int slot = out.slotOfSector((int)m_pendingNumbers[0]);
    if (slot < 0)
    {
        std::cerr << "Map parse Failure: slope on undefined sector\n";
        return false;
    }

    Sector &s = out.sectors[slot];
    Vector2 g = {m_pendingNumbers[1], m_pendingNumbers[2]};
    Vector2 o = {m_pendingNumbers[3], m_pendingNumbers[4]};

    if (m_slopeCeil)
    {
        s.ceilGrad = g;
        s.ceilOrigin = o;
    }
    else
    {
        s.floorGrad = g;
        s.floorOrigin = o;
    }

    m_pendingNumbers.clear();
    m_parseState = ParseState::None;
    return true;

}