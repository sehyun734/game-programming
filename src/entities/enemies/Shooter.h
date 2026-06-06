#pragma once
#include <SDL.h>
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <vector>
#include <memory>
#include "entities/Enemy.h"
#include "entities/attacks/Projectile.h"
#include "core/Animation.h"
#include "core/Camera2D.h"
#include "math/Vec2.h"
#include "math/Easing.h"

enum class ShooterAction { Prowl, Escape, Windup, Fire };

class Shooter : public Enemy {
public:
    EnemyType GetType() const override { return EnemyType::Shooter; }

    Shooter(float x, float y) {
        pos        = {x, y};
        hitW       = 35.0f;
        hitH       = 70.0f;
        hitOffsetY = 0.0f;
        _maxHp     = 2;
        _hp        = _maxHp;
        _curAnim   = &_idleAnim;

        _escapeAnim.SetFrameTime(_escapeTime / _escapeAnim.GetFrameLen());
        _windupAnim.SetFrameTime(_windupTime / _windupAnim.GetFrameLen());
        _fireAnim.SetFrameTime(_fireTime     / _fireAnim.GetFrameLen());

        _fireCoolTimer = GetRandomBetween(_minFireCoolTime, _maxFireCoolTime);
        _prowlTimer    = GetRandomBetween(_minProwlTime, _maxProwlTime);
        _prowlSign     = (rand() % 2) ? 1.0f : -1.0f;
    }

    void Update(float dt, const Vec2& playerPos, std::vector<std::unique_ptr<Attack>>& attacks, const World&) override {
        // 사망 또는 피격 경직 중에는 행동 로직을 건너뜀
        if (_isDead || IsHit()) {
            UpdateHitState(dt);
            UpdateAnim(dt);
            return;
        }

        if      (_curAction == ShooterAction::Prowl)  UpdateProwl(dt, playerPos, attacks);
        else if (_curAction == ShooterAction::Escape) UpdateEscape(dt);
        else if (_curAction == ShooterAction::Windup) UpdateWindup(dt);
        else if (_curAction == ShooterAction::Fire)   UpdateFire(dt, playerPos, attacks);

        if (_fireCoolTimer   > 0.0f) _fireCoolTimer   -= dt;
        if (_escapeCoolTimer > 0.0f) _escapeCoolTimer -= dt;
        if (_escapeTimer     > 0.0f) _escapeTimer     -= dt;
        if (_windupTimer     > 0.0f) _windupTimer     -= dt;
        if (_fireTimer       > 0.0f) _fireTimer       -= dt;
        if (_burstTimer      > 0.0f) _burstTimer      -= dt;
        if (_prowlTimer      > 0.0f) _prowlTimer      -= dt;

        UpdateHitState(dt);
        UpdateAnim(dt);
    }

    void Render(SDL_Renderer* ren, const Camera2D& cam) override {
        SDL_Rect dst = cam.WorldToScreen(pos.x - _frameW * 0.5f, pos.y - _frameH, (float)_frameW, (float)_frameH);
        SDL_RendererFlip flip = (_curFacing == Facing::Left) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
        RenderSprite(ren, &dst, flip);

        if (_isDead) return;
        RenderHitbox(ren, cam);
        RenderHPBar(ren, cam);
    }

    // Windup 도중 피격 시 공격을 취소하고 Prowl로 복귀
    void TakeHit(Vec2 dir, int dmg) override {
        if (_curAction == ShooterAction::Windup) StartProwl();
        Actor::TakeHit(dir, dmg);
    }

private:
    float _minRange     = 150.0f;  // 유지 거리 하한 (px)
    float _maxRange     = 300.0f;  // 유지 거리 상한 (px)
    float _prowlSpeed   = 90.0f;   // 배회 속도 (px/s)
    float _minProwlTime = 1.0f;    // 배회 방향 전환 간격 하한 (s)
    float _maxProwlTime = 2.5f;    // 배회 방향 전환 간격 상한 (s)

    float _maxEscapeRange    = 150.0f;  // 이탈 트리거 거리 (px)
    float _escapeDist        = 200.0f;  // 이탈 이동 거리 (px)
    float _escapeMaxSpeed    = 750.0f;  // 이탈 피크 속도 (px/s)
    float _minEscapeCoolTime = 1.5f;    // 이탈 쿨타임 하한 (s)
    float _maxEscapeCoolTime = 3.0f;    // 이탈 쿨타임 상한 (s)

    float _minFireCoolTime   = 2.0f;    // 공격 간격 하한 (s)
    float _maxFireCoolTime   = 4.0f;    // 공격 간격 상한 (s)
    float _windupTime        = 0.9f;    // Windup 지속 시간 (s)
    float _fireTime          = 0.6f;    // Fire 지속 시간 (s)
    float _burstIntervalTime = 0.12f;   // 연사 간격 (s)
    int   _burstCount        = 3;       // 연사 발수
    float _projSpeed         = 400.0f;  // 투사체 속도 (px/s)
    float _projLifeTime      = 20.0f;   // 투사체 수명 (s)
    int   _projDamage        = 1;

    int _frameW = 128;
    int _frameH = 64;

    Animation _idleAnim   = {64*6 + 96*5, 0, 1, 128, 64, 0.1f, true };
    Animation _moveAnim   = {64*6 + 96*5, 1, 6, 128, 64, 0.1f, true };
    Animation _escapeAnim = {64*6 + 96*5, 2, 6, 128, 64, 0.0f, false};
    Animation _windupAnim = {64*6 + 96*5, 3, 3, 128, 64, 0.0f, false};
    Animation _fireAnim   = {64*6 + 96*5, 3, 3, 128, 64, 0.0f, false, true};

    ShooterAction _curAction     = ShooterAction::Prowl;
    float _fireCoolTimer         = 0.0f;  // 다음 Windup까지 잔여 시간 (s)
    float _escapeCoolTimer       = 0.0f;  // 이탈 쿨타임 잔여 시간 (s)
    float _escapeTime            = 1.5f * _escapeDist / _escapeMaxSpeed;  // 이탈 총 지속 시간 (s)
    float _escapeTimer           = 0.0f;  // 이탈 대시 잔여 시간 (s)
    Vec2  _escapeDir;                     // 이탈 방향 단위벡터
    float _windupTimer           = 0.0f;  // Windup 잔여 시간 (s)
    float _fireTimer             = 0.0f;  // Fire 잔여 시간 (s)
    float _burstTimer            = 0.0f;  // 연사 간격 타이머 (s)
    int   _curBurstCount         = 0;     // 현재 연사 횟수
    float _prowlTimer            = 0.0f;  // 다음 방향 전환까지 잔여 시간 (s)
    float _prowlSign             = 1.0f;  // 수직 배회 방향. 전환마다 1 또는 음수 1로 랜덤 결정

    void StartProwl() {
        _curAction = ShooterAction::Prowl;
        speed      = 0.0f;
        _isArmored = false;
    }

    void StartEscape(const Vec2& playerPos) {
        Vec2 raw     = pos - playerPos;
        _escapeDir   = (raw.Length() > 0.0f) ? raw.Normalized() : Vec2{1.0f, 0.0f};
        _escapeTimer = _escapeTime;
        _curAction   = ShooterAction::Escape;
        speed        = 0.0f;
    }

    void StartWindup(const Vec2& playerPos) {
        UpdateFacing(DirTo(playerPos));
        _windupTimer = _windupTime;
        _curAction   = ShooterAction::Windup;
        speed        = 0.0f;
        _isArmored   = false;
    }

    void StartFire() {
        _curAction      = ShooterAction::Fire;
        _fireTimer      = _fireTime;
        _curBurstCount  = 0;
        _burstTimer     = 0.0f;
        speed           = 0.0f;
        _isArmored      = true;
    }

    void UpdateProwl(float dt, const Vec2& playerPos, std::vector<std::unique_ptr<Attack>>& attacks) {
        float dist     = DistTo(playerPos);
        Vec2  toPlayer = DirTo(playerPos);
        Vec2  perp     = {-toPlayer.y, toPlayer.x};  // 플레이어 기준 수직(공전) 방향

        // 일정 시간마다 배회 방향을 랜덤으로 전환
        if (_prowlTimer <= 0.0f) {
            _prowlSign  = (rand() % 2) ? 1.0f : -1.0f;
            _prowlTimer = GetRandomBetween(_minProwlTime, _maxProwlTime);
        }

        Vec2 dir;
        if      (dist > _maxRange) dir = toPlayer;               // 유지거리 바깥이면 접근
        else if (dist < _minRange) dir = toPlayer * -1.0f;       // 유지거리 안쪽이면 후퇴
        else                       dir = (toPlayer * 0.3f + perp * _prowlSign).Normalized();  // 유지거리 밴드에서 옆으로 배회

        UpdateFacing(toPlayer);
        moveDir = dir;
        speed   = _prowlSpeed;
        pos    += moveDir * speed * dt;

        // 플레이어가 너무 가까우면 이탈 시도. 쿨타임이 남아 있으면 생략
        if (dist < _maxEscapeRange && _escapeCoolTimer <= 0.0f)               StartEscape(playerPos);
        if (_fireCoolTimer <= 0.0f && dist >= _minRange && dist <= _maxRange) StartWindup(playerPos);
    }

    void UpdateEscape(float dt) {
        if (_escapeTimer <= 0.0f) {
            _escapeCoolTimer = GetRandomBetween(_minEscapeCoolTime, _maxEscapeCoolTime);
            StartProwl();
            return;
        }
        pos += _escapeDir * EaseOut(_escapeDist, _escapeTime, _escapeTimer) * dt;
    }

    void UpdateWindup(float dt) {
        if (_windupTimer <= 0.0f) StartFire();
    }

    void UpdateFire(float dt, const Vec2& playerPos, std::vector<std::unique_ptr<Attack>>& attacks) {
        if (_fireTimer <= 0.0f) {
            _fireCoolTimer = GetRandomBetween(_minFireCoolTime, _maxFireCoolTime);
            StartProwl();
            return;
        }
        // 연사 횟수가 남아 있고 발사 간격이 지났을 때 투사체 발사
        if (_curBurstCount < _burstCount && _burstTimer <= 0.0f) {
            Vec2 dir = DirTo(playerPos);
            attacks.push_back(std::make_unique<Projectile>(Center(), dir, _projSpeed, _projDamage, _projLifeTime, Team::Enemy));
            _curBurstCount++;
            _burstTimer = _burstIntervalTime;
        }
    }

    void UpdateAnim(float dt) {
        Animation* next;
        if      (_isDead)                               next = &_idleAnim;
        else if (_curAction == ShooterAction::Prowl)    next = &_moveAnim;
        else if (_curAction == ShooterAction::Escape)   next = &_escapeAnim;
        else if (_curAction == ShooterAction::Windup)   next = &_windupAnim;
        else if (_curAction == ShooterAction::Fire)     next = &_fireAnim;
        else                                            next = &_idleAnim;
        if (next != _curAnim) {
            _curAnim = next;
            _curAnim->Reset();
        }
        _curAnim->Update(dt);
    }
};
