#pragma once
#include <SDL.h>
#include <cstdio>
#include <ctime>
#include "helper/UIHelper.h"
#include "helper/FontHelper.h"
#include "core/Records.h"

class RecordsScreen {
public:
    RecordsScreen(int screenW, int screenH) : _screenW(screenW), _screenH(screenH) {
        _cx = screenW / 2;
        _btnClose = {{(screenW - 120) / 2, 530, 120, 46}, "닫기"};
    }

    Transition HandleInput(int mx, int my, bool clicked) const {
        if (clicked && _btnClose.Contains(mx, my)) return Transition::CloseRecords;
        return Transition::None;
    }

    void Render(SDL_Renderer* ren, const FontHelper& fontLg, const FontHelper& fontMd, const FontHelper& fontSm, int mx, int my, const Records& records) const {
        // 팝업 뒤 배경을 어둡게 렌더링
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 160);
        SDL_Rect full = {0, 0, _screenW, _screenH};
        SDL_RenderFillRect(ren, &full);

        // 팝업 패널 렌더링
        SDL_Rect panel = {80, 40, 640, 520};
        SDL_SetRenderDrawColor(ren, 20, 20, 45, 245);
        SDL_RenderFillRect(ren, &panel);
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
        SDL_SetRenderDrawColor(ren, 100, 100, 180, 255);
        SDL_RenderDrawRect(ren, &panel);

        fontLg.DrawCentered("기록", _cx, 80, {255, 255, 255, 255});

        // 표 헤더 렌더링
        const int colRank    = 90,  colTotal = 125, colWarden = 180, colShooter = 245;
        const int colSlayer  = 310, colLaserer = 375, colShaman = 440;
        const int colTime    = 510, colDate   = 580;
        const int headerY    = 128, rowH = 30;
        const SDL_Color headerColor = {180, 180, 230, 255};
        const SDL_Color oddColor    = {220, 220, 220, 255};
        const SDL_Color evenColor   = {160, 185, 210, 255};

        fontSm.Draw("#",       colRank,    headerY, headerColor);
        fontSm.Draw("Total",   colTotal,   headerY, headerColor);
        fontSm.Draw("Warden",  colWarden,  headerY, headerColor);
        fontSm.Draw("Shooter", colShooter, headerY, headerColor);
        fontSm.Draw("Slayer",  colSlayer,  headerY, headerColor);
        fontSm.Draw("Laserer", colLaserer, headerY, headerColor);
        fontSm.Draw("Shaman",  colShaman,  headerY, headerColor);
        fontSm.Draw("생존",     colTime,   headerY, headerColor);
        fontSm.Draw("날짜",     colDate,   headerY, headerColor);

        SDL_SetRenderDrawColor(ren, 100, 100, 160, 255);
        SDL_RenderDrawLine(ren, 88, headerY + 22, 712, headerY + 22);

        const auto& allRecords = records.GetAll();
        char buf[32];
        for (int rowIdx = 0; rowIdx < (int)allRecords.size() && rowIdx < 12; rowIdx++) {
            const auto& rec = allRecords[rowIdx];
            int       y = headerY + 30 + rowIdx * rowH;
            SDL_Color c = (rowIdx % 2 == 0) ? oddColor : evenColor;  // 홀짝 행 번갈아 색상을 다르게 해 가독성 향상

            snprintf(buf, sizeof(buf), "%d", rowIdx + 1);
            fontSm.Draw(buf, colRank,    y, c);

            snprintf(buf, sizeof(buf), "%d", rec.Total());
            fontSm.Draw(buf, colTotal,   y, c);

            snprintf(buf, sizeof(buf), "%d", rec.warden);
            fontSm.Draw(buf, colWarden,  y, c);

            snprintf(buf, sizeof(buf), "%d", rec.shooter);
            fontSm.Draw(buf, colShooter, y, c);

            snprintf(buf, sizeof(buf), "%d", rec.slayer);
            fontSm.Draw(buf, colSlayer,  y, c);

            snprintf(buf, sizeof(buf), "%d", rec.laserer);
            fontSm.Draw(buf, colLaserer, y, c);

            snprintf(buf, sizeof(buf), "%d", rec.shaman);
            fontSm.Draw(buf, colShaman,  y, c);

            int sec = (int)rec.survivalTime;
            snprintf(buf, sizeof(buf), "%d:%02d", sec / 60, sec % 60);
            fontSm.Draw(buf, colTime,    y, c);

            if (rec.playedAt != 0) {
                std::tm* tm = std::localtime(&rec.playedAt);
                if (tm) {
                    std::strftime(buf, sizeof(buf), "%m/%d %H:%M", tm);
                    fontSm.Draw(buf, colDate, y, c);
                }
            }
        }

        if (allRecords.empty()) fontMd.DrawCentered("기록이 없습니다", _cx, 300, {150, 150, 160, 255});

        _btnClose.Render(ren, fontMd, _btnClose.Contains(mx, my));
    }

private:
    int    _screenW;  // 화면 가로 (px)
    int    _screenH;  // 화면 세로 (px)
    int    _cx;       // 화면 수평 중심 x좌표
    Button _btnClose;
};
