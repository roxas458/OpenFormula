#pragma once

#include "vehicle.hpp"
#include <SDL3/SDL.h>

namespace of {

class Input {
public:
    ~Input(){close();}
    Input()=default;
    Input(const Input&)=delete;
    Input& operator=(const Input&)=delete;

    void discover() {
        if(pad_) return;
        int count=0;
        SDL_JoystickID* ids=SDL_GetGamepads(&count);
        for(int i=0;i<count&&!pad_;++i) pad_=SDL_OpenGamepad(ids[i]);
        SDL_free(ids);
    }

    void event(const SDL_Event& e) {
        if(e.type==SDL_EVENT_GAMEPAD_ADDED&&!pad_) discover();
        if(e.type==SDL_EVENT_GAMEPAD_REMOVED&&pad_&&SDL_GetGamepadID(pad_)==e.gdevice.which) {
            close();discover();
        }
        if(e.type==SDL_EVENT_KEY_DOWN&&!e.key.repeat) {
            if(e.key.scancode==SDL_SCANCODE_E) up_=true;
            if(e.key.scancode==SDL_SCANCODE_Q) down_=true;
        }
        if(e.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN&&pad_&&SDL_GetGamepadID(pad_)==e.gbutton.which) {
            if(e.gbutton.button==SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER) up_=true;
            if(e.gbutton.button==SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) down_=true;
        }
    }

    Controls read(bool manual) const {
        const bool* keys=SDL_GetKeyboardState(nullptr);
        Controls c;
        c.manualGear=manual;
        c.throttle=keys[SDL_SCANCODE_W]||keys[SDL_SCANCODE_UP]?1.f:0.f;
        c.brake=keys[SDL_SCANCODE_S]||keys[SDL_SCANCODE_DOWN]||keys[SDL_SCANCODE_SPACE]?1.f:0.f;
        c.steer=float(keys[SDL_SCANCODE_D]||keys[SDL_SCANCODE_RIGHT])-
            float(keys[SDL_SCANCODE_A]||keys[SDL_SCANCODE_LEFT]);
        c.boost=keys[SDL_SCANCODE_LSHIFT];
        if(pad_) {
            const float axis=clamp(float(SDL_GetGamepadAxis(pad_,SDL_GAMEPAD_AXIS_LEFTX))/32767,-1,1);
            const float stick=std::abs(axis)>.12f?std::copysign((std::abs(axis)-.12f)/.88f,axis):0;
            const auto trigger=[&](SDL_GamepadAxis a){return clamp(float(SDL_GetGamepadAxis(pad_,a))/32767,0,1);};
            c.throttle=std::max(c.throttle,trigger(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER));
            c.brake=std::max(c.brake,trigger(SDL_GAMEPAD_AXIS_LEFT_TRIGGER));
            if(std::abs(stick)>std::abs(c.steer)) {c.steer=stick;c.analog=true;}
            c.boost=c.boost||SDL_GetGamepadButton(pad_,SDL_GAMEPAD_BUTTON_SOUTH);
        }
        return c;
    }

    void consumeShifts(Controls& c){c.shiftUp=up_;c.shiftDown=down_;clear();}
    void clear(){up_=down_=false;}
    void close(){if(pad_) SDL_CloseGamepad(pad_);pad_=nullptr;clear();}
private:
    SDL_Gamepad* pad_{};
    bool up_{},down_{};
};
}
