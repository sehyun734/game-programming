#pragma once
#include <SDL.h>
#include <cmath>
#include "entities/Attack.h"
#include "core/Camera2D.h"
#include "helper/Draw.h"
#include "math/Vec2.h"

class HitZone : public Attack {
public:
    // followPos를 설정하면 매 프레임 해당 위치를 추적해 박스가 따라 이동
    void SetFollow(const Vec2* pos, Vec2 offset) { followPos = pos; followOffset = offset; }
    void SetFillColor(SDL_Color color)            { fillColor = color; }

    HitZone(const Vec2& center, float boxAngle, float w, float h,
            int dmg, float renderTime, const Vec2& src, Team t = Team::Player, bool canDeflect = false) {
        pos          = center;
        angle        = boxAngle;
        hitW         = w;
        hitH         = h;
        hitOffsetY   = h * 0.5f;
        speed        = 0.0f;
        _team        = t;
        _damage      = dmg;
        _renderTimer = renderTime;
        _sourcePos   = src;
        _canDeflect  = canDeflect;
    }

    void Update(float dt) override {
        // 돌진 공격처럼 박스가 엔티티를 따라다닐 때 위치 동기화
        if (followPos) pos = *followPos + followOffset;
        Attack::Update(dt);
    }

    void Render(SDL_Renderer* ren, const Camera2D& cam) override {
        // fillColor가 설정되지 않으면 와이어프레임으로만 렌더링
        if (fillColor.a == 0) {
            RenderHitbox(ren, cam);
            return;
        }
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        FillOBB(ren, cam, pos, angle, hitW * 0.5f, hitH * 0.5f, fillColor);
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
    }

private:
    const Vec2* followPos    = nullptr;
    Vec2        followOffset = {};
    SDL_Color   fillColor    = {0, 0, 0, 0};  // a == 0이면 미설정 상태
};
