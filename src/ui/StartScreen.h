#pragma once
#include <SDL.h>
#include "helper/UIHelper.h"
#include "helper/FontHelper.h"

class StartScreen {
public:
    StartScreen(int screenW, int screenH) {
        _cx = screenW / 2;
        const int btnW = 200, btnH = 46, btnX = (screenW - btnW) / 2;
        _btnStart       = {{btnX, 250, btnW, btnH}, "게임 시작"};
        _btnViewRecords = {{btnX, 316, btnW, btnH}, "기록 보기"};
        _btnQuit        = {{btnX, 382, btnW, btnH}, "종료"};
    }

    Transition HandleInput(int mx, int my, bool clicked) const {
        if (!clicked) return Transition::None;
        if (_btnStart.Contains(mx, my))       return Transition::StartGame;
        if (_btnViewRecords.Contains(mx, my)) return Transition::ToRecords;
        if (_btnQuit.Contains(mx, my))        return Transition::Quit;
        return Transition::None;
    }

    void Render(SDL_Renderer* ren, const FontHelper& fontLg, const FontHelper& fontMd, int mx, int my) const {
        fontLg.DrawCentered("GAME", _cx, 140, {255, 255, 255, 255});
        _btnStart.Render(ren, fontMd, _btnStart.Contains(mx, my));
        _btnViewRecords.Render(ren, fontMd, _btnViewRecords.Contains(mx, my));
        _btnQuit.Render(ren, fontMd, _btnQuit.Contains(mx, my));
    }

private:
    int    _cx = 0;
    Button _btnStart, _btnViewRecords, _btnQuit;
};
