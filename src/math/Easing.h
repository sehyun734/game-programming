#pragma once
#include <cmath>
#include <algorithm>

// dist: 총 이동 거리(px), time: 총 지속 시간(s), timer: 남은 시간(s)
// 시작 때 빠르고 끝에서 느려지는 감속 곡선의 순간 속도를 반환
inline float EaseOut(float dist, float time, float timer) {
    float x = std::clamp(1.0f - timer / time, 0.0f, 1.0f);
    return (1.5f * dist / time) * (1.0f - x * x);
}

// 시작과 끝이 느리고 중간이 빠른 EaseOut-EaseIn 결합 곡선의 순간 속도를 반환
inline float EaseOutIn(float dist, float time, float timer) {
    float x = std::clamp(1.0f - timer / time, 0.0f, 1.0f);
    return (2.0f * dist / time) * (1.0f + std::cos((float)M_PI * x)) * 0.5f;
}
