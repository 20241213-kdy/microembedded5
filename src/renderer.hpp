#pragma once
#include <SDL.h>

#include "tetris.hpp"

class Renderer {
public:
    static constexpr int WIN_W = 480;
    static constexpr int WIN_H = 640;

    ~Renderer();
    bool init(bool fullscreen);
    void draw(const Game& game);

private:
    void fillRect(int x, int y, int w, int h, SDL_Color c);
    void drawCell(int px, int py, int size, int type, uint8_t alpha = 255);
    void drawPiece(const Piece& p, int ox, int oy, int size, uint8_t alpha = 255);
    void drawText(int x, int y, const char* s, int scale, SDL_Color c);
    void drawNumber(int x, int y, int v, int scale, SDL_Color c);
    int textWidth(const char* s, int scale) const;

    SDL_Window* window_ = nullptr;
    SDL_Renderer* ren_ = nullptr;
};
