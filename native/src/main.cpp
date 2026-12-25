#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <bgfx/bgfx.h>
#include <bgfx/platform.h>
#include <algorithm>
#include <cstdint>
int main(int, char**) {
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) return 1;
    SDL_Window* window = SDL_CreateWindow("OpenFormula 0.3.0 Alpha", 1280, 720, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!window) { SDL_Quit(); return 2; }
    bgfx::Init init;
    init.type = bgfx::RendererType::Count;
    auto props = SDL_GetWindowProperties(window);
#ifdef _WIN32
    init.platformData.nwh = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
#else
    SDL_Log("Native window integration currently supports Windows only");
    SDL_DestroyWindow(window); SDL_Quit(); return 3;
#endif
    int w=0,h=0;
    SDL_GetWindowSizeInPixels(window,&w,&h);
    init.resolution.width=std::max(w,1);
    init.resolution.height=std::max(h,1);
    init.resolution.reset=BGFX_RESET_VSYNC;
    if (!init.platformData.nwh || !bgfx::init(init)) { SDL_DestroyWindow(window); SDL_Quit(); return 4; }
    bgfx::setViewClear(0,BGFX_CLEAR_COLOR|BGFX_CLEAR_DEPTH,0x151b26ff,1.0f,0);
    bool running=true;
    while(running) {
        SDL_Event event;
        while(SDL_PollEvent(&event)) {
            if(event.type==SDL_EVENT_QUIT || (event.type==SDL_EVENT_KEY_DOWN && event.key.key==SDLK_ESCAPE)) running=false;
            if(event.type==SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED) {
                SDL_GetWindowSizeInPixels(window,&w,&h);
                if(w>0 && h>0) bgfx::reset(w,h,BGFX_RESET_VSYNC);
            }
        }
        if(!running) break;
        bgfx::setViewRect(0,0,0,static_cast<uint16_t>(std::clamp(w,1,65535)),static_cast<uint16_t>(std::clamp(h,1,65535)));
        bgfx::touch(0);
        bgfx::frame();
    }
    bgfx::shutdown();
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
