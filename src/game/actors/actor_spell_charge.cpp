#include "actor_spell_charge.hpp"
#include "globals/build_info.hpp"

void SpellCharge::init(ResourceManager &res)
{
    m_res = &res;
    m_fireTex = m_res->loadSpriteTexture("assets/SpellVFX/ExplosionsAndDarts/SPRITESHEET_Files/FireCast_96x96.png");
    m_lightTex = m_res->loadSpriteTexture("assets/SpellVFX/ExplosionsAndDarts/SPRITESHEET_Files/LightCast_96.png");

    initAnimFrames();

    self.sprite.height = 1.0f * 96.0f / 96.0f;
    self.sprite.width = 2.0f;

    self.sprite.perPixelQuadSize = CHARGE_PER_PIX;

    self.solid = false;
    self.canTakeDamage = false;

    self.pos.y -= self.sprite.height * 0.5;
}

void SpellCharge::update(float dt, WorldContext &worldCtx)
{
    switch (m_spell)
    {
        case SpellType::FIREBALL:
        {
            self.sprite.texId = m_fireTex;
            if (self.sprite.clipId != m_fireChargeId) self.sprite.play(m_fireChargeId);
            break;
        }
        case SpellType::LIGHT:
        {
            self.sprite.texId = m_lightTex;
            if (self.sprite.clipId != m_lightChargeId) self.sprite.play(m_lightChargeId);
            break;
        }
        default: break;
    }
}  

void SpellCharge::setSpell(SpellType spell)
{
    m_spell = spell;
}

void SpellCharge::initAnimFrames()
{
    if (s_fireChargeId < 0 || s_lightChargeId < 0)
    {
        m_fireCharge.loops = false;
        m_fireCharge.frameTime = 0.03;
        m_fireCharge.addGrid(96, 96, 2688, 0, 28);
        s_fireChargeId = m_res->addClip(m_fireCharge);

        m_lightCharge.loops = false;
        m_lightCharge.frameTime = 0.03;
        m_lightCharge.addGrid(96, 96, 4608, 0, 28);
        s_lightChargeId = m_res->addClip(m_lightCharge);
    }

    m_fireChargeId = s_fireChargeId;
    m_lightChargeId = s_lightChargeId;
}
