#pragma once
#include <SDL.h>
#include <cmath>
#include <algorithm>
#include "entities/Collidable.h"
#include "core/Camera2D.h"
#include "core/Animation.h"
#include "math/Easing.h"

enum class Facing { Left, Right };

class Actor : public Collidable {
public:
    void SetTexture(SDL_Texture* t) { _tex = t; }
    void TakeHeal(int amount)       { _hp = std::min(_hp + amount, _maxHp); }
    bool IsDead() const             { return _isDead; }

    virtual void TakeHit(Vec2 dir, int dmg) {
        if (_isDead) return;
        _hp -= dmg;
        if (_hp <= 0) {
            TakeDeath(dir);
            return;
        }
        if (!_isArmored) {
            _knockbackDist    = _hitKnockbackDist;
            _knockbackDir     = dir;
            // 넉백 시간은 최대 속도에 도달해 dist를 주행하는 데 필요한 시간의 1.5배
            _knockbackTime    = 1.5f * _hitKnockbackDist / _hitKnockbackMaxSpeed;
            _knockbackTimer   = _knockbackTime;
            _hitTimer         = _hitStunTime;
            _damageFlashTimer = _hitStunTime;
        } else {
            // 경직 면역인 경우 피격 플래시만 표시
            _damageFlashTimer = 0.15f;
        }
    }

protected:
    int   _maxHp                  = 1;
    float _hpW                    = 5.0f;    // HP 바 셀 가로 (px)
    float _hpH                    = 5.0f;    // HP 바 셀 세로 (px)
    float _hpGap                  = 1.0f;    // HP 바 셀 간격 (px)
    float _hpBarOffsetY           = 2.0f;    // HP 바의 pos 기준 y 오프셋 (px)
    float _hitKnockbackDist       = 10.0f;   // 피격 넉백 거리 (px)
    float _hitKnockbackMaxSpeed   = 100.0f;  // 피격 넉백 피크 속도 (px/s)
    float _deathKnockbackDist     = 75.0f;   // 사망 넉백 거리 (px)
    float _deathKnockbackMaxSpeed = 300.0f;  // 사망 넉백 피크 속도 (px/s)
    float _hitStunTime            = 0.5f;    // 피격 경직 지속 시간 (s)
    float _deathRenderTime        = 2.0f;    // 사망 후 시체 유지 시간 (s)

    int   _hp               = 1;
    bool  _isDead           = false;
    bool  _isArmored        = false;         // 경직 면역 여부
    float _busyTimer        = 0.0f;          // 행동 불능 잔여 시간 (s)
    float _hitTimer         = 0.0f;          // 피격 경직 잔여 시간 (s)
    float _damageFlashTimer = 0.0f;          // 피격 붉은 플래시 잔여 시간 (s)
    float _deathAngle       = 0.0f;          // 사망 시 스프라이트 회전각 (deg)
    float _deathRenderTimer = 0.0f;          // 시체 유지 잔여 시간 (s)
    Vec2  _knockbackDir;                     // 넉백 방향 단위벡터
    float _knockbackDist    = 0.0f;          // 이번 넉백 총 거리 (px)
    float _knockbackTimer   = 0.0f;          // 넉백 잔여 시간 (s)
    float _knockbackTime    = 0.0f;          // 넉백 총 지속 시간 (s)
    Facing     _curFacing   = Facing::Right; // 현재 스프라이트 좌우 방향
    Animation* _curAnim     = nullptr;       // 현재 재생 중인 애니메이션

    bool IsBusy()  const { return _busyTimer > 0.0f; }
    bool IsHit()   const { return _hitTimer > 0.0f; }
    Vec2 Center()  const { return {pos.x, pos.y - hitH * 0.5f + hitOffsetY}; }

    void TakeDeath(Vec2 dir) {
        _isDead           = true;
        _hp               = 0;
        _deathRenderTimer = _deathRenderTime;
        _knockbackDist    = _deathKnockbackDist;
        _knockbackDir     = dir;
        _knockbackTime    = 1.5f * _deathKnockbackDist / _deathKnockbackMaxSpeed;
        _knockbackTimer   = _knockbackTime;
        // 넉백 방향에 따라 시체가 오른쪽 또는 왼쪽으로 눕도록 회전각 설정
        _deathAngle       = (dir.x >= 0.0f) ? 90.0f : -90.0f;
    }

    void UpdateHitState(float dt) {
        // 사망 후 시체 유지 시간이 지나면 비활성화
        if (_isDead && _deathRenderTimer > 0.0f) {
            _deathRenderTimer -= dt;
            if (_deathRenderTimer <= 0.0f) _isActive = false;
        }
        if (_hitTimer         > 0.0f) _hitTimer         -= dt;
        if (_damageFlashTimer > 0.0f) _damageFlashTimer -= dt;
        if (_knockbackTimer   > 0.0f) {
            pos += _knockbackDir * EaseOut(_knockbackDist, _knockbackTime, _knockbackTimer) * dt;
            _knockbackTimer -= dt;
        }
    }

    void UpdateFacing(const Vec2& dir) {
        if      (dir.x < 0.0f) _curFacing = Facing::Left;
        else if (dir.x > 0.0f) _curFacing = Facing::Right;
    }

    void RenderSprite(SDL_Renderer* ren, const SDL_Rect* dst, SDL_RendererFlip flip) const {
        SDL_Rect src   = _curAnim->GetSrcRect();
        double   angle = _isDead ? (double)_deathAngle : 0.0;
        // 사망 시 회색, 피격 순간 붉은색으로 텍스처 컬러 변조
        if (_isDead)                        SDL_SetTextureColorMod(_tex, 100, 100, 100);
        else if (_damageFlashTimer > 0.0f)  SDL_SetTextureColorMod(_tex, 255, 80, 80);
        SDL_RenderCopyEx(ren, _tex, &src, dst, angle, nullptr, flip);
        SDL_SetTextureColorMod(_tex, 255, 255, 255);
    }

    void RenderHPBar(SDL_Renderer* ren, const Camera2D& cam) const {
        int   filled = std::clamp(_hp, 0, _maxHp);
        float totalW = _maxHp * _hpW + (_maxHp - 1) * _hpGap;
        float left   = pos.x - totalW * 0.5f;
        float top    = pos.y + _hpBarOffsetY;
        for (int i = 0; i < _maxHp; i++) {
            SDL_Rect cell = cam.WorldToScreen(left + i * (_hpW + _hpGap), top, _hpW, _hpH);
            if (i < filled) SDL_SetRenderDrawColor(ren, 0, 200, 0, 255);
            else            SDL_SetRenderDrawColor(ren, 40, 40, 40, 255);
            SDL_RenderFillRect(ren, &cell);
        }
    }

private:
    SDL_Texture* _tex = nullptr;
};
