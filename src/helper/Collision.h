#pragma once
#include <cmath>
#include <algorithm>
#include "entities/Collidable.h"

// 축 정렬 바운딩 박스 충돌 판정, 회전 없는 엔티티에만 사용
inline bool CheckAABB(const Collidable& a, const Collidable& b) {
    return std::abs(a.GetPos().x - b.GetPos().x) < (a.GetHitW() + b.GetHitW()) / 2.0f
        && std::abs(a.GetPos().y - b.GetPos().y) < (a.GetHitH() + b.GetHitH()) / 2.0f;
}

// 분리 축 정리(SAT) 기반 OBB 충돌 판정, 두 박스 각각의 4개 축을 검사
inline bool CheckOBB(const Collidable& a, const Collidable& b) {
    float ra = a.GetAngle() * (float)M_PI / 180.0f;
    float rb = b.GetAngle() * (float)M_PI / 180.0f;
    Vec2  au = {  std::cos(ra), std::sin(ra) };
    Vec2  av = { -std::sin(ra), std::cos(ra) };
    Vec2  bu = {  std::cos(rb), std::sin(rb) };
    Vec2  bv = { -std::sin(rb), std::cos(rb) };
    Vec2  ac = { a.GetPos().x, a.GetPos().y - a.GetHitH() * 0.5f + a.GetHitOffsetY() };
    Vec2  bc = { b.GetPos().x, b.GetPos().y - b.GetHitH() * 0.5f + b.GetHitOffsetY() };
    float ahx = a.GetHitW() * 0.5f, ahy = a.GetHitH() * 0.5f;
    float bhx = b.GetHitW() * 0.5f, bhy = b.GetHitH() * 0.5f;
    Vec2  d   = bc - ac;

    Vec2 axes[4] = { au, av, bu, bv };
    for (const Vec2& L : axes) {
        float r0 = ahx * std::abs(au.Dot(L)) + ahy * std::abs(av.Dot(L));
        float r1 = bhx * std::abs(bu.Dot(L)) + bhy * std::abs(bv.Dot(L));
        if (std::abs(d.Dot(L)) > r0 + r1) return false;  // 분리 축이 존재하면 충돌 없음
    }
    return true;
}
