#include "sceneManager.hpp"
#include "scene.hpp"
#include "globals/factory_names.hpp"
#include "game/actors/actor_door.hpp"
#include "game/actors/actor_fire_projectile.hpp"
#include "game/actors/actor_light_projectile.hpp"
#include "game/actors/actor_jim.hpp"
#include "game/actors/actor_nerdFace_test.hpp"
#include "renderer/gpu_world.hpp"

// hey i think im getting the hang of this c++ stuff :)
void safeCode()
{
    int num = 3;
    int* ptr = &num;
    ptr = nullptr;
    std::cout << *ptr;
}

SceneManager::SceneManager() = default;
SceneManager::~SceneManager() = default;
SceneManager& SceneManager::operator=(SceneManager&&) noexcept = default;

SceneManager::SceneManager(ResourceManager *res, GpuWorld* wrl, SDL_GPUDevice* gpu, DebugTraceBuffer* dbg, int playerHUDId, DirectionalLight& light)
{
    m_resource = res;
    m_wrl = wrl;
    m_gpu = gpu;
    m_light = light;
    m_debugTraces = dbg;
    m_pHudId = playerHUDId;
}

void SceneManager::loadScene(const std::string &mapName)
{
    m_state = SceneStates::LOAD;

    m_ml.setMap(mapName);
    m_currentMapName = mapName;
    m_currentScene = std::make_unique<Scene>();
    m_currentScene->map = m_ml.read();

    m_resource->loadSky(m_currentScene->map.skyPaths);
    for (const std::string& p : m_currentScene->map.texturePaths)
        m_resource->loadWallTexture(p);

    m_currentScene->map.tree = buildBSP(m_currentScene->map.walls);

    m_currentScene->player = Player({0, 0, 0}, *m_debugTraces, &m_currentScene->entities, m_resource, m_pHudId);

    m_currentScene->world = CollisionWorld(&m_currentScene->map.tree, &m_currentScene->map.sectors);

    m_currentScene->player.setWorld(&m_currentScene->world);
    m_currentScene->rayWorld.init(&m_currentScene->map.walls, &m_currentScene->map.sectors, &m_currentScene->world);
    m_currentScene->player.setRayWorld(&m_currentScene->rayWorld);

    m_currentScene->map.onLoad(m_currentScene->player.getCam());
    m_currentScene->player.snapToFloor();

    m_currentScene->worldCtx.map = &m_currentScene->map;
    m_currentScene->worldCtx.collision = &m_currentScene->world;
    m_currentScene->worldCtx.rays = &m_currentScene->rayWorld;
    m_currentScene->worldCtx.entities = &m_currentScene->entities;
    m_currentScene->worldCtx.player = &m_currentScene->player;

    m_currentScene->entities.registerType<Jim>(JIM_FACTORY);
    m_currentScene->entities.registerType<NerdFace>(NERD_FACTORY);
    m_currentScene->entities.registerType<FireProjectile>(FIRE_PROJECTILE_FACTORY);
    m_currentScene->entities.registerType<LightProjectile>(LIGHT_PROJECTILE_FACTORY);
    m_currentScene->entities.registerType<Door>(DOOR_FACTORY);

    m_currentScene->entities.setWalls(m_currentScene->map.walls);
    m_currentScene->entities.setAnims(m_resource->getAnims());

    for (const EntitySpawn& e : m_currentScene->map.entities)
    {
        if (!m_currentScene->entities.spawn(e.name, *m_resource, e.pos))
            std::cerr << "Unknown entity name: " << e.name;
    }

    for (const DoorSpawn& d : m_currentScene->map.doors)
    {
        int slot = m_currentScene->map.slotOfSector(d.sectorId);
        if (slot < 0) continue;
        Vector2 c = m_currentScene->map.sectorCenter(slot);
        Vector3 pos = {c.x, m_currentScene->map.sectors[slot].floorHt, c.y};

        Door* door = dynamic_cast<Door*>(m_currentScene->entities.spawn(DOOR_FACTORY, *m_resource, pos));
        if (!door) 
        {
            std::cerr << "Failed door spawn. " << d.sectorId << "\n";
            continue;
        }
        door->configure(d);
        door->completeSetup(&m_currentScene->map);

        m_currentScene->entities.doorBySector[slot] = door->self.id;
    }

    for (const DecalSpawn& d : m_currentScene->map.decalSpawns)
    {
        Actor* a = m_currentScene->entities.spawnDecal(d.name, *m_resource, d.decal);
        if (!a)
            std::cerr << "Unknown entity type in map: " << d.name << "\n";
        else
            a->doorSectorTarget = m_currentScene->map.slotOfSector(d.doorId);
    }
    
    for (Decal& d : m_currentScene->map.decals)
        d.texId = m_resource->loadSpriteTexture(d.texPath);
    
    m_wrl->setMap(m_gpu, m_currentScene->map, *m_resource, m_light);
    m_state = SceneStates::PLAY;
}

void SceneManager::updateScene(float dt)
{
    m_currentScene->entities.updateEntities(dt, m_resource->getAnims(), m_currentScene->worldCtx);
    m_currentScene->player.update(dt);
}

void SceneManager::requestSceneChange(const std::string newName)
{
    if (m_currentScene == nullptr) return;
    if (m_state == SceneStates::LOAD) return;
    if (newName == m_currentMapName) return;

    m_state = SceneStates::NO_SCENE;
    m_currentScene = nullptr;
    if (m_resource->wallTexSize() > 0 || m_resource->spriteTexSize() > 0) m_resource->clearTexCache();
    loadScene(newName);
}

void SceneManager::requestSceneReload()
{
    if (m_currentScene == nullptr) return;
    if (m_state == SceneStates::LOAD) return;

    m_state = SceneStates::RESET;
    m_currentScene = nullptr;
    if (m_resource->wallTexSize() > 0 || m_resource->spriteTexSize() > 0) m_resource->clearTexCache();

    loadScene(m_currentMapName);
}

Scene *SceneManager::getCurrentSceneCtx()
{
    return m_currentScene.get();
}
