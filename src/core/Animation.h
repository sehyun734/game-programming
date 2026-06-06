#pragma once
#include <SDL.h>

class Animation {
public:
    Animation(int startY, int row, int frameLen, int frameW, int frameH, float frameTime, bool isLoop, bool isReverse = false)
        : _startY(startY), _row(row), _frameLen(frameLen), _frameW(frameW), _frameH(frameH), _frameTime(frameTime), _isLoop(isLoop), _isReverse(isReverse) {}

    void  SetFrameTime(float t) { _frameTime = t; }
    int   GetFrameLen()   const { return _frameLen; }

    void Update(float dt) {
        _elapsedTime += dt;
        if (_elapsedTime >= _frameTime) {
            _elapsedTime -= _frameTime;
            if (++_curFrame >= _frameLen) {
                if (_isLoop) _curFrame = 0;
                else         _curFrame = _frameLen - 1;
            }
        }
    }

    SDL_Rect GetSrcRect() const {
        int col = _isReverse ? (_frameLen - 1 - _curFrame) : _curFrame;
        return { col * _frameW, _startY + _row * _frameH, _frameW, _frameH };
    }

    void Reset() { 
        _elapsedTime = 0.0f;
        _curFrame = 0; 
    }

private:
    int   _startY;
    int   _row;
    int   _frameLen;
    int   _frameW;
    int   _frameH;
    float _frameTime;
    bool  _isLoop;
    bool  _isReverse;
    float _elapsedTime = 0.0f;
    int   _curFrame    = 0;
};
