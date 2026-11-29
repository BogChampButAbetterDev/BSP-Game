#pragma once
#include <vector>

#include "engine/core/sprite3D.hpp"

class EntityManager
{
public:
    // mutable
    std::vector<Sprite3D>& getAllSprites() { return m_sprites; }
    // read only
    const std::vector<Sprite3D>& getAllSprites() const { return m_sprites; }

    Sprite3D getSprite(int id) const { return m_sprites.at(id); }
    void addSprite(const Sprite3D& sprite) { m_sprites.push_back(sprite); }

private:
    std::vector<Sprite3D> m_sprites;
};
