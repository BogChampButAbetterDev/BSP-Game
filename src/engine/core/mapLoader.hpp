#pragma once
#include <iostream>
#include <fstream>
#include <vector>
#include <sstream>
#include <string>

#include "../world/map.hpp"

enum class ParseState
{
    None,
    ExpectMapName,
    ExpectPlayerPos,
    ExpectSectorData,
    ExpectWallData,
    ExpectSlopeData,
    ExpectSkyId
};

class MapLoader
{
public:
    MapLoader() {}
    MapLoader(const std::string& filename);

    void setMap(const std::string& filename);

    Map read();

private:
    ParseState m_parseState = ParseState::None;

    std::string mapData = "";

    std::vector<float> m_pendingNumbers;
    bool m_nextDouble = false;   // set by the DWALL keyword

    bool m_slopeCeil = false;

    bool parseSector(float value, Map& out);
    bool parseWalls(float value, Map& out, int texId);
    bool parseSlope(float value, Map& out);
};
