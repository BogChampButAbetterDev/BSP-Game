#include "game.hpp"
#include "actors/actor_nerdFace_test.hpp"
#include "actors/actor_fire_projectile.hpp"
#include "actors/actor_door.hpp"
#include "globals/factory_names.hpp"
#include "engine/core/wall_decal.hpp"

#include "engine/core/scene.hpp"
#include "engine/core/sceneManager.hpp"

#include "engine/core/shader.hpp"

inline constexpr float GMOV_TEXT_SIZE = 64.0f;
inline constexpr float GMOV_MARGIN    = 72.0f;

inline constexpr float GMOV_ANCHOR_X = GMOV_MARGIN;
inline constexpr float GMOV_ANCHOR_Y = DEF_WIN_HEIGHT - GMOV_MARGIN - GMOV_TEXT_SIZE;

using namespace Shader;

bool Game::init()
{
    if (!Platform::init()) { return false; }

    m_win = Platform::create_window(DEF_WIN_WIDTH, DEF_WIN_HEIGHT);
    if (!m_win) { return false; }

    m_gpu = Platform::create_gpu_device(m_win);
    if (!m_gpu) { return false; }

    //m_ren = Renderer(m_sdlren);

    // if (m_textRen.init())
    //     initLabels();
    
    // initVignette();

    lastTime = SDL_GetTicks();

    return true;
}

void Game::run()
{
    DirectionalLight light =
    {
        .dir = {0.8f, 0.3f, 0.5f}
    };

    if (!m_world.init(m_gpu, m_win)) 
    {
        SDL_Log("world init failed: %s", SDL_GetError());
        return;
    }
    if (!m_text.init(m_gpu)) 
    { 
        SDL_Log("Text init failed: %s", SDL_GetError()); 
        return; 
    }

    m_healthId   = m_text.add("", 64, 0.0f, 1.0f, 24, -24);       // bottom left
    m_gameOverId = m_text.add("Game Over", 64, 0.5f, 0.5f, 0, 0); // center
    if (m_healthId < 0 || m_gameOverId < 0) { SDL_Log("Font load failed: %s", SDL_GetError()); return; }

    m_scenes = SceneManager(&m_resource, &m_world, m_gpu, &m_debugTraces, m_healthId, light);
    m_scenes.loadScene("maps/Highlands.lvl");

    Uint32 frameCount = 0;
    Uint64 lastFpsUpdateTime = SDL_GetTicks(); 
    char title_buf[64];

    m_state = GAME_STATE::PLAY;

    if constexpr (IS_DEMO)
        SDL_SetWindowTitle(m_win, "Wizard Detective - DEMO");
    else if constexpr (IS_RELEASE)
        SDL_SetWindowTitle(m_win, "Wizard Detective");

    while (m_running)
    {
        frameCount++;

        Uint64 currentTime = SDL_GetTicks();
        delta = (float)(currentTime - lastTime) / 1000.0f;
        lastTime = currentTime;

        if constexpr (IS_DEBUG)
        {
            if (currentTime - lastFpsUpdateTime >= 1000)
            {
                snprintf(title_buf, sizeof(title_buf), "BSP Renderer | FPS: %u", frameCount);
                SDL_SetWindowTitle(m_win, title_buf);

                frameCount = 0;
                lastFpsUpdateTime = currentTime;
            }
        }

        pollEvents(); 

        Scene* scene = m_scenes.getCurrentSceneCtx();
        const Map& map = scene->map;

        bool dead = scene->player.isDead();
        if (!dead) m_scenes.updateScene(delta);
        if (!m_world.syncMap(m_gpu, map, m_resource, light))
            SDL_Log("Map update failed: %s", SDL_GetError());

        // m_textRen.getLabel(m_gameOverId).hide = !dead;

        // if constexpr (IS_DEBUG) m_debugTraces.update(delta);

        SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(m_gpu);
        if (!cmd)
        {
            LOG("Failed to gain command buffer: " << SDL_GetError());
            return;
        }

        SDL_GPUTexture* screen = nullptr;
        Uint32 w = 0, h = 0;
        if (SDL_WaitAndAcquireGPUSwapchainTexture(cmd, m_win, &screen, &w, &h) && screen)
        {  
            m_world.uploadSprites(m_gpu, cmd, map, m_resource, scene->entities.getAllSprites(), scene->player.getCam());
            m_world.uploadDecals(m_gpu, cmd, map, m_resource, scene->entities.getAllDecals(), scene->player.getCam(), light);
            m_text.setText(m_healthId, "HP: " + std::to_string(int(scene->player.getHealth())));
            m_text.get(m_gameOverId).hide = !scene->player.isDead();
            m_world.uploadHud(m_gpu, cmd, m_resource, scene->player.getQuads(), m_text.items(), scene->player.getDamageFlash());
            m_world.draw(m_gpu, cmd, screen, w, h, scene->player.getCam());
        }

        SDL_SubmitGPUCommandBuffer(cmd);

        // m_ren.begin();

        // if constexpr (IS_DEBUG)
        // {
        //     m_ren.renderWorld(map, m_resource);
        //     DecalRenderer::render(m_ren.getBuf(), scene->entities.getAllDecals(), map, m_resource, light);
        //     m_ren.renderAllSprites(map, m_resource, scene->entities.getAllSprites());
        //     m_ren.renderTraces(m_debugTraces.traces());
        // }
        // else
        // {
        //     m_ren.renderWorld(map, m_resource);
        //     DecalRenderer::render(m_ren.getBuf(), scene->entities.getAllDecals(), map, m_resource, light);
        //     m_ren.renderAllSprites(map, m_resource, scene->entities.getAllSprites());
        // }

        // m_ren.end();

        // m_scenes.getCurrentSceneCtx()->player.render();

        // float flash = scene->player.getDamageFlash();
        // if (m_vignette && flash > 0.0f)
        // {
        //     SDL_SetTextureAlphaModFloat(m_vignette, flash);
        //     SDL_RenderTexture(m_sdlren, m_vignette, nullptr, nullptr);  // full screen
        // }

        // m_textRen.render(m_sdlren);
    }
}

void Game::pollEvents()
{
    while (SDL_PollEvent(&event))
    {
        switch (event.type)
        {
            case SDL_EVENT_QUIT:
                m_running = false;
                break;
        }

        if ((event.type == SDL_EVENT_KEY_DOWN) && (event.key.scancode == SDL_SCANCODE_ESCAPE))
        {
            m_running = false;
        }

        if constexpr (IS_DEBUG)
        {
            if ((event.type == SDL_EVENT_KEY_DOWN) && (event.key.scancode == SDL_SCANCODE_1))
            {
                m_scenes.requestSceneChange("maps/doors.lvl");
            }
            if ((event.type == SDL_EVENT_KEY_DOWN) && (event.key.scancode == SDL_SCANCODE_2))
            {
                m_scenes.requestSceneChange("maps/Highlands.lvl");
            }
            if ((event.type == SDL_EVENT_KEY_DOWN) && (event.key.scancode == SDL_SCANCODE_R))
            {
                m_scenes.requestSceneReload();
            }
        }
        pollInput(event, &m_scenes.getCurrentSceneCtx()->player.getCam().in);
    }
}

void Game::end()
{
    //Platform::destroy_renderer(m_sdlren);
    m_text.destroy();
    m_world.destroy(m_gpu);
    m_text.destroy();
    Platform::destroy_gpu_device(m_gpu, m_win);
    Platform::destroy_window(m_win);
    Platform::shutdown();
}
