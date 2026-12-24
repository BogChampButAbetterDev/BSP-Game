#include "game.hpp"
#include "actors/actor_nerdFace_test.hpp"
#include "actors/actor_fire_projectile.hpp"
#include "actors/actor_door.hpp"
#include "globals/factory_names.hpp"
#include "renderer/decal_renderer.hpp"
#include "engine/core/wall_decal.hpp"

#include "engine/core/scene.hpp"
#include "engine/core/sceneManager.hpp"

bool Game::init()
{
    if (!Platform::init()) { return false; }

    m_win = Platform::create_window(DEF_WIN_WIDTH, DEF_WIN_HEIGHT);
    if (!m_win) { return false; }

    m_sdlren = Platform::create_renderer(m_win);
    if (!m_sdlren) 
    { 
        if (m_win) 
        {
            Platform::destroy_window(m_win);
        } 
        return false; 
    }

    m_ren = Renderer(m_sdlren);

    m_textRen.init();

    lastTime = SDL_GetTicks();

    return true;
}

void Game::run()
{
    m_scenes = SceneManager(&m_resource, m_sdlren, &m_ren, &m_debugTraces);
    m_scenes.loadScene("maps/Highlands.lvl");

    DirectionalLight light =
    {
        .dir = {0.8f, 0.3f, 0.5f}
    };
    m_ren.setLight(light);
    m_ren.getBuf().setActiveCamera(&m_scenes.getCurrentSceneCtx()->player.getCam());

    Uint32 frameCount = 0;
    Uint64 lastFpsUpdateTime = SDL_GetTicks(); 
    char title_buf[64];

    m_state = GAME_STATE::PLAY;

    SDL_FRect dst{400.0f, 300.0f, 400.0f, 250.0f};

    TextLabel gameOver;
    gameOver.size = 64.0f;
    gameOver.text = "Game Over";
    gameOver.color = {255, 0, 0, 255};
    gameOver.outlinePx = 10.0f;
    gameOver.hide = true;
    gameOver.dst = dst;

    if (!m_textRen.setFont("assets/fonts/CannedPixels.ttf", gameOver.size, gameOver))
        std::cerr << "error setting font\n";

    m_textRen.setTexture(m_sdlren, gameOver);
    if (gameOver.tex)
    {
        float w = 0.0f, h = 0.0f;
        SDL_GetTextureSize(gameOver.tex, &w, &h);
        dst.w = w;
        dst.h = h;
    }
    m_textRen.addLabel(gameOver);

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

        m_scenes.updateScene(delta);

        if constexpr (IS_DEBUG) m_debugTraces.update(delta);

        SDL_SetRenderDrawColor(m_sdlren, 0, 0, 0, 255);
        SDL_RenderClear(m_sdlren);

        m_ren.begin();

        if constexpr (IS_DEBUG)
        {
            m_ren.renderWorld(map, m_resource);
            DecalRenderer::render(m_ren.getBuf(), scene->entities.getAllDecals(), map, m_resource, light);
            m_ren.renderAllSprites(map, m_resource, scene->entities.getAllSprites());
            m_ren.renderTraces(m_debugTraces.traces());
        }
        else
        {
            m_ren.renderWorld(map, m_resource);
            DecalRenderer::render(m_ren.getBuf(), scene->entities.getAllDecals(), map, m_resource, light);
            m_ren.renderAllSprites(map, m_resource, scene->entities.getAllSprites());
        }

        m_ren.end();

        m_scenes.getCurrentSceneCtx()->player.render();

        m_textRen.render(m_sdlren);

        SDL_RenderPresent(m_sdlren);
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
    Platform::destroy_renderer(m_sdlren);
    Platform::destroy_window(m_win);
    Platform::shutdown();
}
