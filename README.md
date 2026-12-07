# Tetris Box (게임 + GPIO 버튼 + LED + 패시브 부저)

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

## 패시브 부저 (GPIO18 = 하드웨어 PWM0, 물리 핀 12)
    GPIO18 -> 부저(+), 부저(-) -> GND
1. `/boot/firmware/config.txt` 맨 아래에 `dtoverlay=pwm,pin=18,func=2` 추가 후 `sudo reboot`
2. 부팅할 때마다: `sudo scripts/pwm_setup.sh`  (PWM 채널 export + 권한 부여)
3. 실행: `./build/tetris` (옵션 `--no-sound`, `--pwmchip N`)
- 블록 고정: 짧은 삑 / 줄 삭제: 올라가는 음(줄 수가 많을수록 길게) / 게임 오버: 내려가는 음

## 부팅 시 자동 실행 (systemd)
부팅 시 `tetris-pwm.service`(GPIO18 PWM 설정)가 먼저 완료된 뒤 `tetris.service`(`--score /var/lib/tetris/highscore.txt`)가 순서대로 실행됩니다.

    sudo ./systemd/install.sh             # noVNC 웹 접속용 (run_remote.sh, 기본)
    sudo ./systemd/install.sh --hdmi      # HDMI 직결 콘솔용 (SDL_VIDEODRIVER=kmsdrm)
    sudo ./systemd/install.sh --desktop   # X11 데스크톱 환경(graphical.target) 사용 시

설치 후 확인 및 제어:

    sudo systemctl start tetris.service
    systemctl status tetris-pwm.service tetris.service
    journalctl -u tetris-pwm.service -u tetris.service -b

기본 noVNC 모드로 실행 중이면 `http://localhost:6080/vnc.html?autoconnect=1`(포트 포워딩) 또는 `http://<라즈베리파이IP>:6080/vnc.html?autoconnect=1`로 바로 접속할 수 있습니다. (수동으로 띄운 `./run_remote.sh`가 있다면 먼저 종료한 뒤 `systemctl start` 하세요.)

부저 PWM을 사용하려면 `/boot/firmware/config.txt`에 `dtoverlay=pwm,pin=18,func=2`가 추가되어 있어야 하며, 실행 사용자는 `gpio`(HDMI 모드는 `video`, `render`, `input` 포함) 그룹에 속해 있어야 합니다.
