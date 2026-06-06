#pragma once
#include <SDL.h>
#include <vector>
#include <memory>
#include "entities/Collidable.h"
#include "core/Camera2D.h"

enum class Team { Player, Enemy };

class Attack : public Collidable {
public:
    bool IsDeflectable() const { return _isDeflectable; }
    bool CanDeflect()    const { return _canDeflect; }
    int  GetDamage()     const { return _damage; }
    Vec2 GetSourcePos()  const { return _sourcePos; }
    Team GetTeam()       const { return _team; }
    bool IsPlayerTeam()  const { return _team == Team::Player; }
    bool IsEnemyTeam()   const { return _team == Team::Enemy; }
    bool IsMoving()      const { return speed > 0.0f; }

    virtual ~Attack() = default;
    virtual void OnDeactivate(std::vector<std::unique_ptr<Attack>>&) {}

    virtual void Deflect(Vec2 dir, Vec2 newSourcePos) {
        if (!_isDeflectable) return;
        moveDir    = dir;
        speed     *= 1.5f;  // 반사 시 속도를 1.5배로 가속해 더 빠르게 돌려보냄
        _team      = Team::Player;
        _sourcePos = newSourcePos;
    }

    virtual void Update(float dt) {
        pos += moveDir * speed * dt;
        _renderTimer -= dt;
        if (_renderTimer <= 0.0f) _isActive = false;  // 수명 소진
    }

    virtual void Render(SDL_Renderer* ren, const Camera2D& cam) {
        RenderHitbox(ren, cam);
    }

protected:
    Team  _team          = Team::Enemy;
    bool  _isDeflectable = false;  // 플레이어에게 반사될 수 있음
    bool  _canDeflect    = false;  // 적 투사체를 반사할 수 있음
    int   _damage        = 0;
    Vec2  _sourcePos;              // 공격자 중심 위치, 넉백 방향 계산에 사용
    float _renderTimer   = 0.0f;   // 남은 활성 시간 (s)
};
