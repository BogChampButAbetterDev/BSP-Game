#pragma once
#include <vector>
#include <SDL3/SDL.h>

#include "resource_manager.hpp"
#include "anim_clip.hpp"
#include "renderer/quad2d.hpp"

struct Animation
{
    AnimationClip clip;
    AnimPlayer player;

    Animation() {}

    void setImage(const std::string& path, ResourceManager& res) 
    { 
        m_texId = res.loadSpriteTexture(path);
    }

    void setFrameTime(float time)
    {
        m_frameTime = time;
    }

    void addFrame(SDL_FRect src)
    {
        m_frames.push_back(src);
    }

    void setLooping(bool val) { m_loops = val; }

    void reset() { m_currentFrame = 0; m_timer = 0.0f; } 
    bool isFinished() const { return !m_loops && m_currentFrame >= (int)m_frames.size() - 1; }

    void update(float delta)
    {
        if (m_frameTime == 0.0f || m_frames.empty()) return;
        if (!m_loops && m_currentFrame >= (int)m_frames.size() - 1) return;

        m_timer += delta;
        if (m_timer >= m_frameTime)
        {
            m_timer = 0.0f;
            m_currentFrame++;

            if (m_currentFrame >= (int)m_frames.size())
            {
                if (m_loops) { m_currentFrame = 0; }
                else { m_currentFrame = (int)m_frames.size() - 1; }
            }
        }
    }

    Quad2D quadAt(float x, float y)
    {
        SDL_FRect s = getCurrentFrame();
        return { m_texId, s, { x, y, s.w * m_spriteScale, s.h * m_spriteScale } };
    }

    Quad2D quadAnchored(float anchorX, float anchorY)
    {
        SDL_FRect s = getCurrentFrame();
        float w = s.w * m_spriteScale, h = s.h * m_spriteScale;
        return { m_texId, s, { anchorX - w, anchorY - h, w, h } };
    }

    SDL_FRect getCurrentFrame() 
    {
        if (m_frames.empty()) return {0, 0, 0, 0};
        if (m_currentFrame < 0) 
        {
            m_currentFrame = 0;
        }
        else if (m_currentFrame >= (int)m_frames.size()) 
        {
            m_currentFrame = (int)m_frames.size() - 1;
        }

        return m_frames[m_currentFrame];
    }

    void setRenderScale(float val) { m_spriteScale = val; }

private:
    std::vector<SDL_FRect> m_frames;

    int m_texId = -1;

    int m_currentFrame = 0;

    float m_frameTime = 0.0f;
    float m_timer = 0.0f;

    float m_spriteScale = 1.0f;
    
    bool m_loops = false;
};
