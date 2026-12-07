#include <SDL.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "buzzer.hpp"
#include "gpio.hpp"
#include "led.hpp"
#include "renderer.hpp"
#include "tetris.hpp"

// 버튼 순서 = GPIO 배열 순서
enum Btn { LEFT, RIGHT, ROTATE, DROP, PAUSE, BTN_COUNT };

// 보고서의 핀 할당안 (BCM): 좌 17, 우 27, 회전 22, 낙하 23, 일시정지 24
constexpr std::array<unsigned int, BTN_COUNT> GPIO_PINS = {17, 27, 22, 23, 24};

constexpr unsigned int LED_PIN = 25;  // GPIO25 (물리 핀 22), 220~330Ω 직렬 저항

constexpr int DAS_MS = 170;  // 좌우 키를 누르고 있을 때 반복 시작까지 지연
constexpr int ARR_MS = 50;   // 반복 간격

int main(int argc, char** argv) {
    bool fullscreen = false;
    bool useGpio = true;
    bool useSound = true;
    int pwmChip = 0;
    std::string scorePath = "highscore.txt";
    std::string chipPath = "/dev/gpiochip0";

    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--fullscreen")) fullscreen = true;
        else if (!std::strcmp(argv[i], "--no-gpio")) useGpio = false;
        else if (!std::strcmp(argv[i], "--no-sound")) useSound = false;
        else if (!std::strcmp(argv[i], "--pwmchip") && i + 1 < argc) pwmChip = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "--score") && i + 1 < argc) scorePath = argv[++i];
        else if (!std::strcmp(argv[i], "--chip") && i + 1 < argc) chipPath = argv[++i];
        else {
            std::fprintf(stderr,
                         "usage: %s [--fullscreen] [--no-gpio] [--no-sound] [--pwmchip N] [--score FILE] "
                         "[--chip /dev/gpiochipN]\n",
                         argv[0]);
            return 1;
        }
    }

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }

    Renderer renderer;
    if (!renderer.init(fullscreen)) {
        SDL_Quit();
        return 1;
    }

    Game game(scorePath);

    GpioButtons gpio;
    if (useGpio && !gpio.open(chipPath.c_str(), GPIO_PINS))
        std::fprintf(stderr, "GPIO unavailable, using keyboard only\n");

    Led led;
    if (useGpio && !led.open(chipPath.c_str(), LED_PIN))
        std::fprintf(stderr, "LED unavailable (GPIO%u), continuing without LED\n", LED_PIN);

    Buzzer buzzer;  // GPIO18 = PWM0 채널 0
    if (useSound) {
        std::string dir = "/sys/class/pwm/pwmchip" + std::to_string(pwmChip) + "/pwm0";
        if (!buzzer.open(dir)) std::fprintf(stderr, "Buzzer unavailable, continuing without sound\n");
    }

    std::array<bool, BTN_COUNT> prevDown{};
    std::array<int, BTN_COUNT> holdMs{}, nextRepeat{};
    bool running = true;
    Uint32 last = SDL_GetTicks();

    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE) running = false;
        }

        Uint32 now = SDL_GetTicks();
        int dt = static_cast<int>(std::min<Uint32>(now - last, 100));
        last = now;

        // 입력 수집: 키보드(테스트용) + GPIO 버튼 -> 하나로 합침
        const Uint8* ks = SDL_GetKeyboardState(nullptr);
        std::array<bool, GpioButtons::COUNT> gp{};
        gpio.poll(now, gp);

        std::array<bool, BTN_COUNT> down{};
        down[LEFT] = ks[SDL_SCANCODE_LEFT] || ks[SDL_SCANCODE_A] || gp[LEFT];
        down[RIGHT] = ks[SDL_SCANCODE_RIGHT] || ks[SDL_SCANCODE_D] || gp[RIGHT];
        down[ROTATE] = ks[SDL_SCANCODE_UP] || ks[SDL_SCANCODE_W] || ks[SDL_SCANCODE_SPACE] || gp[ROTATE];
        down[DROP] = ks[SDL_SCANCODE_DOWN] || ks[SDL_SCANCODE_S] || gp[DROP];
        down[PAUSE] = ks[SDL_SCANCODE_P] || ks[SDL_SCANCODE_RETURN] || gp[PAUSE];

        std::array<bool, BTN_COUNT> pressed{};
        for (int i = 0; i < BTN_COUNT; ++i) pressed[i] = down[i] && !prevDown[i];
        prevDown = down;

        // 게임 상태에 입력 반영
        if (game.state() == Game::State::GameOver) {
            if (pressed[ROTATE] || pressed[PAUSE]) game.reset();
        } else {
            if (pressed[PAUSE]) game.togglePause();
            if (game.state() == Game::State::Playing) {
                if (pressed[ROTATE]) game.rotate();

                auto repeatable = [&](int b, bool (Game::*move)()) {
                    if (pressed[b]) {
                        (game.*move)();
                        holdMs[b] = 0;
                        nextRepeat[b] = DAS_MS;
                    } else if (down[b]) {
                        holdMs[b] += dt;
                        while (holdMs[b] >= nextRepeat[b]) {
                            (game.*move)();
                            nextRepeat[b] += ARR_MS;
                        }
                    }
                };
                repeatable(LEFT, &Game::moveLeft);
                repeatable(RIGHT, &Game::moveRight);

                game.update(dt, down[DROP]);
            }
        }

        // 게임 이벤트 -> LED / 부저 효과 (우선순위: 게임오버 > 줄삭제 > 고정)
        GameEvents ev = game.takeEvents();
        if (ev.linesCleared > 0) led.blink(ev.linesCleared, 80, 80, now);  // 지운 줄 수만큼 깜빡
        if (ev.gameOver) led.blink(3, 300, 200, now);
        if (ev.gameOver) buzzer.playGameOver(now);
        else if (ev.linesCleared > 0) buzzer.playLineClear(ev.linesCleared, now);
        else if (ev.pieceLocked) buzzer.playLock(now);
        led.update(now);
        buzzer.update(now);

        renderer.draw(game);
        SDL_Delay(2);  // vsync 미사용(소프트웨어 렌더러) 시 CPU 점유 완화
    }

    led.set(false);
    buzzer.stop();
    SDL_Quit();
    return 0;
}
