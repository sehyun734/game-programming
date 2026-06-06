#pragma once
#include <SDL.h>
#include <SDL_ttf.h>
#include <string>

class FontHelper {
public:
    bool Init(SDL_Renderer* r, const char* path, int size) {
        _ren  = r;
        _font = TTF_OpenFont(path, size);
        return _font != nullptr;
    }

    ~FontHelper() {
        if (_font) TTF_CloseFont(_font);
    }

    SDL_Point Measure(const std::string& text) const {
        if (!_font) return {0, 0};
        int w = 0, h = 0;
        TTF_SizeUTF8(_font, text.c_str(), &w, &h);
        return {w, h};
    }

    void DrawCentered(const std::string& text, int cx, int cy, SDL_Color color) const {
        SDL_Point sz = Measure(text);
        Draw(text, cx - sz.x / 2, cy - sz.y / 2, color);
    }

    void Draw(const std::string& text, int x, int y, SDL_Color color) const {
        if (!_font) return;
        SDL_Surface* surf = TTF_RenderUTF8_Blended(_font, text.c_str(), color);
        if (!surf) return;
        SDL_Texture* tex = SDL_CreateTextureFromSurface(_ren, surf);
        SDL_FreeSurface(surf);
        if (!tex) return;
        int w, h;
        SDL_QueryTexture(tex, nullptr, nullptr, &w, &h);
        SDL_Rect dst = {x, y, w, h};
        SDL_RenderCopy(_ren, tex, nullptr, &dst);
        SDL_DestroyTexture(tex);
    }

private:
    SDL_Renderer* _ren  = nullptr;
    TTF_Font*     _font = nullptr;
};
