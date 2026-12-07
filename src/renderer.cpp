#include "renderer.hpp"

#include <cstdio>
#include <cstring>

namespace {

constexpr int CELL = 30;
constexpr int BOARD_X = 20;
constexpr int BOARD_Y = 20;
constexpr int PANEL_X = 345;

const SDL_Color PIECE_COLORS[7] = {
    {0, 220, 230, 255},   // I
    {240, 220, 0, 255},   // O
    {170, 0, 220, 255},   // T
    {0, 220, 0, 255},     // S
    {230, 0, 0, 255},     // Z
    {0, 80, 230, 255},    // J
    {240, 150, 0, 255},   // L
};
const SDL_Color WHITE{235, 235, 240, 255};
const SDL_Color GRAY{140, 140, 155, 255};
const SDL_Color YELLOW{255, 210, 60, 255};

// 5x7 비트맵 폰트 (필요한 글자만). SDL_ttf 없이 텍스트를 그리기 위함
const char* glyph(char ch) {
    switch (ch) {
        case '0': return "01110" "10001" "10011" "10101" "11001" "10001" "01110";
        case '1': return "00100" "01100" "00100" "00100" "00100" "00100" "01110";
        case '2': return "01110" "10001" "00001" "00010" "00100" "01000" "11111";
        case '3': return "11110" "00001" "00001" "01110" "00001" "00001" "11110";
        case '4': return "00010" "00110" "01010" "10010" "11111" "00010" "00010";
        case '5': return "11111" "10000" "11110" "00001" "00001" "10001" "01110";
        case '6': return "00110" "01000" "10000" "11110" "10001" "10001" "01110";
        case '7': return "11111" "00001" "00010" "00100" "01000" "01000" "01000";
        case '8': return "01110" "10001" "10001" "01110" "10001" "10001" "01110";
        case '9': return "01110" "10001" "10001" "01111" "00001" "00010" "01100";
        case 'A': return "01110" "10001" "10001" "11111" "10001" "10001" "10001";
        case 'C': return "01110" "10001" "10000" "10000" "10000" "10001" "01110";
        case 'D': return "11110" "10001" "10001" "10001" "10001" "10001" "11110";
        case 'E': return "11111" "10000" "10000" "11110" "10000" "10000" "11111";
        case 'G': return "01110" "10001" "10000" "10111" "10001" "10001" "01111";
        case 'H': return "10001" "10001" "10001" "11111" "10001" "10001" "10001";
        case 'I': return "01110" "00100" "00100" "00100" "00100" "00100" "01110";
        case 'L': return "10000" "10000" "10000" "10000" "10000" "10000" "11111";
        case 'M': return "10001" "11011" "10101" "10101" "10001" "10001" "10001";
        case 'N': return "10001" "11001" "10101" "10011" "10001" "10001" "10001";
        case 'O': return "01110" "10001" "10001" "10001" "10001" "10001" "01110";
        case 'P': return "11110" "10001" "10001" "11110" "10000" "10000" "10000";
        case 'R': return "11110" "10001" "10001" "11110" "10100" "10010" "10001";
        case 'S': return "01111" "10000" "10000" "01110" "00001" "00001" "11110";
        case 'T': return "11111" "00100" "00100" "00100" "00100" "00100" "00100";
        case 'U': return "10001" "10001" "10001" "10001" "10001" "10001" "01110";
        case 'V': return "10001" "10001" "10001" "10001" "10001" "01010" "00100";
        case 'X': return "10001" "10001" "01010" "00100" "01010" "10001" "10001";
        default: return nullptr;  // 공백 등
    }
}

}  // namespace

Renderer::~Renderer() {
    if (ren_) SDL_DestroyRenderer(ren_);
    if (window_) SDL_DestroyWindow(window_);
}

bool Renderer::init(bool fullscreen) {
    Uint32 flags = SDL_WINDOW_SHOWN;
    if (fullscreen) flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
    window_ = SDL_CreateWindow("Tetris Box", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                               WIN_W, WIN_H, flags);
    if (!window_) {
        std::fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError());
        return false;
    }
    ren_ = SDL_CreateRenderer(window_, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ren_) ren_ = SDL_CreateRenderer(window_, -1, SDL_RENDERER_SOFTWARE);
    if (!ren_) {
        std::fprintf(stderr, "SDL_CreateRenderer: %s\n", SDL_GetError());
        return false;
    }
    SDL_RenderSetLogicalSize(ren_, WIN_W, WIN_H);  // 화면 크기와 무관하게 비율 유지
    SDL_SetRenderDrawBlendMode(ren_, SDL_BLENDMODE_BLEND);
    if (fullscreen) SDL_ShowCursor(SDL_DISABLE);
    return true;
}

void Renderer::fillRect(int x, int y, int w, int h, SDL_Color c) {
    SDL_SetRenderDrawColor(ren_, c.r, c.g, c.b, c.a);
    SDL_Rect r{x, y, w, h};
    SDL_RenderFillRect(ren_, &r);
}

void Renderer::drawCell(int px, int py, int size, int type, uint8_t alpha) {
    SDL_Color c = PIECE_COLORS[type];
    c.a = alpha;
    fillRect(px, py, size, size, c);
    fillRect(px, py, size, 2, {255, 255, 255, static_cast<Uint8>(alpha / 3)});          // 윗면 하이라이트
    fillRect(px, py + size - 2, size, 2, {0, 0, 0, static_cast<Uint8>(alpha / 3)});     // 아랫면 그림자
}

void Renderer::drawPiece(const Piece& p, int ox, int oy, int size, uint8_t alpha) {
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 4; ++c)
            if (p.m[r][c]) drawCell(ox + c * size, oy + r * size, size, p.type, alpha);
}

int Renderer::textWidth(const char* s, int scale) const {
    int n = static_cast<int>(std::strlen(s));
    return n > 0 ? n * 6 * scale - scale : 0;
}

void Renderer::drawText(int x, int y, const char* s, int scale, SDL_Color col) {
    SDL_SetRenderDrawColor(ren_, col.r, col.g, col.b, col.a);
    for (; *s; ++s, x += 6 * scale) {
        const char* g = glyph(*s);
        if (!g) continue;
        for (int r = 0; r < 7; ++r)
            for (int c = 0; c < 5; ++c)
                if (g[r * 5 + c] == '1') {
                    SDL_Rect px{x + c * scale, y + r * scale, scale, scale};
                    SDL_RenderFillRect(ren_, &px);
                }
    }
}

void Renderer::drawNumber(int x, int y, int v, int scale, SDL_Color c) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%d", v);
    drawText(x, y, buf, scale, c);
}

void Renderer::draw(const Game& g) {
    SDL_SetRenderDrawColor(ren_, 22, 22, 32, 255);
    SDL_RenderClear(ren_);

    // 보드 배경 + 격자
    fillRect(BOARD_X, BOARD_Y, BOARD_W * CELL, BOARD_H * CELL, {10, 10, 16, 255});
    for (int x = 1; x < BOARD_W; ++x)
        fillRect(BOARD_X + x * CELL, BOARD_Y, 1, BOARD_H * CELL, {30, 30, 44, 255});
    for (int y = 1; y < BOARD_H; ++y)
        fillRect(BOARD_X, BOARD_Y + y * CELL, BOARD_W * CELL, 1, {30, 30, 44, 255});

    // 고정된 블록
    for (int y = 0; y < BOARD_H; ++y)
        for (int x = 0; x < BOARD_W; ++x)
            if (int v = g.cell(x, y)) drawCell(BOARD_X + x * CELL, BOARD_Y + y * CELL, CELL, v - 1);

    // 고스트 + 현재 블록
    if (g.state() != Game::State::GameOver) {
        Piece gh = g.ghost();
        drawPiece(gh, BOARD_X + gh.x * CELL, BOARD_Y + gh.y * CELL, CELL, 70);
    }
    const Piece& cur = g.current();
    // y가 음수일 수 있는 칸은 보드 밖이므로 그리지 않음 (현재 구현에서는 y>=0)
    drawPiece(cur, BOARD_X + cur.x * CELL, BOARD_Y + cur.y * CELL, CELL);

    fillRect(BOARD_X - 2, BOARD_Y - 2, BOARD_W * CELL + 4, 2, GRAY);
    fillRect(BOARD_X - 2, BOARD_Y + BOARD_H * CELL, BOARD_W * CELL + 4, 2, GRAY);
    fillRect(BOARD_X - 2, BOARD_Y - 2, 2, BOARD_H * CELL + 4, GRAY);
    fillRect(BOARD_X + BOARD_W * CELL, BOARD_Y - 2, 2, BOARD_H * CELL + 4, GRAY);

    // 오른쪽 패널
    drawText(PANEL_X, 30, "SCORE", 2, GRAY);
    drawNumber(PANEL_X, 52, g.score(), 3, WHITE);
    drawText(PANEL_X, 100, "LEVEL", 2, GRAY);
    drawNumber(PANEL_X, 122, g.level(), 3, WHITE);
    drawText(PANEL_X, 170, "LINES", 2, GRAY);
    drawNumber(PANEL_X, 192, g.lines(), 3, WHITE);
    drawText(PANEL_X, 240, "HIGH", 2, GRAY);
    drawNumber(PANEL_X, 262, g.highScore(), 3, YELLOW);

    drawText(PANEL_X, 330, "NEXT", 2, GRAY);
    fillRect(PANEL_X, 355, 110, 90, {10, 10, 16, 255});
    const Piece& nx = g.next();
    const int ps = 20;
    int pw = nx.n * ps;
    drawPiece(nx, PANEL_X + (110 - pw) / 2, 355 + (90 - pw) / 2, ps);

    // 일시정지 / 게임오버 오버레이
    if (g.state() != Game::State::Playing) {
        fillRect(BOARD_X, BOARD_Y, BOARD_W * CELL, BOARD_H * CELL, {0, 0, 0, 170});
        const int cx = BOARD_X + BOARD_W * CELL / 2;
        const int cy = BOARD_Y + BOARD_H * CELL / 2;
        if (g.state() == Game::State::Paused) {
            drawText(cx - textWidth("PAUSED", 4) / 2, cy - 14, "PAUSED", 4, WHITE);
        } else {
            drawText(cx - textWidth("GAME OVER", 4) / 2, cy - 30, "GAME OVER", 4, {240, 70, 70, 255});
            drawText(cx - textWidth("PRESS ROTATE", 2) / 2, cy + 20, "PRESS ROTATE", 2, WHITE);
        }
    }

    SDL_RenderPresent(ren_);
}
