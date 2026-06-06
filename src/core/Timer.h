#pragma once
#include <SDL.h>

class Timer {
public:
    Timer() : _last(SDL_GetPerformanceCounter()),
              _frequency(SDL_GetPerformanceFrequency()) {}

    // 마지막 호출 이후 경과 시간(s)을 반환하고 기준점을 현재로 갱신
    float Reset() {
        Uint64 now = SDL_GetPerformanceCounter();
        float dt   = (float)(now - _last) / (float)_frequency;
        _last      = now;
        return dt;
    }

private:
    Uint64 _last;       // 마지막 Reset 호출 시점 틱
    Uint64 _frequency;  // 초당 틱 수
};
