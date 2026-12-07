# Tetris Box 자동 실행 (systemd)

부팅하면 PWM(부저)을 준비하고, X 화면(HDMI 데스크톱 또는 VNC)이 뜨면 테트리스를 전체 화면으로 실행합니다.

| 파일 | 역할 |
|---|---|
| tetris-pwm.service | 부팅 시 root로 pwm_setup.sh 실행 (GPIO18 PWM export + 권한) |
| tetris.service | 사용자 권한으로 게임 실행, 비정상 종료 시 3초 뒤 재시작 |
| tetris-launch.sh | X 화면을 찾을 때까지 기다린 뒤 DISPLAY/XAUTHORITY 를 잡고 게임 실행 |
| tetris-box.conf | /etc/default/tetris-box 로 설치되는 설정 (화면 번호, 실행 옵션) |
| 99-tetris-gpio.rules | /dev/gpiochip* 권한이 없을 때만 설치되는 udev 규칙 |
| install.sh / uninstall.sh | 설치 / 제거 |

## 설치
```
cd ~/mep/final
sudo sh deploy/install.sh
```

## 자주 쓰는 명령
```
systemctl status tetris          # 상태
journalctl -u tetris -f          # 로그 (어느 화면에 띄웠는지 나옴)
sudo systemctl stop tetris       # 직접 ./build/tetris 로 테스트하기 전에 (GPIO 충돌 방지)
sudo systemctl restart tetris    # 다시 실행 (ESC로 끄면 자동 재시작 안 함)
sudo nano /etc/default/tetris-box
```

## VNC로 보기 (데스크톱 없는 라즈베리파이)
`install.sh` 다음에 `sudo sh deploy/install-vnc.sh` 를 실행하면 부팅 시
가상 화면(:1) + VNC + noVNC(6080)가 켜지고 게임이 그 화면에 자동으로 뜹니다.
노트북 브라우저: `http://라즈베리파이IP:6080/vnc.html?autoconnect=1&resize=scale`

## 게임이 VNC 화면에 안 보일 때
`ls /tmp/.X11-unix` 로 화면 번호를 확인합니다 (X0 → :0, X1 → :1).
VNC가 보여주는 화면이 :1 이면 `/etc/default/tetris-box` 에서 `TETRIS_DISPLAY=:1` 로 바꾸고 `sudo systemctl restart tetris`.

## 데스크톱 없이 HDMI에 바로 띄우려면
`TETRIS_WAIT_SEC=20`, `TETRIS_KMSDRM=1` 로 설정합니다. (이 경우 VNC에는 보이지 않음)
