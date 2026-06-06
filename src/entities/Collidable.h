#pragma once
#include <SDL.h>
#include <cmath>
#include "math/Vec2.h"
#include "core/Camera2D.h"
#include "helper/Draw.h"

class Collidable {
public:
    bool  IsActive()      const { return _isActive; }
    void  Deactivate()          { _isActive = false; }

    Vec2  GetPos()        const { return pos; }
    void  SetPos(Vec2 p)        { pos = p; }
    float GetHitW()       const { return hitW; }
    float GetHitH()       const { return hitH; }
    float GetHitOffsetY() const { return hitOffsetY; }
    float GetAngle()      const { return angle; }

protected:
    Vec2  pos;                // 위치, 스프라이트 기준 하단 중앙
    Vec2  moveDir;            // 이동 방향 단위벡터
    float speed      = 0.0f;  // 현재 속도 (px/s)
    float hitW       = 0.0f;  // 히트박스 가로 (px)
    float hitH       = 0.0f;  // 히트박스 세로 (px)
    float hitOffsetY = 0.0f;  // 히트박스 중심의 pos 기준 y 오프셋 (px)
    float angle      = 0.0f;  // 회전각 (deg), HitZone 등 회전 엔티티 전용
    bool  _isActive  = true;

    void RenderHitbox(SDL_Renderer* ren, const Camera2D& cam) const {
        Vec2 center = { pos.x, pos.y - hitH * 0.5f + hitOffsetY };
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
        DrawOBB(ren, cam, center, angle, hitW * 0.5f, hitH * 0.5f, {255, 255, 0, 255});
    }
};
