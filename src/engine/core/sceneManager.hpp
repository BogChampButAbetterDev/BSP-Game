#pragma once
#include <iostream>
#include <memory>
#include <SDL3/SDL.h>

#include "engine/world/entity_manager.hpp"
#include "mapLoader.hpp"
#include "engine/bsp/bsp_build.hpp"
#include "engine/world/player.hpp"
#include "raycast.hpp"

struct Scene;
class Renderer;
class TextRender;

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

    SceneManager(ResourceManager *res, SDL_Renderer* sdl, Renderer* ren, DebugTraceBuffer* dbg, TextRender* textRen, int playerHUDId);

    void loadScene(const std::string &mapName);
    void updateScene(float dt);

    void requestSceneChange(const std::string newName);
    void requestSceneReload();
    
    Scene* getCurrentSceneCtx();

private:
    std::unique_ptr<Scene> m_currentScene = nullptr;
    MapLoader m_ml;

    ResourceManager* m_resource = nullptr; // owned by game
    SDL_Renderer* m_SDLren = nullptr;
    DebugTraceBuffer* m_debugTraces = nullptr;
    Renderer* m_ren = nullptr;
    TextRender* m_tex = nullptr;

    std::string m_currentMapName = "";

    SceneStates m_state = SceneStates::NO_SCENE;

    int m_pHudId = -1;
};
