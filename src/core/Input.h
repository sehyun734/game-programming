#pragma once
#include <SDL.h>
#include <cstring>
#include "math/Vec2.h"

class Input {
public:
    void Update() {
        memcpy(_prvKeys,  _curKeys,  sizeof(_curKeys));
        memcpy(_prvMouse, _curMouse, sizeof(_curMouse));

        const Uint8* kb = SDL_GetKeyboardState(nullptr);
        memcpy(_curKeys, kb, sizeof(_curKeys));

        int mx, my;
        Uint32 mb    = SDL_GetMouseState(&mx, &my);
        _mouseScreen = {(float)mx, (float)my};

        // 마우스 버튼 인덱스: 0 좌클릭, 1 우클릭, 2 가운데 클릭
        _curMouse[0] = (mb & SDL_BUTTON(SDL_BUTTON_LEFT))   != 0;
        _curMouse[1] = (mb & SDL_BUTTON(SDL_BUTTON_RIGHT))  != 0;
        _curMouse[2] = (mb & SDL_BUTTON(SDL_BUTTON_MIDDLE)) != 0;
    }

    Vec2 GetMouseScreen() const { return _mouseScreen; }

    bool IsPressed(SDL_Scancode key)  const { return  _curKeys[key] && !_prvKeys[key]; }
    bool IsHeld(SDL_Scancode key)     const { return  _curKeys[key]; }
    bool IsReleased(SDL_Scancode key) const { return !_curKeys[key] &&  _prvKeys[key]; }

    bool IsMousePressed(int btn) const { return  _curMouse[btn] && !_prvMouse[btn]; }
    bool IsMouseHeld(int btn)    const { return  _curMouse[btn]; }

private:
    bool _curKeys[SDL_NUM_SCANCODES] = {};
    bool _prvKeys[SDL_NUM_SCANCODES] = {};
    bool _curMouse[3] = {};
    bool _prvMouse[3] = {};
    Vec2 _mouseScreen;
};
