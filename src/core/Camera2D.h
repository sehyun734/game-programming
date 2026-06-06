#pragma once
#include <SDL.h>

class Camera2D {
public:
    Camera2D(int sw, int sh) : _screenW(sw), _screenH(sh) {}

    float GetX()       const { return _x; }
    float GetY()       const { return _y; }
    int   GetScreenW() const { return _screenW; }
    int   GetScreenH() const { return _screenH; }

    // 카메라를 즉시 대상 위치 중앙으로 이동, 게임 시작 시 초기 배치에 사용
    void FollowImmediate(float targetX, float targetY) {
        _x = targetX - _screenW * 0.5f;
        _y = targetY - _screenH * 0.5f;
    }

    // 매 프레임 smoothing 강도로 대상 위치를 향해 부드럽게 추적
    void FollowSmooth(float targetX, float targetY, float smoothing, float dt) {
        float desiredX = targetX - _screenW * 0.5f;
        float desiredY = targetY - _screenH * 0.5f;
        _x += (desiredX - _x) * smoothing * dt;
        _y += (desiredY - _y) * smoothing * dt;
    }

    // 카메라가 맵 밖으로 벗어나지 않도록 좌표를 클램프
    void ClampToBounds(float mapWidth, float mapHeight) {
        if (_x < 0.0f)                  _x = 0.0f;
        if (_y < 0.0f)                  _y = 0.0f;
        if (_x > mapWidth  - _screenW)  _x = mapWidth  - _screenW;
        if (_y > mapHeight - _screenH)  _y = mapHeight - _screenH;
    }

    SDL_Rect WorldToScreen(float wx, float wy, float w, float h) const {
        return { (int)(wx - _x), (int)(wy - _y), (int)w, (int)h };
    }

    bool IsOnScreen(float wx, float wy, float w, float h) const {
        float sx = wx - _x;
        float sy = wy - _y;
        return sx + w > 0 && sx < _screenW && sy + h > 0 && sy < _screenH;
    }

private:
    float _x = 0.0f, _y = 0.0f;
    int   _screenW = 0, _screenH = 0;
};
