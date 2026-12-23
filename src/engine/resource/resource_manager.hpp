#pragma once
#include <iostream>
#include <vector>
#include <cstring>
#include "anim_clip.hpp"
#include "texture.hpp"
#include "engine/world/sky.hpp"

class ResourceManager
{
public:
    ResourceManager();

    int  loadWallTexture(const std::string& path);
    int  loadSpriteTexture(const std::string& path);
    bool loadSky(const std::vector<std::string>& six);
    int  addClip(AnimationClip c) { return m_anims.add(std::move(c)); }

    bool hasWall(int id) const { return id >= 0 && id < (int)m_wallTexts.size(); }
    const Texture& fetchWallTex(int id) const   { return m_wallTexts[id]; }
    const Texture& fetchFloorTex(int id) const { return hasWall(id) ? m_wallTexts[id] : m_defFloor; }
    const Texture& fetchCeilTex(int id) const  { return hasWall(id) ? m_wallTexts[id] : m_defCeil; }
    const Texture& fetchSpriteTex(int id) const { return m_spriteTexts[id]; }
    const SkyBox&  fetchActiveSky() const { return m_sky; }
    const AnimLibrary& getAnims() const { return m_anims; }

    int wallTexSize() const { return (int)m_wallTexts.size(); }
    int spriteTexSize() const { return (int)m_spriteTexts.size(); }

    void clearTexCache() 
    {
        m_wallTexts.clear();
        m_spriteTexts.clear();
    }

    Texture m_defTex, m_defFloor, m_defCeil;

private:
    static bool loadTexture(const std::string& path, Texture& out);
    std::vector<Texture> m_wallTexts, m_spriteTexts;
    SkyBox m_sky;
    AnimLibrary m_anims;
};
