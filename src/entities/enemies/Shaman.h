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

enum class ShamanAction { Prowl, Prep, Cast };

// 샤먼이 Prep 단계에서 배치할 마법진의 위치와 크기
struct CastZone {
    Vec2  center;
    float w = 120.0f;
    float h = 80.0f;
};

class Shaman : public Enemy {
public:
    EnemyType GetType() const override { return EnemyType::Shaman; }

    Shaman(float x, float y) {
        pos        = {x, y};
        hitW       = 35.0f;
        hitH       = 70.0f;
        hitOffsetY = 0.0f;
        _maxHp     = 2;
        _hp        = _maxHp;
        _curAnim   = &_idleAnim;

        _prepAnim.SetFrameTime(_prepTime / _prepAnim.GetFrameLen());
        _castAnim.SetFrameTime(_castTime / _castAnim.GetFrameLen());

        _castCoolTimer = GetRandomBetween(_minAttackTime, _maxAttackTime);
        _prowlSign     = (rand() % 2) ? 1.0f : -1.0f;
    }

    void Update(float dt, const Vec2& playerPos, std::vector<std::unique_ptr<Attack>>& attacks, const World& world) override {
        // 사망 또는 피격 경직 중에는 행동 로직을 건너뜀
        if (_isDead || IsHit()) {
            UpdateHitState(dt);
            UpdateAnim(dt);
            return;
        }

        if      (_curAction == ShamanAction::Prowl) UpdateProwl(dt, playerPos, world);
        else if (_curAction == ShamanAction::Prep)  UpdatePrep(dt, attacks);
        else if (_curAction == ShamanAction::Cast)  UpdateCast(dt);

        if (_castCoolTimer > 0.0f) _castCoolTimer -= dt;
        if (_prepTimer     > 0.0f) _prepTimer     -= dt;
        if (_castTimer     > 0.0f) _castTimer     -= dt;

        UpdateHitState(dt);
        UpdateAnim(dt);
    }

    void Render(SDL_Renderer* ren, const Camera2D& cam) override {
        SDL_Rect dst = cam.WorldToScreen(pos.x - _frameW * 0.5f, pos.y - _frameH, (float)_frameW, (float)_frameH);
        SDL_RendererFlip flip = (_curFacing == Facing::Left) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
        RenderSprite(ren, &dst, flip);

        if (_isDead) return;

        // Prep 단계에서 배치 예정 마법진을 미리보기로 표시
        if (_curAction == ShamanAction::Prep)
            for (const auto& z : _pendingZones)
                RenderZonePreview(ren, cam, z.center, z.w, z.h);
        RenderHitbox(ren, cam);
        RenderHPBar(ren, cam);
    }

private:
    float _minRange   = 150.0f;  // 유지 거리 하한 (px)
    float _maxRange   = 300.0f;  // 유지 거리 상한 (px)
    float _prowlSpeed = 80.0f;   // 배회 속도 (px/s)

    float _minAttackTime = 2.0f;  // 공격 간격 하한 (s)
    float _maxAttackTime = 4.0f;  // 공격 간격 상한 (s)

    float _prepTime = 1.5f;  // Prep 지속 시간 (s)
    float _castTime = 0.8f;  // Cast 지속 시간 (s)

    float _zoneW        = 60.0f;
    float _zoneH        = 60.0f;
    float _minZoneRange = 50.0f;   // 존 배치 최소 거리 (px)
    float _maxZoneRange = 200.0f;  // 존 배치 최대 거리 (px)
    int   _zoneDamage   = 1;

    int _frameW = 128;
    int _frameH = 96;

    Animation _idleAnim = {64*6 + 96*5 + 64*4 + 96*4 + 96*3, 0, 1, 128, 96, 0.1f, true };
    Animation _moveAnim = {64*6 + 96*5 + 64*4 + 96*4 + 96*3, 1, 6, 128, 96, 0.1f, true };
    Animation _prepAnim = {64*6 + 96*5 + 64*4 + 96*4 + 96*3, 2, 3, 128, 96, 0.0f, false};
    Animation _castAnim = {64*6 + 96*5 + 64*4 + 96*4 + 96*3, 2, 3, 128, 96, 0.0f, false, true};

    ShamanAction _curAction    = ShamanAction::Prowl;
    float _castCoolTimer       = 0.0f;  // 공격 쿨타임 잔여 시간 (s)
    float _prepTimer           = 0.0f;  // Prep 잔여 시간 (s)
    float _castTimer           = 0.0f;  // Cast 잔여 시간 (s)
    std::vector<CastZone> _pendingZones;  // Prep 단계에서 확정한 마법진 목록
    float _prowlSign           = 1.0f;   // 수직 배회 방향. Prowl 진입마다 1 또는 음수 1로 랜덤 결정

    // 두 CastZone이 margin 여유를 포함해 겹치는지 확인
    bool IsOverlapping(const CastZone& a, const CastZone& b) const {
        float margin = 10.0f;
        return std::abs(a.center.x - b.center.x) < (_zoneW + margin)
            && std::abs(a.center.y - b.center.y) < (_zoneH + margin);
    }

    // 플레이어 주변에 겹치지 않는 마법진 위치를 최대 3개 탐색
    std::vector<CastZone> PickZones(const Vec2& playerPos, const World& world) const {
        std::vector<CastZone> zones;
        for (int attempt = 0; (int)zones.size() < 3 && attempt < 60; attempt++) {
            // 랜덤 각도와 거리로 플레이어 주변 후보 위치를 결정
            float angle = ((float)rand() / (float)RAND_MAX) * 2.0f * (float)M_PI;
            float dist  = _minZoneRange + ((float)rand() / (float)RAND_MAX) * (_maxZoneRange - _minZoneRange);
            Vec2  cand  = playerPos + Vec2{std::cos(angle), std::sin(angle)} * dist;
            // 존이 월드 경계 밖으로 나가지 않도록 클램프
            cand.x = std::clamp(cand.x, world.GetWall() + _zoneW * 0.5f, world.GetWidth()  - world.GetWall() - _zoneW * 0.5f);
            cand.y = std::clamp(cand.y, world.GetWall() + _zoneH * 0.5f, world.GetHeight() - world.GetWall() - _zoneH * 0.5f);
            CastZone zone{cand, _zoneW, _zoneH};
            bool overlaps = false;
            for (const auto& z : zones) {
                // 기존 존과 겹치면 이 후보를 버림
                if (IsOverlapping(zone, z)) { overlaps = true; break; }
            }
            if (!overlaps) zones.push_back(zone);
        }
        return zones;
    }

    void StartProwl() {
        _curAction  = ShamanAction::Prowl;
        _prowlSign  = (rand() % 2) ? 1.0f : -1.0f;
        speed       = 0.0f;
        _isArmored  = false;
        _pendingZones.clear();
    }

    void StartPrep(const Vec2& playerPos, const World& world) {
        _pendingZones = PickZones(playerPos, world);
        _prepTimer    = _prepTime;
        _curAction    = ShamanAction::Prep;
        speed         = 0.0f;
        _isArmored    = true;
    }

    void StartCast(std::vector<std::unique_ptr<Attack>>& attacks) {
        for (const auto& z : _pendingZones) {
            attacks.push_back(std::make_unique<HitZone>(z.center, 0.0f, z.w, z.h, _zoneDamage, _castTime, z.center, Team::Enemy));
            static_cast<HitZone*>(attacks.back().get())->SetFillColor({200, 80, 255, 180});
        }
        _castTimer = _castTime;
        _curAction = ShamanAction::Cast;
        speed      = 0.0f;
        _isArmored = true;
    }

    void UpdateProwl(float dt, const Vec2& playerPos, const World& world) {
        float dist     = DistTo(playerPos);
        Vec2  toPlayer = DirTo(playerPos);
        Vec2  perp     = {-toPlayer.y, toPlayer.x};  // 플레이어 기준 수직(공전) 방향

        Vec2 dir;
        if      (dist > _maxRange) dir = toPlayer;          // 유지거리 바깥이면 접근
        else if (dist < _minRange) dir = toPlayer * -1.0f;  // 유지거리 안쪽이면 후퇴
        // 유지거리 밴드에서 살짝 당기면서(0.4) 옆으로 공전
        else                       dir = (toPlayer * 0.4f + perp * _prowlSign).Normalized();

        UpdateFacing(toPlayer);
        moveDir = dir;
        speed   = _prowlSpeed;
        pos    += moveDir * speed * dt;

        if (_castCoolTimer <= 0.0f) StartPrep(playerPos, world);
    }

    void UpdatePrep(float dt, std::vector<std::unique_ptr<Attack>>& attacks) {
        if (_prepTimer <= 0.0f) StartCast(attacks);
    }

    void UpdateCast(float dt) {
        if (_castTimer <= 0.0f) {
            _castCoolTimer = GetRandomBetween(_minAttackTime, _maxAttackTime);
            StartProwl();
        }
    }

    void UpdateAnim(float dt) {
        Animation* next;
        if      (_isDead)                               next = &_idleAnim;
        else if (_curAction == ShamanAction::Prowl)     next = &_moveAnim;
        else if (_curAction == ShamanAction::Prep)      next = &_prepAnim;
        else if (_curAction == ShamanAction::Cast)      next = &_castAnim;
        else                                            next = &_idleAnim;
        if (next != _curAnim) {
            _curAnim = next;
            _curAnim->Reset();
        }
        _curAnim->Update(dt);
    }
};
