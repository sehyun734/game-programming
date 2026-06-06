#pragma once
#include <SDL.h>
#include <cmath>
#include "core/Camera2D.h"
#include "entities/player/Player.h"
#include "math/Vec2.h"

class Item : public Collidable {
public:
    virtual ~Item() = default;
    virtual void Update(float dt) {
        _bobTime += dt;
        if (_bobTime >= 1.0f) _bobTime -= 1.0f;  // 1초 주기로 리셋해 float 누적 오차 방지
    }
    virtual void OnPickup(Player& player) = 0;
    virtual void Render(SDL_Renderer* ren, const Camera2D& cam) const = 0;

protected:
    float _bobTime = 0.0f;  // 부유 애니메이션 위상 (s, 0 ~ 1 순환)

    // 사인 함수로 양 끝에서 가속, 감속하는 부드러운 부유 오프셋 (px)
    float GetBobOffset() const { return 6.0f * std::sin(_bobTime * (float)M_PI); }
};
