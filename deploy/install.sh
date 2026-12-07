#!/bin/sh
# Tetris Box 자동 실행 설치.  사용법: cd ~/mep/final && sudo sh deploy/install.sh [사용자]
set -eu

if [ "$(id -u)" -ne 0 ]; then
    echo "sudo 로 실행하세요: sudo sh deploy/install.sh"; exit 1
fi

DEPLOY=$(cd "$(dirname "$0")" && pwd)
PROJECT=$(cd "$DEPLOY/.." && pwd)
U="${1:-${SUDO_USER:-}}"
if [ -z "$U" ] || [ "$U" = root ]; then
    echo "게임을 실행할 사용자를 지정하세요: sudo sh deploy/install.sh <사용자>"; exit 1
fi
id "$U" >/dev/null 2>&1 || { echo "사용자 $U 가 없습니다."; exit 1; }
G=$(id -gn "$U")
LIB=/usr/local/lib/tetris-box

echo "== 프로젝트: $PROJECT  /  사용자: $U"

# 1) 빌드 확인 (없으면 빌드)
if [ ! -x "$PROJECT/build/tetris" ]; then
    echo "== build/tetris 가 없어 빌드합니다"
    su "$U" -c "cd '$PROJECT' && cmake -S . -B build && cmake --build build -j4"
fi

# 2) 스크립트 설치 (부팅 때 root 가 실행하므로 사용자 폴더가 아닌 곳에 복사)
[ -f "$PROJECT/scripts/pwm_setup.sh" ] || { echo "scripts/pwm_setup.sh 가 없습니다."; exit 1; }
install -d "$LIB"
install -m 755 "$PROJECT/scripts/pwm_setup.sh" "$LIB/pwm_setup.sh"
install -m 755 "$DEPLOY/tetris-launch.sh" "$LIB/tetris-launch.sh"
sed -i 's/\r$//' "$LIB/pwm_setup.sh" "$LIB/tetris-launch.sh"   # 윈도우 줄바꿈 제거

# 3) 설정 파일 (이미 있으면 유지)
if [ ! -f /etc/default/tetris-box ]; then
    install -m 644 "$DEPLOY/tetris-box.conf" /etc/default/tetris-box
    sed -i 's/\r$//' /etc/default/tetris-box
fi

# 4) GPIO 권한: 사용자가 /dev/gpiochip0 을 못 쓰면 gpio 그룹 + udev 규칙 추가
GROUPS_EXTRA=""
getent group video >/dev/null && GROUPS_EXTRA="video"
if ! su "$U" -s /bin/sh -c 'test -r /dev/gpiochip0 -a -w /dev/gpiochip0'; then
    echo "== GPIO 권한 설정 (gpio 그룹 + udev 규칙)"
    getent group gpio >/dev/null || groupadd --system gpio
    install -m 644 "$DEPLOY/99-tetris-gpio.rules" /etc/udev/rules.d/99-tetris-gpio.rules
    udevadm control --reload-rules
    udevadm trigger --subsystem-match=gpio || true
    usermod -aG gpio "$U"
fi
getent group gpio >/dev/null && GROUPS_EXTRA="$GROUPS_EXTRA gpio"
getent group render >/dev/null && GROUPS_EXTRA="$GROUPS_EXTRA render"

# 5) systemd 서비스 설치
for unit in tetris-pwm.service tetris.service; do
    sed -e "s|@USER@|$U|g" -e "s|@GROUP@|$G|g" -e "s|@PROJECT@|$PROJECT|g" \
        -e "s|@GROUPS@|$GROUPS_EXTRA|g" -e 's/\r$//' \
        "$DEPLOY/$unit" > "/etc/systemd/system/$unit"
done
systemctl daemon-reload
systemctl enable tetris-pwm.service tetris.service

# 6) PWM 오버레이 확인
CFG=/boot/firmware/config.txt; [ -f "$CFG" ] || CFG=/boot/config.txt
if ! grep -qE '^[[:space:]]*dtoverlay=pwm' "$CFG" 2>/dev/null; then
    echo
    echo "!! $CFG 에 PWM 오버레이가 없습니다. 부저를 쓰려면 아래 줄을 추가하고 재부팅하세요:"
    echo "   dtoverlay=pwm,pin=18,func=2"
fi

systemctl restart tetris-pwm.service || echo "!! PWM 준비 실패 (소리 없이 실행됩니다): journalctl -u tetris-pwm"
systemctl restart tetris.service

echo
echo "== 설치 완료. 다음 부팅부터 자동 실행됩니다."
echo "   상태:   systemctl status tetris"
echo "   로그:   journalctl -u tetris -f"
echo "   중지:   sudo systemctl stop tetris      (직접 ./build/tetris 로 테스트할 때)"
echo "   설정:   sudo nano /etc/default/tetris-box"
