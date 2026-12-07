#!/bin/sh
# Tetris Box 자동 실행 제거.  사용법: sudo sh deploy/uninstall.sh
set -u
[ "$(id -u)" -eq 0 ] || { echo "sudo 로 실행하세요"; exit 1; }
systemctl disable --now tetris.service tetris-pwm.service tetris-novnc.service tetris-vnc.service 2>/dev/null
rm -f /etc/systemd/system/tetris.service /etc/systemd/system/tetris-pwm.service \
      /etc/systemd/system/tetris-vnc.service /etc/systemd/system/tetris-novnc.service
rm -rf /etc/systemd/system/tetris.service.d /usr/local/lib/tetris-box
systemctl daemon-reload
echo "제거했습니다. (/etc/default/tetris-box, /etc/udev/rules.d/99-tetris-gpio.rules 는 남겨 둠)"
