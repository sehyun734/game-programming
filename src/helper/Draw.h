#pragma once
#include <SDL.h>
#include <cmath>
#include "math/Vec2.h"
#include "core/Camera2D.h"

// OBB 와이어프레임(윤곽선)을 렌더링
inline void DrawOBB(SDL_Renderer* ren, const Camera2D& cam,
                    Vec2 center, float angle, float halfW, float halfH, SDL_Color color) {
    float rad = angle * (float)M_PI / 180.0f;
    Vec2  u   = {  std::cos(rad), std::sin(rad) };
    Vec2  v   = { -std::sin(rad), std::cos(rad) };

    Vec2 corner[4] = {
        center + u * (-halfW) + v * (-halfH),
        center + u * ( halfW) + v * (-halfH),
        center + u * ( halfW) + v * ( halfH),
        center + u * (-halfW) + v * ( halfH),
    };
    SDL_Point pts[5];
    for (int i = 0; i < 4; i++)
        pts[i] = { (int)(corner[i].x - cam.GetX()), (int)(corner[i].y - cam.GetY()) };
    pts[4] = pts[0];  // 마지막 점을 첫 점으로 연결해 폐곡선

    if (color.a < 255) SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(ren, color.r, color.g, color.b, color.a);
    SDL_RenderDrawLines(ren, pts, 5);
    if (color.a < 255) SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
}

// OBB를 삼각형 두 개로 채워서 렌더링
inline void FillOBB(SDL_Renderer* ren, const Camera2D& cam,
                    Vec2 center, float angle, float halfW, float halfH, SDL_Color color) {
    float rad = angle * (float)M_PI / 180.0f;
    Vec2  u   = {  std::cos(rad), std::sin(rad) };
    Vec2  v   = { -std::sin(rad), std::cos(rad) };

    Vec2 corner[4] = {
        center + u * (-halfW) + v * (-halfH),
        center + u * ( halfW) + v * (-halfH),
        center + u * ( halfW) + v * ( halfH),
        center + u * (-halfW) + v * ( halfH),
    };
    SDL_Vertex pts[4];
    for (int i = 0; i < 4; i++) {
        pts[i].position  = { corner[i].x - cam.GetX(), corner[i].y - cam.GetY() };
        pts[i].color     = color;
        pts[i].tex_coord = { 0.0f, 0.0f };
    }
    int indices[] = { 0, 1, 2, 0, 2, 3 };
    SDL_RenderGeometry(ren, nullptr, pts, 4, indices, 6);
}
