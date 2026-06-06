#pragma once
#include <SDL.h>
#include "entities/Item.h"

class Heal : public Item {
public:
    int healAmount = 1;

    Heal(float x, float y) {
        pos  = {x, y};
        hitW = 24.0f;  // 픽업 히트박스를 fill보다 크게 설정해 집기 쉽게 조정
        hitH = 24.0f;
    }

    void OnPickup(Player& player) override {
        player.TakeHeal(healAmount);
    }

    void Render(SDL_Renderer* ren, const Camera2D& cam) const override {
        float bob    = GetBobOffset();
        Vec2  center = { pos.x, pos.y - hitH * 0.5f + bob };

        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
        FillOBB(ren, cam, center, 0.0f, 5.0f, 5.0f, {80, 220, 100, 255});

        // 픽업 히트박스 범위를 노란색 테두리로 표시
        DrawOBB(ren, cam, { pos.x, pos.y - hitH * 0.5f }, 0.0f, hitW * 0.5f, hitH * 0.5f, {255, 255, 0, 255});
    }
};
