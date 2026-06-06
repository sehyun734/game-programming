#pragma once
#include <SDL.h>
#include <cmath>
#include <cstdlib>
#include <vector>
#include <memory>
#include "entities/Actor.h"
#include "entities/Attack.h"
#include "core/Camera2D.h"
#include "helper/Draw.h"
#include "math/Vec2.h"
#include "world/World.h"

enum class EnemyType { Warden, Shooter, Slayer, Laserer, Shaman };

class Enemy : public Actor {
public:
    virtual ~Enemy() = default;
    virtual EnemyType GetType() const = 0;
    virtual void Update(float dt, const Vec2& playerPos, std::vector<std::unique_ptr<Attack>>& attacks, const World& world) {}
    virtual void Render(SDL_Renderer* ren, const Camera2D& cam) {}
    bool IsContactDamage() const { return _isContactDamage; }

protected:
    bool _isContactDamage = true;  // 몸통 접촉 시 플레이어에게 피해를 입힘

    // p 방향으로의 단위벡터를 반환, 거리가 0이면 오른쪽 방향을 기본값으로 사용
    Vec2  DirTo(const Vec2& p)  const { return (p - pos).Length() > 0.0f ? (p - pos).Normalized() : Vec2{1.0f, 0.0f}; }
    float DistTo(const Vec2& p) const { return (p - pos).Length(); }
    // min ~ max 범위에서 균일 분포 난수를 반환
    float GetRandomBetween(float min, float max) const { return min + (max - min) * ((float)rand() / (float)RAND_MAX); }

    // startPos에서 angle 방향으로 dist 길이의 공격 미리보기 OBB를 그림
    void RenderAttackPreview(SDL_Renderer* ren, const Camera2D& cam,
                             Vec2 startPos, float angle, float dist, float hitH) const {
        float rad    = angle * (float)M_PI / 180.0f;
        Vec2  center = startPos + Vec2{std::cos(rad), std::sin(rad)} * (dist * 0.5f);
        DrawOBB(ren, cam, center, angle, dist * 0.5f, hitH * 0.5f, {255, 255, 255, 255});
    }

    // center와 크기를 직접 지정하는 배치형 존 미리보기
    void RenderZonePreview(SDL_Renderer* ren, const Camera2D& cam,
                           Vec2 center, float w, float h) const {
        DrawOBB(ren, cam, center, 0.0f, w * 0.5f, h * 0.5f, {255, 255, 255, 255});
    }
};
