#pragma once
#include <SDL.h>
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <vector>
#include <memory>
#include "entities/Enemy.h"
#include "entities/attacks/HitZone.h"
#include "world/World.h"
#include "core/Animation.h"
#include "core/Camera2D.h"
#include "math/Vec2.h"
#include "math/Easing.h"

enum class LasererAction { Idle, Dash, Windup, Fire };

class Laserer : public Enemy {
public:
    EnemyType GetType() const override { return EnemyType::Laserer; }

    Laserer(float x, float y) {
        pos        = {x, y};
        hitW       = 35.0f;
        hitH       = 70.0f;
        hitOffsetY = 0.0f;
        _maxHp     = 2;
        _hp        = _maxHp;
        _curAnim   = &_idleAnim;

        _windupAnim.SetFrameTime(_windupTime / _windupAnim.GetFrameLen());
        _fireAnim.SetFrameTime(_fireTime     / _fireAnim.GetFrameLen());
    }

    void Update(float dt, const Vec2& playerPos, std::vector<std::unique_ptr<Attack>>& attacks, const World& world) override {
        // 사망 또는 피격 경직 중에는 행동 로직을 건너뜀
        if (_isDead || IsHit()) {
            UpdateHitState(dt);
            UpdateAnim(dt);
            return;
        }

        if      (_curAction == LasererAction::Idle)   UpdateIdle(playerPos, world);
        else if (_curAction == LasererAction::Dash)   UpdateDash(dt, playerPos, attacks);
        else if (_curAction == LasererAction::Windup) UpdateWindup(attacks);
        else if (_curAction == LasererAction::Fire)   UpdateFire(attacks);

        if (_laserCoolTimer > 0.0f) _laserCoolTimer -= dt;
        if (_dashCoolTimer  > 0.0f) _dashCoolTimer  -= dt;
        if (_dashTimer      > 0.0f) _dashTimer      -= dt;
        if (_windupTimer    > 0.0f) _windupTimer    -= dt;
        if (_fireTimer      > 0.0f) _fireTimer      -= dt;

        UpdateHitState(dt);
        UpdateAnim(dt);
    }

    void Render(SDL_Renderer* ren, const Camera2D& cam) override {
        SDL_Rect dst = cam.WorldToScreen(pos.x - _frameW * 0.5f, pos.y - _frameH, (float)_frameW, (float)_frameH);
        SDL_RendererFlip flip = (_curFacing == Facing::Left) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
        RenderSprite(ren, &dst, flip);

        // 사망 시 시체만 렌더링하고 미리보기, 히트박스, HP 바는 생략
        if (_isDead) return;

        // Windup 상태에서만 공격 미리보기 표시. Fire는 HitZone이 직접 렌더링
        if (_curAction == LasererAction::Windup) {
            float angle = _laserDir.ToDeg();
            RenderAttackPreview(ren, cam, Center(), angle, _laserLength, (float)_laserW);
        }
        RenderHitbox(ren, cam);
        RenderHPBar(ren, cam);
    }

    // Windup 도중 피격 시 공격을 취소하고 Idle로 복귀
    void TakeHit(Vec2 dir, int dmg) override {
        if (_curAction == LasererAction::Windup) StartIdle();
        Actor::TakeHit(dir, dmg);
    }

private:
    float _minRange = 250.0f;  // 유지 거리 하한 (px)
    float _maxRange = 450.0f;  // 유지 거리 상한 (px)

    float _minDashRange    = 150.0f;  // 대시 목표 최소 거리 (px)
    float _maxDashRange    = 250.0f;  // 대시 목표 최대 거리 (px)
    float _dashMaxSpeed    = 600.0f;  // 대시 피크 속도 (px/s)
    float _minDashCoolTime = 0.8f;    // 대시 쿨타임 하한 (s)
    float _maxDashCoolTime = 1.5f;    // 대시 쿨타임 상한 (s)

    float _windupTime       = 0.9f;   // Windup 지속 시간 (s)
    float _fireTime         = 0.5f;   // Fire 지속 시간 (s)
    float _minLaserCoolTime = 1.5f;   // 레이저 쿨타임 하한 (s)
    float _maxLaserCoolTime = 3.0f;   // 레이저 쿨타임 상한 (s)
    int   _laserDamage      = 1;
    int   _laserW           = 10;     // 레이저 히트박스 폭 (px)

    int _frameW = 128;
    int _frameH = 96;

    Animation _idleAnim   = {64*6 + 96*5 + 64*4 + 96*4, 0, 1, 128, 96, 0.1f, true };
    Animation _windupAnim = {64*6 + 96*5 + 64*4 + 96*4, 1, 3, 128, 96, 0.0f, false};
    Animation _fireAnim   = {64*6 + 96*5 + 64*4 + 96*4, 1, 3, 128, 96, 0.0f, false, true};
    Animation _dashAnim   = {64*6 + 96*5 + 64*4 + 96*4, 2, 6, 128, 96, 0.0f, false};

    LasererAction _curAction    = LasererAction::Idle;
    float _laserCoolTimer       = 0.0f;  // 레이저 쿨타임 잔여 시간 (s)
    float _dashCoolTimer        = 0.0f;  // 대시 쿨타임 잔여 시간 (s)
    float _dashTime             = 0.0f;  // 이번 대시 총 지속 시간. 거리에 따라 매 대시마다 재계산 (s)
    float _dashTimer            = 0.0f;  // 대시 잔여 시간 (s)
    Vec2  _dashDir;                      // 대시 방향 단위벡터
    float _dashDist             = 0.0f;  // 이번 대시 거리 (px)
    float _windupTimer          = 0.0f;  // Windup 잔여 시간 (s)
    float _fireTimer            = 0.0f;  // Fire 잔여 시간 (s)
    Vec2  _laserDir;                     // 레이저 발사 방향 단위벡터
    float _laserLength          = 0.0f;  // 레이저 길이. 벽까지의 레이캐스트 결과 (px)

    // 플레이어 주변 유지거리 궤도 위에서 대시 거리 조건을 만족하는 목표 지점 탐색
    Vec2 PickDashTarget(const Vec2& playerPos) const {
        for (int i = 0; i < 16; i++) {
            // 랜덤 각도와 유지거리 범위 내 거리로 플레이어 주변 궤도 위 후보점 결정
            float angle = ((float)rand() / (float)RAND_MAX) * 2.0f * (float)M_PI;
            float dist  = _minRange + ((float)rand() / (float)RAND_MAX) * (_maxRange - _minRange);
            Vec2  cand  = playerPos + Vec2{std::cos(angle), std::sin(angle)} * dist;
            float dashDist = (cand - pos).Length();
            // 대시 거리 범위 안에 있는 후보를 채택
            if (dashDist >= _minDashRange && dashDist <= _maxDashRange) return cand;
        }
        // 16번 시도에서 두 궤도 교집합을 못 찾으면 플레이어 방향으로 대시
        return pos + DirTo(playerPos) * _maxDashRange;
    }

    void StartIdle() {
        _curAction = LasererAction::Idle;
        speed      = 0.0f;
        _isArmored = false;
    }

    void StartDash(const Vec2& playerPos) {
        Vec2 target    = PickDashTarget(playerPos);
        Vec2 raw       = target - pos;
        _dashDist      = raw.Length();
        _dashDir       = (_dashDist > 0.0f) ? raw.Normalized() : Vec2{1.0f, 0.0f};
        _dashTime      = 2.0f * _dashDist / _dashMaxSpeed;
        _dashTimer     = _dashTime;
        _curAction     = LasererAction::Dash;
        speed          = 0.0f;
        _isArmored     = true;  // 대시 중 경직 방지
        _dashAnim.SetFrameTime(_dashTime / _dashAnim.GetFrameLen());
    }

    void StartWindup(const Vec2& playerPos, const World& world) {
        Vec2 dir     = playerPos - Center();
        _laserDir    = (dir.Length() > 0.0f) ? dir.Normalized() : Vec2{1.0f, 0.0f};
        // 레이저 방향으로 레이캐스트해 벽까지의 거리를 레이저 길이로 사용
        _laserLength = world.CastRay(Center(), _laserDir);
        _windupTimer = _windupTime;
        _curAction   = LasererAction::Windup;
        speed        = 0.0f;
    }

    void StartFire(std::vector<std::unique_ptr<Attack>>& attacks) {
        Vec2  mid   = Center() + _laserDir * (_laserLength * 0.5f);
        float angle = _laserDir.ToDeg();
        attacks.push_back(std::make_unique<HitZone>(mid, angle, _laserLength, (float)_laserW, _laserDamage, _fireTime, Center(), Team::Enemy));
        static_cast<HitZone*>(attacks.back().get())->SetFillColor({255, 80, 180, 200});
        _fireTimer = _fireTime;
        _curAction = LasererAction::Fire;
        _isArmored = true;
    }

    void UpdateIdle(const Vec2& playerPos, const World& world) {
        UpdateFacing(DirTo(playerPos));
        float dist = DistTo(playerPos);
        // 레이저 쿨타임이 끝나고 유지거리 범위 안이면 Windup 시작
        if      (_laserCoolTimer <= 0.0f && dist >= _minRange && dist <= _maxRange) StartWindup(playerPos, world);
        else if (_dashCoolTimer  <= 0.0f)                                           StartDash(playerPos);
    }

    void UpdateDash(float dt, const Vec2& playerPos, std::vector<std::unique_ptr<Attack>>& attacks) {
        if (_dashTimer <= 0.0f) {
            _dashCoolTimer = GetRandomBetween(_minDashCoolTime, _maxDashCoolTime);
            StartIdle();
            return;
        }
        UpdateFacing(DirTo(playerPos));
        pos += _dashDir * EaseOutIn(_dashDist, _dashTime, _dashTimer) * dt;
    }

    void UpdateWindup(std::vector<std::unique_ptr<Attack>>& attacks) {
        if (_windupTimer <= 0.0f) StartFire(attacks);
    }

    void UpdateFire(std::vector<std::unique_ptr<Attack>>& attacks) {
        if (_fireTimer <= 0.0f) {
            _laserCoolTimer = GetRandomBetween(_minLaserCoolTime, _maxLaserCoolTime);
            StartIdle();
        }
    }

    void UpdateAnim(float dt) {
        Animation* next;
        if      (_isDead)                               next = &_idleAnim;
        else if (_curAction == LasererAction::Dash)     next = &_dashAnim;
        else if (_curAction == LasererAction::Windup)   next = &_windupAnim;
        else if (_curAction == LasererAction::Fire)     next = &_fireAnim;
        else                                            next = &_idleAnim;
        if (next != _curAnim) {
            _curAnim = next;
            _curAnim->Reset();
        }
        _curAnim->Update(dt);
    }
};
