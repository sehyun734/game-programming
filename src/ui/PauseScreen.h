#pragma once
#include <SDL.h>
#include <cstdio>
#include "helper/UIHelper.h"
#include "helper/FontHelper.h"
#include "core/Records.h"

class PauseScreen {
public:
    PauseScreen(int screenW, int screenH) : _screenW(screenW), _screenH(screenH) {
        _cx = screenW / 2;
        const int btnW = 200, btnH = 46, btnX = (screenW - btnW) / 2;
        _btnResume = {{btnX, 340, btnW, btnH}, "재개하기"};
        _btnToStart = {{btnX, 400, btnW, btnH}, "메뉴로 가기"};
    }

    Transition HandleInput(int mx, int my, bool clicked) const {
        if (!clicked)                     return Transition::None;
        if (_btnResume.Contains(mx, my))  return Transition::ResumePause;
        if (_btnToStart.Contains(mx, my)) return Transition::ToStart;
        return Transition::None;
    }

    void Render(SDL_Renderer* ren, const FontHelper& fontLg, const FontHelper& fontMd,
                int mx, int my, const RecordEntry& curr) const {
        // 전체 화면 반투명 어두운 오버레이
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 160);
        SDL_Rect full = {0, 0, _screenW, _screenH};
        SDL_RenderFillRect(ren, &full);

        // 중앙 패널
        SDL_Rect panel = {200, 150, 400, 310};
        SDL_SetRenderDrawColor(ren, 20, 20, 45, 245);
        SDL_RenderFillRect(ren, &panel);
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
        SDL_SetRenderDrawColor(ren, 100, 100, 180, 255);
        SDL_RenderDrawRect(ren, &panel);

        fontLg.DrawCentered("일시정지", _cx, 193, {255, 255, 255, 255});

        char buf[64];
        int  sec = (int)curr.survivalTime;
        snprintf(buf, sizeof(buf), "생존 시간: %d분 %02d초", sec / 60, sec % 60);
        fontMd.DrawCentered(buf, _cx, 265, {210, 210, 210, 255});

        snprintf(buf, sizeof(buf), "처치: %d", curr.Total());
        fontMd.DrawCentered(buf, _cx, 305, {210, 210, 210, 255});

        _btnResume.Render(ren, fontMd, _btnResume.Contains(mx, my));
        _btnToStart.Render(ren, fontMd, _btnToStart.Contains(mx, my));
    }

private:
    int    _screenW;  // 화면 가로 (px)
    int    _screenH;  // 화면 세로 (px)
    int    _cx;       // 화면 수평 중심 x좌표
    Button _btnResume, _btnToStart;
};
