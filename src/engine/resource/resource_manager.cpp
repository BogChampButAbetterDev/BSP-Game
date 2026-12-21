#include "resource_manager.hpp"

bool ResourceManager::loadTexture(const std::string& path, Texture& out)
{
    SDL_Surface* s = SDL_LoadPNG(path.c_str());
    if (!s) { std::cerr << "Texture load failed: " << SDL_GetError() << " " << path << "\n"; return false; }

    SDL_Surface* c = SDL_ConvertSurface(s, SDL_PIXELFORMAT_ABGR8888);
    SDL_DestroySurface(s);
    if (!c) return false;

    out.width  = c->w;
    out.height = c->h;
    out.floatWidth  = (float)c->w;
    out.floatHeight = (float)c->h;
    out.pixels.resize((size_t)out.width * out.height);

    for (int y = 0; y < out.height; y++)
        std::memcpy(&out.pixels[y * out.width], (const uint8_t*)c->pixels + y * c->pitch, out.width * sizeof(uint32_t));

    SDL_DestroySurface(c);
    return true;
}

ResourceManager::ResourceManager()
{
    for (Texture* t : { &m_defTex, &m_defFloor, &m_defCeil })
    {
        t->width = 64;
        t->height = 64;
        t->floatWidth = 64.0f;
        t->floatHeight = 64.0f;
        t->pixels.resize(64 * 64);
        t->genChecker();
    }
}

int ResourceManager::loadWallTexture(const std::string &path)
{
    Texture t;
    m_wallTexts.push_back(loadTexture(path, t) ? std::move(t) : m_defTex);
    return (int)m_wallTexts.size() - 1;
}

int ResourceManager::loadSpriteTexture(const std::string &path)
{
    Texture t;
    m_spriteTexts.push_back(loadTexture(path, t) ? std::move(t) : m_defTex);
    return (int)m_spriteTexts.size() - 1;
}

bool ResourceManager::loadSky(const std::vector<std::string>& paths)
{
    if (paths.size() != NUM_SKY_FACES) return false;
    
    SkyBox tmp;

    for (int i = 0; i < NUM_SKY_FACES; i++)
        if (!loadTexture(paths[i], tmp.faces[i])) return false;

    tmp.valid = true;
    m_sky = std::move(tmp);

    return true;
}
