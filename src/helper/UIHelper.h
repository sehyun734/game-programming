#pragma once
#include <SDL.h>
#include <string>
#include "FontHelper.h"

// 화면 전환 명령. HandleInput 반환값으로 사용
enum class Transition { None, StartGame, ToStart, ToRecords, Quit, Restart, CloseRecords, ResumePause };

struct Button {
    SDL_Rect    rect;
    std::string label;

    bool Contains(int x, int y) const {
        return x >= rect.x && x < rect.x + rect.w &&
               y >= rect.y && y < rect.y + rect.h;
    }

    void Render(SDL_Renderer* ren, const FontHelper& font, bool hovered) const {
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        if (hovered) SDL_SetRenderDrawColor(ren, 80, 80, 140, 220);  // hover 시 어둡게
        else         SDL_SetRenderDrawColor(ren, 35, 35,  80, 200);
        SDL_RenderFillRect(ren, &rect);
        SDL_SetRenderDrawColor(ren, 150, 150, 210, 255);
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
        SDL_RenderDrawRect(ren, &rect);
        font.DrawCentered(label, rect.x + rect.w / 2, rect.y + rect.h / 2, {255, 255, 255, 255});
    }
};
