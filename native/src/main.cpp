#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <bgfx/bgfx.h>
#include <bgfx/platform.h>
#include "scene.hpp"
#include <fstream>
#include <filesystem>
#include <algorithm>
static bgfx::ShaderHandle loadShader(const std::filesystem::path& path){
 std::ifstream f(path,std::ios::binary|std::ios::ate);
 if(!f)return BGFX_INVALID_HANDLE;
 auto size=f.tellg();if(size<=0||size>16*1024*1024)return BGFX_INVALID_HANDLE;
 auto mem=bgfx::alloc(static_cast<uint32_t>(size));f.seekg(0);
 if(!f.read(reinterpret_cast<char*>(mem->data),static_cast<std::streamsize>(size))){bgfx::release(mem);return BGFX_INVALID_HANDLE;}
 return bgfx::createShader(mem);
}

#include <cstdint>
int main(int, char**) {
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) return 1;
    SDL_Window* window = SDL_CreateWindow("OpenFormula 0.3.0 Alpha", 1280, 720, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!window) { SDL_Quit(); return 2; }
    bgfx::Init init;
    init.type = bgfx::RendererType::Direct3D11;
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
    auto dir=std::filesystem::path(SDL_GetBasePath())/"shaders";
    auto vs=loadShader(dir/"vs_scene.bin"),fs=loadShader(dir/"fs_scene.bin");
    if(!bgfx::isValid(vs)||!bgfx::isValid(fs)){
      if(bgfx::isValid(vs))bgfx::destroy(vs);if(bgfx::isValid(fs))bgfx::destroy(fs);
      SDL_Log("Scene shaders unavailable");bgfx::shutdown();SDL_DestroyWindow(window);SDL_Quit();return 5;
    }
    auto program=bgfx::createProgram(vs,fs,true);
    size_t selected=0;
    of::Mesh road,car;
    auto rebuild=[&]{road.destroy();car.destroy();of::road(road,of::circuits[selected]);of::car(car,of::circuits[selected].points[0]);};
    rebuild();
    bool running=true;
    while(running) {
        SDL_Event event;
        while(SDL_PollEvent(&event)) {
            if(event.type==SDL_EVENT_QUIT || (event.type==SDL_EVENT_KEY_DOWN && event.key.key==SDLK_ESCAPE)) running=false;
            if(event.type==SDL_EVENT_KEY_DOWN && event.key.key==SDLK_TAB && !event.key.repeat){selected=(selected+1)%std::size(of::circuits);rebuild();}
            if(event.type==SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED) {
                SDL_GetWindowSizeInPixels(window,&w,&h);
                if(w>0 && h>0) bgfx::reset(w,h,BGFX_RESET_VSYNC);
            }
        }
        if(!running) break;
        bgfx::setViewRect(0,0,0,static_cast<uint16_t>(std::clamp(w,1,65535)),static_cast<uint16_t>(std::clamp(h,1,65535)));
        of::camera(of::circuits[selected].points[0],w,h);
        bgfx::touch(0);road.draw(program);car.draw(program);
        bgfx::frame();
    }
    road.destroy();car.destroy();bgfx::destroy(program);
    bgfx::shutdown();
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
