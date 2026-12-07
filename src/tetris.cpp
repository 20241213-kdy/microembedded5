#include "tetris.hpp"

#include <algorithm>
#include <fstream>

namespace {

constexpr int SOFT_DROP_MS = 40;

struct Shape {
    int n;
    const char* rows[4];
};

const Shape SHAPES[7] = {
    {4, {"....", "####", "....", "...."}},  // I
    {2, {"##", "##", "", ""}},              // O
    {3, {".#.", "###", "...", ""}},         // T
    {3, {".##", "##.", "...", ""}},         // S
    {3, {"##.", ".##", "...", ""}},         // Z
    {3, {"#..", "###", "...", ""}},         // J
    {3, {"..#", "###", "...", ""}},         // L
};

Piece makePiece(int type) {
    Piece p;
    p.type = type;
    p.n = SHAPES[type].n;
    for (int r = 0; r < 4 && r < p.n; ++r)
        for (int c = 0; c < 4 && c < p.n; ++c)
            p.m[r][c] = SHAPES[type].rows[r][c] == '#' ? 1 : 0;
    return p;
}

Piece rotatedCW(const Piece& p) {
    Piece q = p;
    for (auto& row : q.m) row.fill(0);
    for (int r = 0; r < 4 && r < p.n; ++r)
        for (int c = 0; c < 4 && c < p.n; ++c)
            q.m[r][c] = p.m[(p.n - 1 - c) & 3][r];
    return q;
}

}  // namespace

Game::Game(std::string highScorePath) : scorePath_(std::move(highScorePath)) {
    loadHighScore();
    reset();
}

void Game::reset() {
    for (auto& row : board_) row.fill(0);
    score_ = 0;
    level_ = 1;
    lines_ = 0;
    accMs_ = 0;
    bag_.clear();
    state_ = State::Playing;
    events_ = GameEvents{};
    next_ = makePiece(drawFromBag());
    spawn();
}

int Game::drawFromBag() {
    if (bag_.empty()) {  // 7-bag: 7종을 한 번씩 섞어서 사용
        for (int i = 0; i < 7; ++i) bag_.push_back(i);
        std::shuffle(bag_.begin(), bag_.end(), rng_);
    }
    int t = bag_.back();
    bag_.pop_back();
    return t;
}

void Game::spawn() {
    cur_ = next_;
    next_ = makePiece(drawFromBag());
    cur_.x = (BOARD_W - cur_.n) / 2;
    cur_.y = 0;
    if (collides(cur_)) {
        state_ = State::GameOver;
        events_.gameOver = true;
        saveHighScore();
    }
}

bool Game::collides(const Piece& p) const {
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            if (!p.m[r][c]) continue;
            int bx = p.x + c, by = p.y + r;
            if (bx < 0 || bx >= BOARD_W || by >= BOARD_H) return true;
            if (by >= 0 && board_[by][bx]) return true;
        }
    }
    return false;
}

bool Game::tryMove(int dx, int dy) {
    Piece t = cur_;
    t.x += dx;
    t.y += dy;
    if (collides(t)) return false;
    cur_ = t;
    return true;
}

bool Game::moveLeft() { return state_ == State::Playing && tryMove(-1, 0); }
bool Game::moveRight() { return state_ == State::Playing && tryMove(1, 0); }

bool Game::rotate() {
    if (state_ != State::Playing) return false;
    Piece r = rotatedCW(cur_);
    for (int kick : {0, -1, 1, -2, 2}) {  // 간단한 벽 차기
        r.x = cur_.x + kick;
        if (!collides(r)) {
            cur_ = r;
            return true;
        }
    }
    return false;
}

void Game::togglePause() {
    if (state_ == State::Playing) state_ = State::Paused;
    else if (state_ == State::Paused) state_ = State::Playing;
}

GameEvents Game::takeEvents() {
    GameEvents e = events_;
    events_ = GameEvents{};
    return e;
}

Piece Game::ghost() const {
    Piece g = cur_;
    for (;;) {
        g.y++;
        if (collides(g)) {
            g.y--;
            break;
        }
    }
    return g;
}

int Game::gravityMs() const { return std::max(80, 800 - (level_ - 1) * 70); }

void Game::lockPiece() {
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 4; ++c)
            if (cur_.m[r][c]) {
                int bx = cur_.x + c, by = cur_.y + r;
                if (by >= 0) board_[by][bx] = static_cast<uint8_t>(cur_.type + 1);
            }

    int cleared = 0;
    for (int y = BOARD_H - 1; y >= 0;) {
        bool full = std::all_of(board_[y].begin(), board_[y].end(),
                                [](uint8_t v) { return v != 0; });
        if (full) {
            for (int yy = y; yy > 0; --yy) board_[yy] = board_[yy - 1];
            board_[0].fill(0);
            ++cleared;  // 같은 y를 다시 검사
        } else {
            --y;
        }
    }

    static const int POINTS[5] = {0, 100, 300, 500, 800};
    score_ += POINTS[cleared] * level_;
    lines_ += cleared;
    level_ = lines_ / 10 + 1;
    events_.pieceLocked = true;
    events_.linesCleared += cleared;
    spawn();
}

void Game::update(int dtMs, bool softDropHeld) {
    if (state_ != State::Playing) return;
    accMs_ += dtMs;
    int interval = gravityMs();
    if (softDropHeld) interval = std::min(interval, SOFT_DROP_MS);
    while (accMs_ >= interval && state_ == State::Playing) {
        accMs_ -= interval;
        if (tryMove(0, 1)) {
            if (softDropHeld) score_ += 1;
        } else {
            lockPiece();
        }
    }
}

void Game::loadHighScore() {
    std::ifstream in(scorePath_);
    int v = 0;
    if (in >> v && v > 0) high_ = v;
}

void Game::saveHighScore() {
    if (score_ <= high_) return;
    high_ = score_;
    std::ofstream out(scorePath_, std::ios::trunc);
    if (out) out << high_ << '\n';
}
