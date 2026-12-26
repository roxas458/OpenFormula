#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <bgfx/bgfx.h>
#include "scene.hpp"
#include "input.hpp"
#include <chrono>
#include <cstring>
#include <fstream>
#include <filesystem>
#include <algorithm>
static bgfx::ShaderHandle loadShader(const std::filesystem::path& path){
 std::ifstream f(path,std::ios::binary|std::ios::ate);
 if(!f)return BGFX_INVALID_HANDLE;
 auto size=f.tellg();if(size<=0||size>16*1024*1024)return BGFX_INVALID_HANDLE;
 std::vector<char> bytes(static_cast<size_t>(size));f.seekg(0);
 if(!f.read(bytes.data(),static_cast<std::streamsize>(size)))return BGFX_INVALID_HANDLE;
 return bgfx::createShader(bgfx::copy(bytes.data(),static_cast<uint32_t>(bytes.size())));
}

#include <cstdint>
int main(int argc, char** argv) {
    const bool smoke=argc>1&&std::strcmp(argv[1],"--smoke-test")==0;
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) return 1;
    SDL_Window* window = SDL_CreateWindow("OpenFormula 0.3.0 Alpha", 1280, 720, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!window) { SDL_Quit(); return 2; }
    bgfx::Init init;
    init.type = bgfx::RendererType::Direct3D11;
    auto props = SDL_GetWindowProperties(window);
#ifdef _WIN32
    init.swapChain.nwh = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
#else
    SDL_Log("Native window integration currently supports Windows only");
    SDL_DestroyWindow(window); SDL_Quit(); return 3;
#endif
    int w=0,h=0;
    SDL_GetWindowSizeInPixels(window,&w,&h);
    init.swapChain.width=std::max(w,1);
    init.swapChain.height=std::max(h,1);
    init.reset=BGFX_RESET_VSYNC;
    if (!init.swapChain.nwh || !bgfx::init(init)) { SDL_DestroyWindow(window); SDL_Quit(); return 4; }
    bgfx::setViewClear(0,BGFX_CLEAR_COLOR|BGFX_CLEAR_DEPTH,0x151b26ff,1.0f,0);
    const char* basePath=SDL_GetBasePath();
    if(!basePath) {SDL_Log("Application base path unavailable");bgfx::shutdown();SDL_DestroyWindow(window);SDL_Quit();return 5;}
    auto dir=std::filesystem::path(basePath)/"shaders";
    auto vs=loadShader(dir/"vs_scene.bin"),fs=loadShader(dir/"fs_scene.bin");
    if(!bgfx::isValid(vs)||!bgfx::isValid(fs)){
      if(bgfx::isValid(vs))bgfx::destroy(vs);if(bgfx::isValid(fs))bgfx::destroy(fs);
      SDL_Log("Scene shaders unavailable");bgfx::shutdown();SDL_DestroyWindow(window);SDL_Quit();return 5;
    }
    auto program=bgfx::createProgram(vs,fs,true);
    if(!bgfx::isValid(program)) {
        SDL_Log("Scene program creation failed");
        bgfx::shutdown();SDL_DestroyWindow(window);SDL_Quit();return 6;
    }
    std::size_t selected=0;
    of::Mesh road,car,edges;
    of::Track track(of::circuits[selected]);
    of::Vehicle player=of::spawn(track),previous=player;
    of::FixedClock clock;
    of::Input input;input.discover();
    bool manual=false,cockpit=false;
    auto reset=[&]{player=of::spawn(track);previous=player;clock.reset();input.clear();};
    auto rebuild=[&]{
        road.destroy();edges.destroy();
        track=of::Track(of::circuits[selected]);
        of::road(road,of::circuits[selected]);of::edges(edges,of::circuits[selected]);reset();
    };
    of::car(car);
    rebuild();
    bgfx::setDebug(BGFX_DEBUG_TEXT);
    bool running=true;
    int smokeFrames=0;
    auto last=std::chrono::steady_clock::now();
    while(running) {
        SDL_Event event;
        bool resetFrame=false;
        while(SDL_PollEvent(&event)) {
            input.event(event);
            if(event.type==SDL_EVENT_QUIT || (event.type==SDL_EVENT_KEY_DOWN && event.key.key==SDLK_ESCAPE)) running=false;
            if(event.type==SDL_EVENT_KEY_DOWN&&!event.key.repeat) {
                switch(event.key.scancode) {
                case SDL_SCANCODE_TAB: selected=(selected+1)%std::size(of::circuits);rebuild();resetFrame=true;break;
                case SDL_SCANCODE_R: reset();resetFrame=true;break;
                case SDL_SCANCODE_M: manual=!manual;input.clear();break;
                case SDL_SCANCODE_C: cockpit=!cockpit;break;
                default: break;
                }
            }
            if(event.type==SDL_EVENT_WINDOW_FOCUS_LOST) {input.clear();clock.reset();previous=player;resetFrame=true;}
            if(event.type==SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED) {
                SDL_GetWindowSizeInPixels(window,&w,&h);
                if(w>0&&h>0) {
                    init.swapChain.width=static_cast<uint32_t>(w);
                    init.swapChain.height=static_cast<uint32_t>(h);
                    bgfx::reset(init.reset,&init.swapChain);
                }
            }
        }
        if(!running) break;
        const auto now=std::chrono::steady_clock::now();
        const double elapsed=std::chrono::duration<double>(now-last).count();
        last=now;
        if(w<=0||h<=0||(SDL_GetWindowFlags(window)&SDL_WINDOW_MINIMIZED)) {
            clock.reset();previous=player;input.clear();SDL_Delay(16);continue;
        }
        if(resetFrame) clock.reset();
        if(smoke||(SDL_GetWindowFlags(window)&SDL_WINDOW_INPUT_FOCUS)) {
            auto control=input.read(manual);
            if(smoke) control.throttle=1;
            clock.advance(resetFrame?0:smoke?1.0/60.0:elapsed,[&](float dt){
                previous=player;
                input.consumeShifts(control);
                of::step(player,track,control,dt);
            });
        } else {clock.reset();previous=player;input.clear();}
        const auto visual=of::interpolate(previous,player,clock.alpha());
        float carMatrix[16];of::carTransform(carMatrix,visual);
        bgfx::setViewRect(0,0,0,static_cast<uint16_t>(std::clamp(w,1,65535)),static_cast<uint16_t>(std::clamp(h,1,65535)));
        of::camera(visual,w,h,cockpit);
        bgfx::touch(0);road.draw(program);edges.draw(program);car.draw(program,carMatrix);
        bgfx::dbgTextClear();
        bgfx::dbgTextPrintf(1,1,0x0f,"OpenFormula | %s | %.0f km/h | gear %d | %.0f RPM",
            of::circuits[selected].id.data(),double(std::abs(player.speed)*3.6f),player.gear,double(player.rpm));
        bgfx::dbgTextPrintf(1,2,0x0f,"ERS %.0f%% | fuel %.1f kg | tyres %.0f C | %s",
            double(player.ers*100),double(player.fuel),double(player.tyreTemp),manual?"manual":"automatic");
        bgfx::dbgTextPrintf(1,4,0x07,"WASD / arrows: drive | Shift: boost | M: gearbox | Q/E: shift");
        bgfx::dbgTextPrintf(1,5,0x07,"C: camera | R: reset | Tab: circuit | Esc: exit");
        bgfx::frame();
        if(smoke&&++smokeFrames==120) break;
    }
    const bool smokePassed=!smoke||(smokeFrames==120&&player.speed>5&&std::isfinite(player.speed)&&
        bgfx::isValid(road.vb)&&bgfx::isValid(road.ib)&&bgfx::isValid(car.vb)&&bgfx::isValid(car.ib));
    input.close();road.destroy();edges.destroy();car.destroy();bgfx::destroy(program);
    bgfx::shutdown();
    SDL_DestroyWindow(window);
    SDL_Quit();
    return smokePassed?0:7;
}
