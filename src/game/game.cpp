#include "game.hpp"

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

    lastTime = SDL_GetTicks();

    return true;
}

void Game::run()
{
    m_ml = MapLoader("maps/Highlands.lvl");
    m_map = m_ml.read();
    m_ren.loadTextures(m_map.texturePaths);
    m_ren.loadSkyFaces(m_map.skyPaths);
    m_map.tree = buildBSP(m_map.walls);

    m_play = Player({0, 0, 0}, m_sdlren);

    m_world = CollisionWorld(&m_map.tree, &m_map.sectors);
    m_play.setWorld(&m_world);
    m_rayWorld.init(&m_map.walls, &m_map.sectors, &m_world);
    m_play.setRayWorld(&m_rayWorld);

    m_map.onLoad(m_play.getCam());
    m_play.snapToFloor();

    DirectionalLight light =
    {
        .dir = {0.8f, 0.3f, 0.5f}
    };
    m_ren.regLight(light);

    m_ren.getBuf()->setActiveCamera(&m_play.getCam());

    Jim j;
    j.init(&m_ren);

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

        m_ren.updateSprites(delta);
        m_play.update(delta);

        SDL_SetRenderDrawColor(m_sdlren, 0, 0, 0, 255);
        SDL_RenderClear(m_sdlren);
        m_ren.beginRender();

        if constexpr (IS_DEBUG)
        {
            if (m_state == GAME_STATE::PLAY_DEBUG)
                m_ren.renderMapDBGCLR(m_map);
            else if (m_state == GAME_STATE::DEBUG)
                m_ren.render2DView(m_map);
            else
            {
                m_ren.renderMap(m_map);
                m_ren.renderDebugTraces(m_play.getTraces());
            }
        }
        else
            m_ren.renderMap(m_map);

        m_ren.endRender();

        m_play.render();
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
        if ((event.type == SDL_EVENT_KEY_DOWN) && (event.key.scancode == SDL_SCANCODE_1))
        {
            m_state = GAME_STATE::PLAY_DEBUG;
        }
        if ((event.type == SDL_EVENT_KEY_DOWN) && (event.key.scancode == SDL_SCANCODE_2))
        {
            m_state = GAME_STATE::DEBUG;
        }
        if ((event.type == SDL_EVENT_KEY_DOWN) && (event.key.scancode == SDL_SCANCODE_3))
        {
            m_state = GAME_STATE::PLAY;
        }

        pollInput(event, &m_play.getCam().in);
    }
}

void Game::end()
{
    Platform::destroy_renderer(m_sdlren);
    Platform::destroy_window(m_win);
    Platform::shutdown();
}
