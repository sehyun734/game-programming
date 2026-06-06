#pragma once
#include <SDL.h>
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <vector>
#include <memory>
#include "entities/Enemy.h"
#include "entities/attacks/HitZone.h"
#include "entities/attacks/Missile.h"
#include "core/Animation.h"
#include "core/Camera2D.h"
#include "math/Vec2.h"

enum class WardenAction { Chase, MissilePrep, Missile, LungePrep, Lunge };

class Warden : public Enemy {
public:
    EnemyType GetType() const override { return EnemyType::Warden; }

    Warden(float x, float y) {
        pos        = {x, y};
        hitW       = 70.0f;
        hitH       = 90.0f;
        hitOffsetY = 0.0f;
        _maxHp     = 5;
        _hp        = _maxHp;
        _curAnim   = &_moveAnim;

        _missilePrepAnim.SetFrameTime(_missilePrepTime / _missilePrepAnim.GetFrameLen());
        _missileFireAnim.SetFrameTime(_missileTime     / _missileFireAnim.GetFrameLen());
        _lungePrepAnim.SetFrameTime(_lungePrepTime     / _lungePrepAnim.GetFrameLen());
        _lungeChargeAnim.SetFrameTime((_lungeTime + _lungeRecoveryTime) / _lungeChargeAnim.GetFrameLen());
        _attackCoolTimer = GetRandomBetween(_minAttackTime, _maxAttackTime);
    }

    void Update(float dt, const Vec2& playerPos, std::vector<std::unique_ptr<Attack>>& attacks, const World&) override {
        // 사망 또는 피격 경직 중에는 행동 로직을 건너뜀
        if (_isDead || IsHit()) {
            UpdateHitState(dt);
            UpdateAnim(dt);
            return;
        }

        if      (_curAction == WardenAction::Chase)       UpdateChase(dt, playerPos);
        else if (_curAction == WardenAction::MissilePrep) UpdateMissilePrep(dt, playerPos, attacks);
        else if (_curAction == WardenAction::Missile)     UpdateMissile(dt);
        else if (_curAction == WardenAction::LungePrep)   UpdateLungePrep(dt, attacks);
        else if (_curAction == WardenAction::Lunge)       UpdateLunge(dt, playerPos);

        if (_busyTimer        > 0.0f) _busyTimer        -= dt;
        if (_attackCoolTimer  > 0.0f) _attackCoolTimer  -= dt;
        if (_missilePrepTimer > 0.0f) _missilePrepTimer -= dt;
        if (_missileTimer     > 0.0f) _missileTimer     -= dt;
        if (_lungePrepTimer   > 0.0f) _lungePrepTimer   -= dt;
        if (_lungeTimer       > 0.0f) _lungeTimer       -= dt;

        UpdateHitState(dt);
        UpdateAnim(dt);
    }

    void Render(SDL_Renderer* ren, const Camera2D& cam) override {
        SDL_Rect dst = cam.WorldToScreen(pos.x - _frameW * 0.5f, pos.y - _frameH, (float)_frameW, (float)_frameH);
        SDL_RendererFlip flip = (_curFacing == Facing::Left) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
        RenderSprite(ren, &dst, flip);

        if (_isDead) return;

        // 런지 이동 중에만 히트박스를 숨김
        if (_curAction != WardenAction::Lunge || _lungeTimer <= 0.0f) RenderHitbox(ren, cam);
        if (_curAction == WardenAction::LungePrep) RenderAttackPreview(ren, cam, _lungeStartPos, _lungeAngle, _lungeDist, _lungeHitH);
        RenderHPBar(ren, cam);
    }

private:
    float _chaseSpeed     = 110.0f;
    float _maxAttackRange = 400.0f;  // 공격 결정 트리거 거리 (px)
    float _maxLungeRange  = 200.0f;  // 런지/미사일 전환 기준 거리 (px)
    float _minAttackTime  = 1.0f;    // 공격 결정 간격 하한 (s)
    float _maxAttackTime  = 3.0f;    // 공격 결정 간격 상한 (s)

    float _missilePrepTime  = 0.8f;    // MissilePrep 지속 시간 (s)
    float _missileTime      = 0.4f;    // Missile 지속 시간 (s)
    float _missileInitSpeed = 80.0f;   // 미사일 초기 속도 (px/s)
    float _missileTurnRate  = 1.5f;    // 미사일 선회속도 (rad/s)
    float _missileAccel     = 600.0f;  // 미사일 가속도 (px/s²)
    float _missileMaxSpeed  = 500.0f;  // 미사일 최대 속도 (px/s)
    float _missileLifeTime  = 2.0f;    // 미사일 수명 (s)
    int   _missileDamage    = 1;
    float _explodeW         = 80.0f;   // 폭발 히트박스 가로 (px)
    float _explodeH         = 80.0f;   // 폭발 히트박스 세로 (px)
    float _explodeTime      = 0.2f;    // 폭발 지속 시간 (s)
    int   _explodeDamage    = 1;

    float _lungePrepTime     = 0.7f;    // LungePrep 지속 시간 (s)
    float _lungeDist         = 125.0f;  // 돌진 거리 (px)
    float _lungeMaxSpeed     = 1200.0f; // 돌진 피크 속도 (px/s)
    float _lungeWindowTime   = 0.0f;    // 연속 런지 간격 (s)
    float _lungeRecoveryTime = 0.5f;    // 런지 후딜 (s)
    float _lungeHitH         = 70.0f;   // 히트박스 수직 폭 (px)
    int   _lungeDamage       = 1;
    int   _lungeCount        = 2;       // 연속 런지 횟수

    int _frameW = 128;
    int _frameH = 96;

    Animation _idleAnim        = {6*64, 0, 1, 128, 96, 0.1f, true };
    Animation _moveAnim        = {6*64, 1, 6, 128, 96, 0.1f, true };
    Animation _missilePrepAnim = {6*64, 2, 3, 128, 96, 0.0f, false};
    Animation _missileFireAnim = {6*64, 2, 3, 128, 96, 0.0f, false, true};
    Animation _lungePrepAnim   = {6*64, 3, 3, 128, 96, 0.0f, false};
    Animation _lungeChargeAnim = {6*64, 4, 3, 128, 96, 0.0f, false};

    WardenAction _curAction    = WardenAction::Chase;
    float _attackCoolTimer     = 0.0f;                             // 다음 공격 결정까지 잔여 시간 (s)
    float _missilePrepTimer    = 0.0f;                             // MissilePrep 잔여 시간 (s)
    float _missileTimer        = 0.0f;                             // Missile 잔여 시간 (s)
    float _lungeTime           = 1.5f * _lungeDist / _lungeMaxSpeed; // 돌진 총 지속 시간 (s)
    float _lungePrepTimer      = 0.0f;                             // LungePrep 잔여 시간 (s)
    float _lungeTimer          = 0.0f;                             // Lunge 잔여 시간 (s)
    Vec2  _lungeDir;                                               // 돌진 방향 단위벡터
    float _lungeAngle          = 0.0f;                             // 돌진 방향각 (deg), LungePrep 진입 시 갱신
    Vec2  _lungeStartPos;                                          // 돌진 시작 위치 (미리보기 렌더링 기준)
    int   _curLungeCount       = 0;                                // 현재 연속 런지 횟수

    void StartChase() {
        _curAction         = WardenAction::Chase;
        _isArmored         = false;
        _isContactDamage   = true;
        _attackCoolTimer   = GetRandomBetween(_minAttackTime, _maxAttackTime);
    }

    void StartMissilePrep(const Vec2& playerPos) {
        UpdateFacing(DirTo(playerPos));
        _missilePrepTimer = _missilePrepTime;
        _curAction        = WardenAction::MissilePrep;
        _isArmored        = true;
    }

    void StartMissile(const Vec2& playerPos, std::vector<std::unique_ptr<Attack>>& attacks) {
        Vec2 dir = DirTo(playerPos);
        attacks.push_back(std::make_unique<Missile>(Center(), dir, _missileInitSpeed, _missileTurnRate, _missileAccel, _missileMaxSpeed, _missileDamage, _missileLifeTime, &playerPos, _explodeDamage, _explodeW, _explodeH, _explodeTime));
        _missileTimer = _missileTime;
        _curAction    = WardenAction::Missile;
        _isArmored    = false;
    }

    void StartLungePrep(const Vec2& playerPos) {
        Vec2 raw = playerPos - Center();
        if (raw.Length() == 0.0f) return;
        _lungeDir        = raw.Normalized();
        _lungeAngle      = _lungeDir.ToDeg();
        _lungeStartPos   = Center();
        _lungePrepTimer  = _lungePrepTime;
        _curAction       = WardenAction::LungePrep;
        _isContactDamage = false;
        _isArmored       = true;
        speed            = 0.0f;
        UpdateFacing(_lungeDir);
    }

    void StartLunge(std::vector<std::unique_ptr<Attack>>& attacks) {
        Vec2 bodyOffset = {0.0f, -hitH * 0.5f + hitOffsetY};
        attacks.push_back(std::make_unique<HitZone>(pos + bodyOffset, _lungeAngle, hitW, _lungeHitH, _lungeDamage, _lungeTime, pos, Team::Enemy));
        HitZone* box = static_cast<HitZone*>(attacks.back().get());
        box->SetFollow(&pos, bodyOffset);

        _lungeTimer      = _lungeTime;
        _curLungeCount++;
        // 연속 런지가 남아 있으면 짧은 인터벌, 마지막이면 후딜 적용
        _busyTimer       = _lungeTime + (_curLungeCount < _lungeCount ? _lungeWindowTime : _lungeRecoveryTime);
        _curAction       = WardenAction::Lunge;
        _isContactDamage = false;
        _isArmored       = true;
    }

    void UpdateChase(float dt, const Vec2& playerPos) {
        float dist = DistTo(playerPos);
        // 쿨타임이 끝나고 공격 사정거리 안이면 거리에 따라 미사일 또는 런지 선택
        if (_attackCoolTimer <= 0.0f && dist < _maxAttackRange) {
            _attackCoolTimer = GetRandomBetween(_minAttackTime, _maxAttackTime);
            if (dist >= _maxLungeRange) StartMissilePrep(playerPos);
            else { _curLungeCount = 0; StartLungePrep(playerPos); }
        }
        if (dist < 5.0f) return;  // 겹쳤을 때 facing 흔들림 방지
        Vec2 playerDir = DirTo(playerPos);
        UpdateFacing(playerDir);
        moveDir = playerDir;
        speed   = _chaseSpeed;
        pos    += moveDir * speed * dt;
    }

    void UpdateMissilePrep(float dt, const Vec2& playerPos, std::vector<std::unique_ptr<Attack>>& attacks) {
        if (_missilePrepTimer <= 0.0f) StartMissile(playerPos, attacks);
    }

    void UpdateMissile(float dt) {
        if (_missileTimer <= 0.0f) StartChase();
    }

    void UpdateLungePrep(float dt, std::vector<std::unique_ptr<Attack>>& attacks) {
        if (_lungePrepTimer <= 0.0f) StartLunge(attacks);
    }

    void UpdateLunge(float dt, const Vec2& playerPos) {
        if (_lungeTimer <= 0.0f) {
            _isContactDamage = true;
            _isArmored       = false;
            if (!IsBusy()) {
                // busyTimer가 끝났을 때 연속 런지가 남아 있으면 다음 Prep으로, 아니면 Chase로 복귀
                if (_curLungeCount < _lungeCount) StartLungePrep(playerPos);
                else { _curLungeCount = 0; StartChase(); }
            }
            return;
        }
        pos += _lungeDir * EaseOut(_lungeDist, _lungeTime, _lungeTimer) * dt;
    }

    void UpdateAnim(float dt) {
        Animation* next;
        if      (_isDead)                                 next = &_idleAnim;
        else if (_curAction == WardenAction::Chase)       next = &_moveAnim;
        else if (_curAction == WardenAction::MissilePrep) next = &_missilePrepAnim;
        else if (_curAction == WardenAction::Missile)     next = &_missileFireAnim;
        else if (_curAction == WardenAction::LungePrep)   next = &_lungePrepAnim;
        else if (_curAction == WardenAction::Lunge)       next = &_lungeChargeAnim;
        else                                              next = &_idleAnim;
        if (next != _curAnim) {
            _curAnim = next;
            _curAnim->Reset();
        }
        _curAnim->Update(dt);
    }
};
