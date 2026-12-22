#include "platform.hpp"
#include <iostream>

#include "globals/globals.hpp"
#include "globals/build_info.hpp"

namespace Platform
{
    bool init()
    {
        if (!SDL_Init(SDL_INIT_VIDEO))
        {
            std::cerr << "SDL initialization failed: " << SDL_GetError() << '\n';
            return false;
        }
        return true;
    }

    SDL_Window *create_window(int width, int height)
    {
        int flag = 0;
        if constexpr (IS_DEMO || IS_RELEASE) flag = SDL_WINDOW_FULLSCREEN;

        SDL_Window *window = SDL_CreateWindow("BSP Renderer", width, height, flag);
        if (!window)
        {
            std::cerr << "Window creation failed: " << SDL_GetError() << '\n';
        }

        SDL_SetWindowRelativeMouseMode(window, true);
        return window;
    }

    SDL_Renderer *create_renderer(SDL_Window *window)
    {
        SDL_Renderer *renderer = SDL_CreateRenderer(window, nullptr);
        if (!renderer)
        {
            std::cerr << "Renderer creation failed: " << SDL_GetError() << '\n';
        }

        SDL_SetRenderLogicalPresentation(renderer, DEF_WIN_WIDTH, DEF_WIN_HEIGHT, SDL_LOGICAL_PRESENTATION_LETTERBOX);

        return renderer;
    }

    void destroy_renderer(SDL_Renderer *renderer)
    {
        if (renderer)
        {
            SDL_DestroyRenderer(renderer);
        }
    }

    void destroy_window(SDL_Window *window)
    {
        if (window)
        {
            SDL_DestroyWindow(window);
        }
    }
    
    void shutdown() { SDL_Quit(); }
}
