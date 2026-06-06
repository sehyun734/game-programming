#pragma once
#include <SDL.h>
#include <cmath>
#include <algorithm>
#include "entities/Attack.h"
#include "entities/attacks/HitZone.h"
#include "math/Vec2.h"
#include "core/Camera2D.h"
#include "helper/Draw.h"

class Missile : public Attack {
public:
    Missile(const Vec2& center, const Vec2& dir, float initSpeed,
            float tRate, float acc, float maxSpd, int dmg, float lifeTime, const Vec2* target,
            int explDmg, float explW, float explH, float explTime) {
        pos            = center;
        moveDir        = dir;
        speed          = initSpeed;
        hitW           = 20.0f;
        hitH           = 10.0f;
        hitOffsetY     = hitH * 0.5f;
        _team          = Team::Enemy;
        _isDeflectable = true;
        _damage        = dmg;
        _renderTimer   = lifeTime;
        _sourcePos     = center;
        _turnRate      = tRate;
        _accel         = acc;
        _maxSpeed      = maxSpd;
        _targetPos     = target;
        _explodeDamage = explDmg;
        _explodeW      = explW;
        _explodeH      = explH;
        _explodeTime   = explTime;
    }

    // 반사되면 추적을 해제하고 직선 비행으로 전환
    void Deflect(Vec2 dir, Vec2 newSourcePos) override {
        Attack::Deflect(dir, newSourcePos);
        _targetPos = nullptr;
    }

    // 수명 종료 시 폭발 HitZone 생성
    void OnDeactivate(std::vector<std::unique_ptr<Attack>>& attacks) override {
        attacks.push_back(std::make_unique<HitZone>(pos, 0.0f, _explodeW, _explodeH, _explodeDamage, _explodeTime, pos, GetTeam()));
    }

    void Update(float dt) override {
        // 추적 대상이 있을 때만 유도 방향을 보정, 반사된 미사일은 직선 비행
        if (_targetPos) {
            Vec2  toTarget = (*_targetPos - pos).Normalized();
            // 외적 부호로 목표가 현재 방향 기준 좌우 어느 쪽인지 판별
            float cross    = moveDir.x * toTarget.y - moveDir.y * toTarget.x;
            // acos 입력 안전성을 위해 내적을 -1 ~ 1로 클램프
            float cosA     = std::clamp(moveDir.Dot(toTarget), -1.0f, 1.0f);
            // 선회속도 제한 내에서 목표 방향으로 최대한 회전
            float rot      = std::min(std::acos(cosA), _turnRate * dt);
            if (cross < 0.0f) rot = -rot;  // 좌측이면 음수 방향으로 회전
            float c = std::cos(rot), s = std::sin(rot);
            // 2D 회전 행렬을 적용해 방향벡터 갱신
            moveDir = Vec2{moveDir.x*c - moveDir.y*s, moveDir.x*s + moveDir.y*c}.Normalized();
        }
        speed = std::min(speed + _accel * dt, _maxSpeed);
        pos  += moveDir * speed * dt;
        _renderTimer -= dt;
        if (_renderTimer <= 0.0f) _isActive = false;
    }

    void Render(SDL_Renderer* ren, const Camera2D& cam) override {
        float angle = moveDir.ToDeg();
        FillOBB(ren, cam, pos, angle, hitW * 0.5f, hitH * 0.5f, {255, 120, 30, 255});
    }

private:
    float _explodeW      = 0.0f;   // 폭발 히트박스 가로 (px)
    float _explodeH      = 0.0f;   // 폭발 히트박스 세로 (px)
    float _explodeTime   = 0.0f;   // 폭발 지속 시간 (s)
    int   _explodeDamage = 0;      // 폭발 데미지
    float _turnRate      = 0.0f;   // 미사일 선회속도 (rad/s)
    float _accel         = 0.0f;   // 미사일 가속도 (px/s²)
    float _maxSpeed      = 0.0f;   // 미사일 최대 속도 (px/s)
    const Vec2* _targetPos = nullptr;  // 추적 대상 위치 포인터, 반사 후에는 nullptr
};
