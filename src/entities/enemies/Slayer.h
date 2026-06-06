#pragma once
#include <SDL.h>
#include <cmath>
#include <vector>
#include <memory>
#include "entities/Enemy.h"
#include "entities/attacks/HitZone.h"
#include "core/Animation.h"
#include "core/Camera2D.h"
#include "math/Vec2.h"
#include "math/Easing.h"

enum class SlayerAction { Chase, Prep, Lunge };

class Slayer : public Enemy {
public:
    EnemyType GetType() const override { return EnemyType::Slayer; }

    Slayer(float x, float y) {
        pos        = {x, y};
        hitW       = 50.0f;
        hitH       = 80.0f;
        hitOffsetY = 0.0f;
        _maxHp     = 4;
        _hp        = _maxHp;
        _curAnim   = &_idleAnim;

        _prepAnim.SetFrameTime(_prepTime / _prepAnim.GetFrameLen());
        _lungeAnim.SetFrameTime((_lungeTime + _lungeRecoveryTime) / _lungeAnim.GetFrameLen());
    }

    void Update(float dt, const Vec2& playerPos, std::vector<std::unique_ptr<Attack>>& attacks, const World&) override {
        // 사망 또는 피격 경직 중에는 행동 로직을 건너뜀
        if (_isDead || IsHit()) {
            UpdateHitState(dt);
            UpdateAnim(dt);
            return;
        }

        if      (_curAction == SlayerAction::Chase) UpdateChase(dt, playerPos);
        else if (_curAction == SlayerAction::Prep)  UpdatePrep(dt, attacks);
        else if (_curAction == SlayerAction::Lunge) UpdateLunge(dt);

        if (_busyTimer      > 0.0f) _busyTimer      -= dt;
        if (_lungeCoolTimer > 0.0f) _lungeCoolTimer -= dt;
        if (_prepTimer      > 0.0f) _prepTimer      -= dt;
        if (_lungeTimer     > 0.0f) _lungeTimer     -= dt;
        _sineTimer                                  += dt;  // sin은 주기함수라 누적되어도 무관

        UpdateHitState(dt);
        UpdateAnim(dt);
    }

    void Render(SDL_Renderer* ren, const Camera2D& cam) override {
        SDL_Rect dst = cam.WorldToScreen(pos.x - _frameW * 0.5f, pos.y - _frameH, (float)_frameW, (float)_frameH);
        SDL_RendererFlip flip = (_curFacing == Facing::Left) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
        RenderSprite(ren, &dst, flip);

        if (_isDead) return;

        // 런지 이동 중에만 히트박스를 숨김
        if (_curAction != SlayerAction::Lunge || _lungeTimer <= 0.0f) RenderHitbox(ren, cam);
        if (_curAction == SlayerAction::Prep)  RenderAttackPreview(ren, cam, _lungeStartPos, _lungeAngle, _lungeDist, _lungeHitH);
        RenderHPBar(ren, cam);
    }

private:
    float _chaseSpeed    = 150.0f;
    float _maxLungeRange = 200.0f;  // Prep 트리거 거리 (px)

    // S자 추격 궤적에 사용되는 주기와 편향 강도
    float _sineFreq     = 5.24f;  // 사인 주기 (rad/s)
    float _sineStrength = 1.5f;   // 편향 강도

    float _prepTime          = 0.7f;    // Prep 지속 시간 (s)
    float _lungeDist         = 325.0f;  // 돌진 거리 (px)
    float _lungeMaxSpeed     = 1300.0f; // 돌진 피크 속도 (px/s)
    float _lungeHitH         = 70.0f;   // 히트박스 수직 폭 (px)
    int   _lungeDamage       = 1;
    float _lungeRecoveryTime = 0.5f;    // 런지 후딜 (s)
    float _minLungeCoolTime  = 1.5f;    // 런지 쿨타임 하한 (s)
    float _maxLungeCoolTime  = 3.0f;    // 런지 쿨타임 상한 (s)

    int _frameW = 128;
    int _frameH = 96;

    Animation _idleAnim  = {64*6 + 96*5 + 64*4, 0, 1, 128, 96, 0.1f, true };
    Animation _moveAnim  = {64*6 + 96*5 + 64*4, 1, 6, 128, 96, 0.1f, true };
    Animation _prepAnim  = {64*6 + 96*5 + 64*4, 2, 3, 128, 96, 0.0f, false};
    Animation _lungeAnim = {64*6 + 96*5 + 64*4, 3, 3, 128, 96, 0.0f, false};

    SlayerAction _curAction    = SlayerAction::Chase;
    float _lungeCoolTimer      = 0.0f;                             // 런지 쿨타임 잔여 시간 (s)
    float _prepTimer           = 0.0f;                             // Prep 잔여 시간 (s)
    float _lungeTime           = 1.5f * _lungeDist / _lungeMaxSpeed; // 돌진 총 지속 시간 (s)
    float _lungeTimer          = 0.0f;                             // Lunge 잔여 시간 (s)
    Vec2  _lungeDir;                                               // 돌진 방향 단위벡터
    float _lungeAngle          = 0.0f;                             // 돌진 방향각 (deg), Prep 진입 시 갱신
    Vec2  _lungeStartPos;                                          // 돌진 시작 위치 (미리보기 렌더링 기준)
    float _sineTimer           = 0.0f;                             // S자 사인 위상 누적 (s)

    void StartChase() {
        _curAction       = SlayerAction::Chase;
        _isArmored       = false;
        _isContactDamage = true;
        _lungeCoolTimer  = GetRandomBetween(_minLungeCoolTime, _maxLungeCoolTime);
    }

    void StartPrep(const Vec2& playerPos) {
        Vec2 raw = playerPos - Center();
        if (raw.Length() == 0.0f) return;
        _lungeDir      = raw.Normalized();
        _lungeAngle    = _lungeDir.ToDeg();
        _lungeStartPos = Center();
        _prepTimer     = _prepTime;
        _curAction     = SlayerAction::Prep;
        speed          = 0.0f;
        _isArmored     = true;
        UpdateFacing(_lungeDir);
    }

    void StartLunge(std::vector<std::unique_ptr<Attack>>& attacks) {
        Vec2 bodyOffset = {0.0f, -hitH * 0.5f + hitOffsetY};
        attacks.push_back(std::make_unique<HitZone>(pos + bodyOffset, _lungeAngle, hitW, _lungeHitH, _lungeDamage, _lungeTime, pos, Team::Enemy));
        HitZone* box = static_cast<HitZone*>(attacks.back().get());
        box->SetFollow(&pos, bodyOffset);

        _lungeTimer      = _lungeTime;
        _busyTimer       = _lungeTime + _lungeRecoveryTime;
        _curAction       = SlayerAction::Lunge;
        _isContactDamage = false;
        _isArmored       = true;
    }

    void UpdateChase(float dt, const Vec2& playerPos) {
        float dist = DistTo(playerPos);
        // 쿨타임이 끝나고 사정거리 안이면 Prep으로 전환
        if (_lungeCoolTimer <= 0.0f && dist < _maxLungeRange) {
            StartPrep(playerPos);
            return;
        }
        if (dist < 5.0f) return;  // 겹쳤을 때 facing 흔들림 방지
        Vec2 playerDir = DirTo(playerPos);
        Vec2 perp      = {-playerDir.y, playerDir.x};
        // 사인 파형으로 수직 편향을 주어 S자 궤적으로 추격
        Vec2 dir       = (playerDir + perp * std::sin(_sineTimer * _sineFreq) * _sineStrength).Normalized();
        UpdateFacing(playerDir);
        moveDir = dir;
        speed   = _chaseSpeed;
        pos    += moveDir * speed * dt;
    }

    void UpdatePrep(float dt, std::vector<std::unique_ptr<Attack>>& attacks) {
        if (_prepTimer <= 0.0f) StartLunge(attacks);
    }

    void UpdateLunge(float dt) {
        if (_lungeTimer <= 0.0f) {
            _isContactDamage = true;
            _isArmored       = false;
            if (!IsBusy()) StartChase();
            return;
        }
        pos += _lungeDir * EaseOut(_lungeDist, _lungeTime, _lungeTimer) * dt;
    }

    void UpdateAnim(float dt) {
        Animation* next;
        if      (_isDead)                             next = &_idleAnim;
        else if (_curAction == SlayerAction::Chase)   next = &_moveAnim;
        else if (_curAction == SlayerAction::Prep)    next = &_prepAnim;
        else if (_curAction == SlayerAction::Lunge)   next = &_lungeAnim;
        else                                          next = &_idleAnim;
        if (next != _curAnim) {
            _curAnim = next;
            _curAnim->Reset();
        }
        _curAnim->Update(dt);
    }
};
