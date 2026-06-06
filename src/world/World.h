#pragma once
#include <SDL.h>
#include <algorithm>
#include "core/Camera2D.h"
#include "math/Vec2.h"
#include "entities/Collidable.h"

class World {
public:
    float GetWidth()  const { return _width; }
    float GetHeight() const { return _height; }
    float GetTile()   const { return _tile; }
    float GetWall()   const { return _wall; }

    Vec2 GetCenter() const { return { _width * 0.5f, _height * 0.5f }; }

    // 엔티티 히트박스가 벽 안으로 들어가지 않도록 위치를 클램프
    void Clamp(Collidable& c) const {
        float halfW = c.GetHitW() * 0.5f;
        Vec2  p     = c.GetPos();
        p.x = std::clamp(p.x, _wall + halfW,        _width  - _wall - halfW);
        p.y = std::clamp(p.y, _wall + c.GetHitH(),  _height - _wall);
        c.SetPos(p);
    }

    bool IsInBounds(const Vec2& p) const {
        return p.x > _wall && p.x < _width  - _wall
            && p.y > _wall && p.y < _height - _wall;
    }

    // origin에서 dir(단위벡터) 방향으로 가장 가까운 벽까지의 거리 (px)
    float CastRay(const Vec2& origin, const Vec2& dir) const {
        float t = 1e9f;
        // 각 축 방향으로 벽 면까지 진행 시간을 계산해 최솟값을 반환
        if (dir.x > 0.0f) t = std::min(t, (_width  - _wall - origin.x) / dir.x);
        if (dir.x < 0.0f) t = std::min(t, (_wall   - origin.x)         / dir.x);
        if (dir.y > 0.0f) t = std::min(t, (_height - _wall - origin.y) / dir.y);
        if (dir.y < 0.0f) t = std::min(t, (_wall   - origin.y)         / dir.y);
        return std::max(0.0f, t);
    }

    void Render(SDL_Renderer* ren, const Camera2D& cam) const {
        RenderGrid(ren, cam);
        RenderWalls(ren, cam);
    }

private:
    float _width  = 1600.0f;
    float _height = 1200.0f;
    float _tile   = 64.0f;
    float _wall   = 32.0f;   // 벽 두께 (px)

    void RenderGrid(SDL_Renderer* ren, const Camera2D& cam) const {
        SDL_SetRenderDrawColor(ren, 40, 40, 52, 255);
        for (float x = 0.0f; x <= _width; x += _tile) {
            SDL_Rect a = cam.WorldToScreen(x, 0.0f,    0, 0);
            SDL_Rect b = cam.WorldToScreen(x, _height, 0, 0);
            SDL_RenderDrawLine(ren, a.x, a.y, b.x, b.y);
        }
        for (float y = 0.0f; y <= _height; y += _tile) {
            SDL_Rect a = cam.WorldToScreen(0.0f,   y, 0, 0);
            SDL_Rect b = cam.WorldToScreen(_width, y, 0, 0);
            SDL_RenderDrawLine(ren, a.x, a.y, b.x, b.y);
        }
    }

    void RenderWalls(SDL_Renderer* ren, const Camera2D& cam) const {
        SDL_SetRenderDrawColor(ren, 70, 70, 90, 255);
        SDL_Rect top    = cam.WorldToScreen(0.0f,           0.0f,            _width, _wall);
        SDL_Rect bottom = cam.WorldToScreen(0.0f,           _height - _wall, _width, _wall);
        SDL_Rect left   = cam.WorldToScreen(0.0f,           0.0f,            _wall,  _height);
        SDL_Rect right  = cam.WorldToScreen(_width - _wall, 0.0f,            _wall,  _height);
        SDL_RenderFillRect(ren, &top);
        SDL_RenderFillRect(ren, &bottom);
        SDL_RenderFillRect(ren, &left);
        SDL_RenderFillRect(ren, &right);
    }
};
