#pragma once
#include <array>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

constexpr int BOARD_W = 10;
constexpr int BOARD_H = 20;

struct Piece {
    int type = 0;  // 0..6 : I O T S Z J L
    int n = 3;     // 회전 행렬 크기
    int x = 0;     // 보드 상의 왼쪽 위 좌표
    int y = 0;
    std::array<std::array<uint8_t, 4>, 4> m{};
};

// 입력/화면과 무관한 순수 게임 로직
class Game {
public:
    enum class State { Playing, Paused, GameOver };

    explicit Game(std::string highScorePath);

    void reset();
    void update(int dtMs, bool softDropHeld);
    bool moveLeft();
    bool moveRight();
    bool rotate();
    void togglePause();

    State state() const { return state_; }
    int cell(int x, int y) const { return board_[y][x]; }  // 0=빈칸, 1..7=블록 종류+1
    const Piece& current() const { return cur_; }
    const Piece& next() const { return next_; }
    Piece ghost() const;
    int score() const { return score_; }
    int level() const { return level_; }
    int lines() const { return lines_; }
    int highScore() const { return high_; }

private:
    bool collides(const Piece& p) const;
    bool tryMove(int dx, int dy);
    void lockPiece();
    void spawn();
    int gravityMs() const;
    int drawFromBag();
    void loadHighScore();
    void saveHighScore();

    std::array<std::array<uint8_t, BOARD_W>, BOARD_H> board_{};
    Piece cur_, next_;
    State state_ = State::Playing;
    int score_ = 0, level_ = 1, lines_ = 0, high_ = 0;
    int accMs_ = 0;
    std::vector<int> bag_;
    std::mt19937 rng_{std::random_device{}()};
    std::string scorePath_;
};
