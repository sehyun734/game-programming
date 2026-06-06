#pragma once
#include <SDL.h>
#include <algorithm>
#include <vector>
#include <memory>
#include <cmath>
#include "entities/Actor.h"
#include "entities/attacks/HitZone.h"
#include "entities/attacks/Projectile.h"
#include "entities/attacks/Missile.h"
#include "core/Input.h"
#include "core/Camera2D.h"
#include "helper/Collision.h"
#include "core/Animation.h"
#include "math/Vec2.h"
#include "math/Easing.h"

enum class PlayerAction { Idle, Move, Dash, Melee, Ranged };

class Player : public Actor {
public:
    Player(float x, float y) {
        pos        = {x, y};
        hitW       = 15.0f;
        hitH       = 32.0f;
        hitOffsetY = -14.0f;
        _maxHp     = 5;
        _hp        = _maxHp;
        _ammo      = _maxAmmo;
        _curAnim   = &_idleAnim;

        _hitKnockbackDist     = 50.0f;
        _hitKnockbackMaxSpeed = 200.0f;

        // 대시+후딜 총 시간을 프레임 수로 나눠 프레임 당 재생 시간 설정
        _dashAnim.SetFrameTime((_dashTime + _dashRecoveryTime) / _dashAnim.GetFrameLen());
    }

    // 대시 양 끝 구간을 제외한 중간 구간에서만 무적 판정
    bool IsPhasing()    const { return _dashTimer > _dashEdgeTime && _dashTimer < _dashTime - _dashEdgeTime; }
    bool IsInvincible() const { return _invincibleTimer > 0.0f; }
    Vec2 GetCenter()    const { return Center(); }

    void TakeHit(Vec2 dir, int dmg) override {
        if (IsInvincible() || _isDead) return;
        Actor::TakeHit(dir, dmg);
        if (_isDead) {
            _curAction = PlayerAction::Idle;
            return;
        }
        // 피격 시 대시를 중단하고 피격 경직 후 무적 시간을 부여
        _dashTimer       = 0.0f;
        _invincibleTimer = _hitStunTime + _invincibleTime;
    }

    void AddAmmo() {
        if (_ammo < _maxAmmo) {
            _ammo++;
            _isAmmoBarEmpty = false;
            _ammoBarTimer   = _ammoBarShowTime;
        }
    }

    void DeflectAttack(Attack& atk, const Input& inp, const Camera2D& cam) {
        Vec2 mouseWorld = {inp.GetMouseScreen().x + cam.GetX(), inp.GetMouseScreen().y + cam.GetY()};
        Vec2 deflectDir = (mouseWorld - pos).Normalized();
        if (deflectDir.Length() <= 0.001f) return;
        atk.Deflect(deflectDir, pos);
    }

    void Update(const Input& inp, const Camera2D& cam, float dt, std::vector<std::unique_ptr<Attack>>& attacks) {
        // 사망 또는 피격 경직 중에는 행동 로직을 건너뜀
        if (_isDead || IsHit()) {
            UpdateHitState(dt);
            UpdateAnim(dt);
            return;
        }

        // 콤보 유지 시간이 지나면 콤보 초기화
        if (_comboTimer <= 0.0f) _comboCount = 0;

        if      (!IsBusy() && inp.IsPressed(SDL_SCANCODE_SPACE))                     StartDash(inp, cam);
        else if (!IsBusy() && _comboCount < _comboMaxCount && inp.IsMousePressed(0)) StartMelee(attacks, inp, cam);
        else if (!IsBusy() && inp.IsMousePressed(1))                                 StartRanged(attacks, inp, cam);

        if      (_curAction == PlayerAction::Dash)   UpdateDash(dt);
        else if (_curAction == PlayerAction::Melee)  UpdateMelee();
        else if (_curAction == PlayerAction::Ranged) UpdateRanged();
        else                                         UpdateMoveAndIdle(inp, dt);

        if (_busyTimer       > 0.0f) _busyTimer       -= dt;
        if (_dashTimer       > 0.0f) _dashTimer       -= dt;
        if (_comboTimer      > 0.0f) _comboTimer      -= dt;
        if (_ammoBarTimer    > 0.0f) _ammoBarTimer    -= dt;
        if (_invincibleTimer > 0.0f) _invincibleTimer -= dt;

        UpdateHitState(dt);
        UpdateAnim(dt);
    }

    void Render(SDL_Renderer* ren, const Camera2D& cam) {
        // 무적 시간 동안 홀수 프레임에만 렌더링해 깜빡이는 효과를 구현
        if (IsInvincible() && !IsHit() && (int)(_invincibleTimer * 10.0f) % 2 == 0) return;

        SDL_Rect dst = cam.WorldToScreen(pos.x - _frameW * 0.5f, pos.y - _frameH, (float)_frameW, (float)_frameH);
        SDL_RendererFlip flip = (_curFacing == Facing::Left) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
        RenderSprite(ren, &dst, flip);

        if (_isDead) return;

        if (!IsPhasing()) RenderHitbox(ren, cam);
        RenderHPBar(ren, cam);
        if (_ammoBarTimer > 0.0f) RenderAmmoBar(ren, cam);
    }

private:
    float _maxSpeed  = 280.0f;   // 최대 이동 속도 (px/s)
    float _moveAccel = 1000.0f;  // 이동 가속도 (px/s²)
    float _moveDecel = 800.0f;   // 감속도 (px/s²)

    float _dashDist         = 180.0f;   // 대시 거리 (px)
    float _dashMaxSpeed     = 1000.0f;  // 대시 피크 속도 (px/s)
    float _dashEdgeTime     = 0.01f;    // 대시 양 끝 피격 가능 구간 (s)
    float _dashRecoveryTime = 0.05f;    // 대시 후 행동 불능 시간 (s)

    float _meleeW            = 90.0f;   // 근접 히트박스 가로 (px)
    float _meleeH            = 80.0f;   // 근접 히트박스 세로 (px)
    float _meleeDist         = 50.0f;   // 중심에서 히트박스까지 거리 (px)
    float _meleeTime         = 0.16f;   // 근접 공격 지속 시간 (s)
    float _comboWindowTime   = 0.4f;    // 콤보 유지 가능 시간 (s)
    float _comboRecoveryTime = 0.6f;    // 3타 이후 쿨다운 시간 (s)
    int   _meleeDamage       = 1;
    int   _comboMaxCount     = 3;       // 최대 콤보 타수

    int   _maxAmmo         = 4;
    float _rangedTime      = 0.15f;   // 원거리 공격 지속 시간 (s)
    int   _rangedDamage    = 1;
    float _projSpeed       = 700.0f;  // 투사체 속도 (px/s)
    float _projLifeTime    = 10.0f;   // 투사체 수명 (s)
    float _ammoBarShowTime = 1.75f;   // 탄약 바 표시 지속 시간 (s)
    float _ammoBarFadeTime = 0.25f;   // 탄약 바 페이드 아웃 시간 (s)

    float _invincibleTime = 2.0f;  // 피격 후 무적 지속 시간 (s)

    int   _frameW = 128;
    int   _frameH = 64;
    Animation _idleAnim   = {0, 0, 1, 128, 64, 0.09f, true};
    Animation _moveAnim   = {0, 1, 6, 128, 64, 0.09f, true};
    Animation _melee1Anim = {0, 2, 6, 128, 64, 0.09f, false};
    Animation _melee2Anim = {0, 3, 6, 128, 64, 0.09f, false};
    Animation _dashAnim   = {0, 4, 6, 128, 64, 0.0f,  false};
    Animation _rangedAnim = {0, 5, 3, 128, 64, 0.09f, false};

    PlayerAction _curAction = PlayerAction::Idle;
    float  _dashTime        = 1.5f * _dashDist / _dashMaxSpeed;  // 대시 총 지속 시간 (s)
    float  _dashTimer       = 0.0f;   // 대시 잔여 시간 (s)
    Vec2   _dashDir;                  // 대시 방향 단위벡터
    float  _comboTimer      = 0.0f;   // 콤보 유지 잔여 시간 (s)
    int    _comboCount      = 0;      // 현재 콤보 타수
    int    _ammo            = 4;      // 현재 탄약 수
    bool   _isAmmoBarEmpty  = false;  // 탄약 소진 시 탄약 바 빨간색 표시 여부
    float  _ammoBarTimer    = 0.0f;   // 탄약 바 표시 잔여 시간 (s)
    float  _invincibleTimer = 0.0f;   // 무적 잔여 시간 (s)

    bool IsMoving(const Input& inp) const { return ReadDir(inp).Length() > 0.0f; }

    Vec2 ReadDir(const Input& inp) const {
        Vec2 dir;
        if (inp.IsHeld(SDL_SCANCODE_A)) dir.x -= 1.0f;
        if (inp.IsHeld(SDL_SCANCODE_D)) dir.x += 1.0f;
        if (inp.IsHeld(SDL_SCANCODE_W)) dir.y -= 1.0f;
        if (inp.IsHeld(SDL_SCANCODE_S)) dir.y += 1.0f;
        return dir.Normalized();
    }

    // 마우스 방향을 가장 가까운 45도 단위로 스냅해 8방향 공격 방향을 결정
    float SnapAngle(const Vec2& dir) const {
        float deg = dir.ToDeg();
        return std::round(deg / 45.0f) * 45.0f;
    }

    // 각도(deg)를 단위 방향벡터로 변환
    Vec2 GetDir(float deg) const {
        float rad = deg * (float)M_PI / 180.0f;
        return { std::cos(rad), std::sin(rad) };
    }

    void StartDash(const Input& inp, const Camera2D& cam) {
        Vec2 mouseWorld = {inp.GetMouseScreen().x + cam.GetX(), inp.GetMouseScreen().y + cam.GetY()};
        Vec2 dir        = (mouseWorld - pos).Normalized();
        if (dir.Length() == 0.0f) return;
        _dashDir    = dir;
        _dashTimer  = _dashTime;
        _busyTimer  = _dashTime + _dashRecoveryTime;
        _comboCount = 0;
        _comboTimer = 0.0f;
        speed       = 0.0f;
        _curAction  = PlayerAction::Dash;
        UpdateFacing(dir);
    }

    void StartMelee(std::vector<std::unique_ptr<Attack>>& attacks, const Input& inp, const Camera2D& cam) {
        Vec2 mouseWorld = {inp.GetMouseScreen().x + cam.GetX(), inp.GetMouseScreen().y + cam.GetY()};
        Vec2 center     = {pos.x, pos.y - hitH * 0.5f + hitOffsetY};
        Vec2 dir        = (mouseWorld - center).Normalized();
        if (dir.Length() == 0.0f) return;

        float snapAngle = SnapAngle(dir);
        Vec2  snapDir   = GetDir(snapAngle);
        Vec2  boxCenter = center + snapDir * _meleeDist;
        attacks.push_back(std::make_unique<HitZone>(boxCenter, snapAngle, _meleeW, _meleeH, _meleeDamage, _meleeTime, center, Team::Player, true));

        // 마지막 콤보타까지는 콤보 유지 시간, 이후에는 쿨다운 시간을 적용
        _comboTimer = (_comboCount++ < _comboMaxCount) ? _comboWindowTime : _comboRecoveryTime;
        _busyTimer  = _meleeTime;
        speed       = speed * 0.5f;  // 공격 시 이동 속도를 절반으로 감속
        _curAction  = PlayerAction::Melee;
        UpdateFacing(snapDir);
    }

    void StartRanged(std::vector<std::unique_ptr<Attack>>& attacks, const Input& inp, const Camera2D& cam) {
        _ammoBarTimer   = _ammoBarShowTime;
        _isAmmoBarEmpty = (_ammo == 0);
        if (_ammo == 0) return;

        Vec2 mouseWorld = {inp.GetMouseScreen().x + cam.GetX(), inp.GetMouseScreen().y + cam.GetY()};
        Vec2 center     = {pos.x, pos.y - hitH * 0.5f + hitOffsetY};
        Vec2 dir        = (mouseWorld - center).Normalized();
        if (dir.Length() == 0.0f) return;

        attacks.push_back(std::make_unique<Projectile>(center, dir, _projSpeed, _rangedDamage, _projLifeTime));
        _ammo--;
        _busyTimer = _rangedTime;
        speed      = 0.0f;
        _curAction = PlayerAction::Ranged;
        UpdateFacing(dir);
    }

    void UpdateMoveAndIdle(const Input& inp, float dt) {
        if (IsMoving(inp)) {
            moveDir    = ReadDir(inp);
            speed      = std::min(speed + _moveAccel * dt, _maxSpeed);
            _curAction = PlayerAction::Move;
            UpdateFacing(moveDir);
        } else {
            speed      = std::max(speed - _moveDecel * dt, 0.0f);
            _curAction = PlayerAction::Idle;
        }
        pos += moveDir * speed * dt;
    }

    void UpdateDash(float dt) {
        if (!IsBusy()) {
            _curAction = PlayerAction::Idle;
            return;
        }
        if (_dashTimer > 0.0f) {
            pos += _dashDir * EaseOut(_dashDist, _dashTime, _dashTimer) * dt;
        }
    }

    void UpdateMelee() {
        // busyTimer와 comboTimer가 모두 끝났을 때 Idle로 복귀
        if (!IsBusy() && _comboTimer <= 0.0f) _curAction = PlayerAction::Idle;
    }

    void UpdateRanged() {
        if (!IsBusy()) _curAction = PlayerAction::Idle;
    }

    void UpdateAnim(float dt) {
        Animation* next;
        if      (_isDead)                              next = &_idleAnim;
        else if (_curAction == PlayerAction::Dash)     next = &_dashAnim;
        else if (_curAction == PlayerAction::Move)     next = &_moveAnim;
        // 콤보 타수 홀짝에 따라 근접 공격 애니메이션을 교대로 재생
        else if (_curAction == PlayerAction::Melee)    next = (_comboCount % 2 == 0) ? &_melee2Anim : &_melee1Anim;
        else if (_curAction == PlayerAction::Ranged)   next = &_rangedAnim;
        else                                           next = &_idleAnim;
        if (next != _curAnim) {
            _curAnim = next;
            _curAnim->Reset();
        }
        _curAnim->Update(dt);
    }

    void RenderAmmoBar(SDL_Renderer* ren, const Camera2D& cam) const {
        // 페이드 구간에서는 alpha를 남은 시간 비율에 따라 감소
        Uint8  alpha  = (_ammoBarTimer < _ammoBarFadeTime) ? (Uint8)(255.0f * _ammoBarTimer / _ammoBarFadeTime) : 255;
        float  cellW  = 5.0f, cellH = 5.0f, gap = 1.0f;
        float  totalH = _maxAmmo * cellH + (_maxAmmo - 1) * gap;
        float  left   = pos.x - hitW * 0.5f - cellW - 2.0f;
        float  top0   = (pos.y - hitH * 0.5f + hitOffsetY) - totalH * 0.5f;
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        for (int i = 0; i < _maxAmmo; i++) {
            SDL_Rect cell = cam.WorldToScreen(left, top0 + (_maxAmmo - 1 - i) * (cellH + gap), cellW, cellH);
            // 탄약 소진 상태면 빨간색, 남은 탄약은 노란색, 빈 슬롯은 회색
            if      (_isAmmoBarEmpty) SDL_SetRenderDrawColor(ren, 220, 40,  40,  alpha);
            else if (i < _ammo)       SDL_SetRenderDrawColor(ren, 255, 210, 0,   alpha);
            else                      SDL_SetRenderDrawColor(ren, 40,  40,  40,  alpha);
            SDL_RenderFillRect(ren, &cell);
        }
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
    }
};
