#include "actor_nerdFace_test.hpp"
#include "globals/build_info.hpp"

void NerdFace::init(ResourceManager &res)
{
    m_res = &res;

    self.decal.texId = m_res->loadSpriteTexture("assets/decals/Nerd.png");

    self.decal.width  = 2.0f;
    self.decal.height = 2.0f * 57.0f / 53.0f;
    self.decal.perPixelQuadSize = NERD_PER_PIXEL;

    self.canTakeDamage = false;

    initAnimFrames();

    self.decal.play(m_defaultId);
}

void NerdFace::update(float dt, WorldContext &worldCtx)
{
    if (self.decal.clipId == m_interactId)
    {
        m_angryTimer -= dt;
        if (m_angryTimer <= 0.0f)
        {
            m_angryTimer = 0.0f;
            self.decal.play(m_defaultId);
        }
    }
}

void NerdFace::onInteract()
{
    if (self.decal.clipId == m_defaultId) 
        self.decal.play(m_interactId);
    
    m_angryTimer = m_angryMaxTime;
}

void NerdFace::initAnimFrames()
{
    m_default.frameTime = 0.1f;
    m_default.loops = false;
    m_default.addFrame({6, 5, 53, 57});
    m_defaultId = m_res->addClip(m_default);

    m_interact.frameTime = 0.1f;
    m_interact.loops = false;
    m_interact.addFrame({70, 5, 53, 57});
    m_interactId = m_res->addClip(m_interact);
}
