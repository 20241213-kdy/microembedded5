# Tetris Box (게임 + GPIO 버튼 + LED, 부저 제외)

## 의존성 (Ubuntu / Raspberry Pi)
    sudo apt install clang cmake pkg-config libsdl2-dev libgpiod-dev   # libgpiod 1.6.x, 2.x 모두 지원

## 빌드
    cmake -S . -B build -DCMAKE_CXX_COMPILER=clang++
    cmake --build build -j
    # PC에서 키보드만 테스트: -DTETRIS_USE_GPIO=OFF

## 실행
    ./build/tetris                # 창 모드
    ./build/tetris --fullscreen   # 전체 화면
    ./build/tetris --no-gpio      # GPIO 사용 안 함
    ./build/tetris --score /var/lib/tetris/highscore.txt

옵션: `--chip /dev/gpiochipN`, `--score FILE`

## 조작
| 동작 | GPIO(BCM) | 키보드 |
|---|---|---|
| 좌 이동 | 17 | ←, A |
| 우 이동 | 27 | →, D |
| 회전 | 22 | ↑, W, Space |
| 빠른 낙하(누르는 동안) | 23 | ↓, S |
| 일시정지/재시작 | 24 | P, Enter |
| 종료 | - | Esc |

게임 오버 화면에서는 회전 또는 일시정지 버튼으로 다시 시작합니다.

## LED (GPIO25, 물리 핀 22)
    GPIO25 -> 220~330옴 저항 -> LED 긴 다리(+), LED 짧은 다리(-) -> GND
- 줄 삭제: 지운 줄 수만큼 빠르게 깜빡 (1~4회)
- 게임 오버: 느리게 3회 깜빡
- GPIO를 열 수 없으면 LED 없이 계속 실행됩니다.
