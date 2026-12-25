#include "game.hpp"
#include "actors/actor_nerdFace_test.hpp"
#include "actors/actor_fire_projectile.hpp"
#include "actors/actor_door.hpp"
#include "globals/factory_names.hpp"
#include "renderer/decal_renderer.hpp"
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
    // m_scenes = SceneManager(&m_resource, m_sdlren, &m_ren, &m_debugTraces, &m_textRen, m_healthId);
    // m_scenes.loadScene("maps/Highlands.lvl");

    // DirectionalLight light =
    // {
    //     .dir = {0.8f, 0.3f, 0.5f}
    // };
    // m_ren.setLight(light);
    // m_ren.getBuf().setActiveCamera(&m_scenes.getCurrentSceneCtx()->player.getCam());

    SDL_GPUShader* vs = loadShader(m_gpu, "shaders/tri.vert.dxbc", SDL_GPU_SHADERSTAGE_VERTEX);
    SDL_GPUShader* fs = loadShader(m_gpu, "shaders/tri.frag.dxbc", SDL_GPU_SHADERSTAGE_FRAGMENT);
    if (!vs || !fs)
    {
        SDL_Log("Shader load failed: %s", SDL_GetError());
        if (vs) SDL_ReleaseGPUShader(m_gpu, vs);
        if (fs) SDL_ReleaseGPUShader(m_gpu, fs);
        return;
    }

    SDL_GPUColorTargetDescription target{};
    target.format = SDL_GetGPUSwapchainTextureFormat(m_gpu, m_win);

    SDL_GPUGraphicsPipelineCreateInfo info{};
    info.vertex_shader   = vs;
    info.fragment_shader = fs;
    info.primitive_type  = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    info.target_info.color_target_descriptions = &target;
    info.target_info.num_color_targets         = 1;

    m_pipeline = SDL_CreateGPUGraphicsPipeline(m_gpu, &info);
    if (!m_pipeline) SDL_Log("Pipeline failed: %s", SDL_GetError());

    SDL_ReleaseGPUShader(m_gpu, vs);
    SDL_ReleaseGPUShader(m_gpu, fs);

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

        // Scene* scene = m_scenes.getCurrentSceneCtx();
        // const Map& map = scene->map;

        // bool dead = scene->player.isDead();
        // if (!dead) m_scenes.updateScene(delta);
        // m_textRen.getLabel(m_gameOverId).hide = !dead;

        // if constexpr (IS_DEBUG) m_debugTraces.update(delta);

        SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(m_gpu);
        if (!cmd)
        {
            LOG("Failed to gain command buffer: " << SDL_GetError());
            return;
        }

        SDL_GPUTexture* screen = nullptr;
        if (SDL_WaitAndAcquireGPUSwapchainTexture(cmd, m_win, &screen, nullptr, nullptr))
        {
            SDL_GPUColorTargetInfo color{};
            color.texture = screen;
            color.clear_color = { 0.0f, 0.0f, 0.0f, 1.0f };
            color.load_op = SDL_GPU_LOADOP_CLEAR;
            color.store_op = SDL_GPU_STOREOP_STORE;

            SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(cmd, &color, 1, nullptr);

            // move main render loop here
            SDL_BindGPUGraphicsPipeline(pass, m_pipeline);
            SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);

            SDL_EndGPURenderPass(pass);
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

// void Game::initLabels()
// {
//     TextLabel gameOver;
//     gameOver.size = GMOV_TEXT_SIZE;
//     gameOver.text = "Game Over";
//     gameOver.color = {255, 0, 0, 255};
//     gameOver.outlinePx = 10.0f;
//     gameOver.hide = true;

//     if (!m_textRen.setFont("assets/fonts/CannedPixels.ttf", gameOver.size, gameOver))
//         std::cerr << "error setting font\n";

//     m_textRen.setTexture(m_sdlren, gameOver);
//     if (gameOver.tex)
//     {
//         float w = 0.0f, h = 0.0f;
//         SDL_GetTextureSize(gameOver.tex, &w, &h);
//         gameOver.dst = { HALF_WID - w * 0.5f, HALF_HT - h * 0.5f, w, h }; 
//     }
//     m_gameOverId = m_textRen.addLabel(gameOver);

//     TextLabel hud;
//     hud.size = 64.0f;
//     hud.color = {255, 0, 0, 255};
//     hud.outlinePx = 10.0f;
//     if (!m_textRen.setFont("assets/fonts/CannedPixels.ttf", hud.size, hud))
//         std::cerr << "error setting font\n";
//     m_healthId = m_textRen.addLabel(hud);
// }

// void Game::initVignette()
// {
//     constexpr int N = 256;
//     constexpr float RED_START = 0.5f;
//     constexpr float BUILD_SPEED = 0.8f;
//     SDL_Surface* surf = SDL_CreateSurface(N, N, SDL_PIXELFORMAT_RGBA32);
//     if (!surf) return;

//     for (int y = 0; y < N; y++)
//     {
//         Uint8* row = static_cast<Uint8*>(surf->pixels) + y * surf->pitch;
//         for (int x = 0; x < N; x++)
//         {
//             float dx = (x + RED_START) / N * 2.0f - 1.0f;
//             float dy = (y + RED_START) / N * 2.0f - 1.0f;
//             float a = std::clamp((std::sqrt(dx * dx + dy * dy) - RED_START) / BUILD_SPEED, 0.0f, 1.0f);

//             row[x * 4 + 0] = 200;
//             row[x * 4 + 1] = 0;
//             row[x * 4 + 2] = 0;
//             row[x * 4 + 3] = static_cast<Uint8>(a * 255.0f);
//         }
//     }

//     m_vignette = SDL_CreateTextureFromSurface(m_sdlren, surf);
//     SDL_DestroySurface(surf);
//     if (m_vignette) SDL_SetTextureBlendMode(m_vignette, SDL_BLENDMODE_BLEND);
// }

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

        // if constexpr (IS_DEBUG)
        // {
        //     if ((event.type == SDL_EVENT_KEY_DOWN) && (event.key.scancode == SDL_SCANCODE_1))
        //     {
        //         m_scenes.requestSceneChange("maps/doors.lvl");
        //     }
        //     if ((event.type == SDL_EVENT_KEY_DOWN) && (event.key.scancode == SDL_SCANCODE_2))
        //     {
        //         m_scenes.requestSceneChange("maps/Highlands.lvl");
        //     }
        //     if ((event.type == SDL_EVENT_KEY_DOWN) && (event.key.scancode == SDL_SCANCODE_R))
        //     {
        //         m_scenes.requestSceneReload();
        //     }
        // }
        //pollInput(event, &m_scenes.getCurrentSceneCtx()->player.getCam().in);
    }
}

void Game::end()
{
    m_textRen.clearLables();

    //Platform::destroy_renderer(m_sdlren);
    Platform::destroy_gpu_device(m_gpu, m_win);
    Platform::destroy_window(m_win);
    Platform::shutdown();
}
