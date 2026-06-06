#pragma once
#include <cmath>

class Vec2 {
public:
    float x = 0.0f, y = 0.0f;

    Vec2 operator+(const Vec2& o)  const { return {x + o.x, y + o.y}; }
    Vec2 operator-(const Vec2& o)  const { return {x - o.x, y - o.y}; }
    Vec2 operator*(float s)        const { return {x * s, y * s}; }
    Vec2& operator+=(const Vec2& o) { x += o.x; y += o.y; return *this; }

    float Dot(const Vec2& o)  const { return x * o.x + y * o.y; }
    float Length()            const { return std::sqrt(x * x + y * y); }

    Vec2 Normalized() const {
        float len = Length();
        if (len == 0.0f) return {0.0f, 0.0f};  // 영벡터는 방향 없음
        return {x / len, y / len};
    }

    // 벡터 방향을 각도(deg)로 변환, x축 기준 반시계 방향 양수
    float ToDeg() const { return std::atan2(y, x) * 180.0f / (float)M_PI; }
};
