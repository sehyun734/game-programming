#pragma once
#include <SDL.h>
#include <cstdio>
#include "helper/UIHelper.h"
#include "helper/FontHelper.h"
#include "core/Records.h"

class GameOverScreen {
public:
    GameOverScreen(int screenW, int screenH) : _screenW(screenW), _screenH(screenH) {
        _cx = screenW / 2;
        const int btnW = 200, btnH = 46, btnX = (screenW - btnW) / 2;
        _btnRestart = {{btnX, 400, btnW, btnH}, "재시작"};
        _btnToStart = {{btnX, 460, btnW, btnH}, "시작 화면으로"};
    }

    Transition HandleInput(int mx, int my, bool clicked) const {
        if (!clicked) return Transition::None;
        if (_btnRestart.Contains(mx, my)) return Transition::Restart;
        if (_btnToStart.Contains(mx, my)) return Transition::ToStart;
        return Transition::None;
    }

    void Render(SDL_Renderer* ren, const FontHelper& fontLg, const FontHelper& fontMd, const FontHelper& fontSm,
                int mx, int my, const RecordEntry& curr) const {
        // 전체 화면 반투명 어두운 오버레이 렌더링
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 160);
        SDL_Rect full = {0, 0, _screenW, _screenH};
        SDL_RenderFillRect(ren, &full);
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);

        fontLg.DrawCentered("GAME OVER", _cx, 105, {220, 60, 60, 255});

        // 게임 결과 텍스트 렌더링
        char buf[128];
        int  sec = (int)curr.survivalTime;
        snprintf(buf, sizeof(buf), "생존 시간: %d분 %02d초", sec / 60, sec % 60);
        fontMd.DrawCentered(buf, _cx, 168, {210, 210, 210, 255});

        snprintf(buf, sizeof(buf), "총 처치: %d", curr.Total());
        fontMd.DrawCentered(buf, _cx, 215, {210, 210, 210, 255});

        snprintf(buf, sizeof(buf), "Warden %d  Shooter %d  Slayer %d  Laserer %d  Shaman %d",
                 curr.warden, curr.shooter, curr.slayer, curr.laserer, curr.shaman);
        fontSm.DrawCentered(buf, _cx, 255, {165, 165, 185, 255});

        _btnRestart.Render(ren, fontMd, _btnRestart.Contains(mx, my));
        _btnToStart.Render(ren, fontMd, _btnToStart.Contains(mx, my));
    }

private:
    int    _screenW;  // 화면 가로 (px)
    int    _screenH;  // 화면 세로 (px)
    int    _cx;       // 화면 수평 중심 x좌표
    Button _btnRestart, _btnToStart;
};
