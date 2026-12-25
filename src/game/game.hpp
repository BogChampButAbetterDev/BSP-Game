#pragma once
#include <iostream>
#include "engine/core/platform.hpp"
#include "renderer/renderer.hpp"
#include "renderer/gpu_world.hpp"
#include "engine/world/camera.hpp"
#include "engine/world/player.hpp"
#include "engine/core/input.hpp"
#include "engine/core/mapLoader.hpp"
#include "engine/core/collision.hpp"
#include "engine/core/raycast.hpp"
#include "engine/world/entity_manager.hpp"
#include "engine/world/world.hpp"

#include "engine/core/sceneManager.hpp"
#include "actors/actor_jim.hpp"

#include "renderer/text_renderer.hpp"

#include "engine/bsp/bsp_build.hpp"

#include "globals/build_info.hpp"

enum class GAME_STATE
{
    NONE,
    DEBUG,
    PLAY,
    PLAY_DEBUG
};

class Game
{
public:
    Game() {}

    bool init();
    void run();
    void end();

private:
    SDL_Window* m_win = nullptr;
    SDL_GPUDevice* m_gpu = nullptr;

    SDL_GPUGraphicsPipeline* m_pipeline = nullptr;

    //SDL_Renderer* m_sdlren = nullptr;

    GpuWorld m_world;
    Camera m_cam{Vector3{0, 0, 0}};

    Renderer m_ren;

    SDL_Event event;
    bool m_running = true;

    Uint64 lastTime = 0;
    float delta = 0.0f; 

    int m_healthId = -1;
    int m_gameOverId = -1;

    ResourceManager m_resource;

    DebugTraceBuffer m_debugTraces;
    
    SceneManager m_scenes;

    TextRender m_textRen;

    GAME_STATE m_state = GAME_STATE::NONE;

    SDL_Texture* m_vignette = nullptr;

    void initLabels();
    void initVignette();
    void pollEvents();
};
