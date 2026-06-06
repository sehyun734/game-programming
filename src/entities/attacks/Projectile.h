#pragma once
#include <SDL.h>
#include "entities/Attack.h"
#include "math/Vec2.h"
#include "core/Camera2D.h"

class Projectile : public Attack {
public:
    Projectile(const Vec2& center, const Vec2& dir, float projSpeed, int dmg, float lifeTime, Team t = Team::Player) {
        pos            = center;
        moveDir        = dir;
        speed          = projSpeed;
        hitW           = 8.0f;
        hitH           = 8.0f;
        hitOffsetY     = hitH * 0.5f;  // 히트박스 중심을 pos에 정렬
        _team          = t;
        _isDeflectable = true;
        _damage        = dmg;
        _renderTimer   = lifeTime;
        _sourcePos     = center;
    }

    void Render(SDL_Renderer* ren, const Camera2D& cam) override {
        SDL_Rect rect = cam.WorldToScreen(pos.x - hitW * 0.5f, pos.y - hitH * 0.5f, hitW, hitH);
        SDL_SetRenderDrawColor(ren, 120, 200, 255, 255);
        SDL_RenderFillRect(ren, &rect);
    }
};
