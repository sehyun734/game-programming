#pragma once
#include <SDL.h>
#include <cstdio>
#include "helper/FontHelper.h"
#include "core/Records.h"

class PlayingHUD {
public:
    PlayingHUD(int screenW, int /*screenH*/) : _screenW(screenW) {}

    void Render(SDL_Renderer* ren, const FontHelper& fontSm, const RecordEntry& curr) const {
        int sec = (int)curr.survivalTime;

        // 우상단 반투명 패널 렌더링
        SDL_Rect panel = {_screenW - 148, 8, 140, 46};
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 120);
        SDL_RenderFillRect(ren, &panel);
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);

        // 생존 시간과 처치 수 텍스트 렌더링
        char buf[32];
        snprintf(buf, sizeof(buf), "생존  %d:%02d", sec / 60, sec % 60);
        fontSm.Draw(buf, panel.x + 8, panel.y + 6,  {220, 220, 220, 255});
        snprintf(buf, sizeof(buf), "처치  %d", curr.Total());
        fontSm.Draw(buf, panel.x + 8, panel.y + 26, {220, 220, 220, 255});
    }

private:
    int _screenW;
};
