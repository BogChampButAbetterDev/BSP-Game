#pragma once
#include <iostream>
#include <memory>
#include <SDL3/SDL.h>

#include "engine/world/entity_manager.hpp"
#include "mapLoader.hpp"
#include "engine/bsp/bsp_build.hpp"
#include "engine/world/player.hpp"
#include "raycast.hpp"
#include "engine/world/lighting.hpp"

struct Scene;
class Renderer;
class TextRender;
struct GpuWorld;

enum class SceneStates
{
    NO_SCENE,
    LOAD,
    RESET,
    PLAY
};

class SceneManager
{
public:
    SceneManager(); 
    ~SceneManager();
    SceneManager& operator=(SceneManager&&) noexcept;

    SceneManager(ResourceManager *res, GpuWorld* wrl, SDL_GPUDevice* gpu, DebugTraceBuffer* dbg, TextRender* textRen, int playerHUDId, DirectionalLight& light);

    void loadScene(const std::string &mapName);
    void updateScene(float dt);

    void requestSceneChange(const std::string newName);
    void requestSceneReload();
    
    Scene* getCurrentSceneCtx();

private:
    std::unique_ptr<Scene> m_currentScene = nullptr;
    MapLoader m_ml;

    ResourceManager* m_resource = nullptr; // owned by game
    GpuWorld* m_wrl = nullptr;
    SDL_GPUDevice* m_gpu = nullptr;
    DebugTraceBuffer* m_debugTraces = nullptr;
    TextRender* m_tex = nullptr;

    DirectionalLight m_light;

    std::string m_currentMapName = "";

    SceneStates m_state = SceneStates::NO_SCENE;

    int m_pHudId = -1;
};
