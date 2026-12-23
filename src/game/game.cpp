#include "game.hpp"
#include "actors/actor_nerdFace_test.hpp"
#include "actors/actor_fire_projectile.hpp"
#include "actors/actor_door.hpp"
#include "globals/factory_names.hpp"
#include "renderer/decal_renderer.hpp"
#include "engine/core/wall_decal.hpp"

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
    m_ml = MapLoader("maps/doors.lvl");
    m_map = m_ml.read();
    m_resource.loadSky(m_map.skyPaths);
    for (const std::string& p : m_map.texturePaths)
        m_resource.loadWallTexture(p);

    m_map.tree = buildBSP(m_map.walls);

    m_entities = EntityManager(m_map.walls, m_resource.getAnims());

    m_play = Player({0, 0, 0}, m_sdlren, m_debugTraces, &m_entities, &m_resource);

    m_world = CollisionWorld(&m_map.tree, &m_map.sectors);
    m_play.setWorld(&m_world);
    m_rayWorld.init(&m_map.walls, &m_map.sectors, &m_world);
    m_play.setRayWorld(&m_rayWorld);

    m_map.onLoad(m_play.getCam());
    m_play.snapToFloor();
 
    m_worldCtx.map = &m_map;
    m_worldCtx.collision = &m_world;
    m_worldCtx.rays = &m_rayWorld;
    m_worldCtx.entities = &m_entities;
    m_worldCtx.player = &m_play;

    DirectionalLight light =
    {
        .dir = {0.8f, 0.3f, 0.5f}
    };
    m_ren.setLight(light);

    m_ren.getBuf().setActiveCamera(&m_play.getCam());

    m_entities.registerType<Jim>(JIM_FACTORY);
    m_entities.registerType<NerdFace>(NERD_FACTORY);
    m_entities.registerType<FireProjectile>(FIRE_PROJECTILE_FACTORY);
    m_entities.registerType<Door>(DOOR_FACTORY);

    for (const EntitySpawn& e : m_map.entities)
    {
        if (!m_entities.spawn(e.name, m_resource, e.pos))
            std::cerr << "Unknown entity name: " << e.name;
    }

    for (const DoorSpawn& d : m_map.doors)
    {
        int slot = m_map.slotOfSector(d.sectorId);
        if (slot < 0) continue;
        Vector2 c = m_map.sectorCenter(slot);
        Vector3 pos = {c.x, m_map.sectors[slot].floorHt, c.y};

        Door* door = dynamic_cast<Door*>(m_entities.spawn(DOOR_FACTORY, m_resource, pos));
        if (!door) 
        {
            std::cerr << "Failed door spawn. " << d.sectorId << "\n";
            continue;
        }
        door->configure(d);
        door->completeSetup(&m_map);

        m_entities.doorBySector[slot] = door->self.id;
    }

    for (const DecalSpawn& d : m_map.decalSpawns)
    {
        Actor* a = m_entities.spawnDecal(d.name, m_resource, d.decal);
        if (!a)
            std::cerr << "Unknown entity type in map: " << d.name << "\n";
        else
            a->doorSectorTarget = m_map.slotOfSector(d.doorId);
    }

    LOG(m_map.decals.size());
    for (Decal& d : m_map.decals)
        d.texId = m_resource.loadSpriteTexture(d.texPath);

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

        m_entities.updateEntities(delta, m_resource.getAnims(), m_worldCtx);
        m_play.update(delta);

        if constexpr (IS_DEBUG) m_debugTraces.update(delta);

        SDL_SetRenderDrawColor(m_sdlren, 0, 0, 0, 255);
        SDL_RenderClear(m_sdlren);

        m_ren.begin();

        if constexpr (IS_DEBUG)
        {
            m_ren.renderWorld(m_map, m_resource);
            DecalRenderer::render(m_ren.getBuf(), m_entities.getAllDecals(), m_map, m_resource, light);
            m_ren.renderAllSprites(m_map, m_resource, m_entities.getAllSprites());
            m_ren.renderTraces(m_debugTraces.traces());
        }
        else
        {
            m_ren.renderWorld(m_map, m_resource);
            DecalRenderer::render(m_ren.getBuf(), m_entities.getAllDecals(), m_map, m_resource, light);
            m_ren.renderAllSprites(m_map, m_resource, m_entities.getAllSprites());
        }

        m_ren.end();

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
