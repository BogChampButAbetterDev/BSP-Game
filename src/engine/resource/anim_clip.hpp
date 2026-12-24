#pragma once
#include <SDL3/SDL.h>
#include <vector>
#include <algorithm>

struct AnimationClip
{
    std::vector<SDL_FRect> frames;
    float frameTime = 0.1f;
    bool loops = true;

    void addFrame(SDL_FRect rect) { frames.push_back(rect); }

    void addGrid(int frameW, int frameH, int texW, int first, int count)
    {
        if (frameW <= 0 || frameH <= 0 || texW < frameW) return;
        int cols = texW / frameW;
        for (int i = first; i < first + count; i++)
        {
            frames.push_back({ (float)((i % cols) * frameW), (float)((i / cols) * frameH), (float)frameW, (float)frameH });
        }
    }

    void clear() { frames.clear(); }
};

struct AnimPlayer
{
    int frame = 0;
    float timer = 0.0f;

    void reset() { frame = 0; timer = 0.0f; }
    bool finished(const AnimationClip& c) const { return !c.loops && frame >= ((int)c.frames.size() - 1); }

    bool reachedFrame(int frameNum) const { return frame >= frameNum; }

    void update(const AnimationClip& c, float delta)
    {
        if (c.frames.empty() || c.frameTime <= 0.0f) return;
        if (finished(c)) return;

        timer += delta;
        while (timer >= c.frameTime)
        {
            timer -= c.frameTime;
            frame++;
            if (frame >= (int)c.frames.size())
            {
                if (c.loops) frame = 0;
                else { frame = (int)c.frames.size() - 1; timer = 0.0f; break; }
            }
        }
    }

    SDL_FRect rect(const AnimationClip& c) const 
    {
        if (c.frames.empty()) return {0, 0, 0, 0};
        int i = std::clamp(frame, 0, (int)c.frames.size() - 1);
        return c.frames[i];
    }
};

struct AnimLibrary
{
    std::vector<AnimationClip> clips;
    int add(AnimationClip c) { clips.push_back(std::move(c)); return (int)(clips.size() - 1); }
    const AnimationClip& get(int id) const { return clips.at(id); }
};
