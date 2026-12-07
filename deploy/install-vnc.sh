#!/bin/sh
# 라즈베리파이 안에 가상 화면(:1) + VNC + noVNC(6080)를 부팅 시 자동 실행하고,
# 테트리스를 그 화면에 띄우도록 설정합니다.  (먼저 install.sh 를 실행한 상태여야 함)
# 사용법: cd ~/mep/final && sudo sh deploy/install-vnc.sh
set -eu
[ "$(id -u)" -eq 0 ] || { echo "sudo 로 실행하세요: sudo sh deploy/install-vnc.sh"; exit 1; }
[ -f /etc/systemd/system/tetris.service ] || { echo "먼저 sudo sh deploy/install.sh 를 실행하세요."; exit 1; }

DEPLOY=$(cd "$(dirname "$0")" && pwd)
U="${1:-${SUDO_USER:-}}"
[ -n "$U" ] && [ "$U" != root ] || { echo "사용자를 지정하세요: sudo sh deploy/install-vnc.sh <사용자>"; exit 1; }

echo "== 패키지 설치 (tigervnc, novnc, websockify)"
apt-get update
apt-get install -y tigervnc-standalone-server novnc websockify

XVNC=$(command -v Xtigervnc || command -v Xvnc || true)
WS=$(command -v websockify || true)
[ -n "$XVNC" ] || { echo "Xtigervnc/Xvnc 를 찾지 못했습니다."; exit 1; }
[ -n "$WS" ] || { echo "websockify 를 찾지 못했습니다."; exit 1; }
[ -f /usr/share/novnc/vnc.html ] || { echo "/usr/share/novnc/vnc.html 이 없습니다."; exit 1; }

for unit in tetris-vnc.service tetris-novnc.service; do
    sed -e "s|@USER@|$U|g" -e "s|@XVNC@|$XVNC|g" -e "s|@WEBSOCKIFY@|$WS|g" -e 's/\r$//' \
        "$DEPLOY/$unit" > "/etc/systemd/system/$unit"
done

# 게임은 VNC 화면(:1)이 켜진 뒤에 실행
install -d /etc/systemd/system/tetris.service.d
cat > /etc/systemd/system/tetris.service.d/vnc.conf <<'CONF'
[Unit]
Wants=tetris-vnc.service
After=tetris-vnc.service
CONF

# 설정 파일의 화면 번호를 :1 로
CONF=/etc/default/tetris-box
if grep -q '^TETRIS_DISPLAY=' "$CONF"; then
    sed -i 's/^TETRIS_DISPLAY=.*/TETRIS_DISPLAY=:1/' "$CONF"
else
    echo 'TETRIS_DISPLAY=:1' >> "$CONF"
fi
grep -q '^VNC_GEOMETRY=' "$CONF" || printf '\n# VNC 가상 화면 크기 (게임 창 480x640 에 딱 맞춤)\nVNC_GEOMETRY=480x640\n' >> "$CONF"

systemctl daemon-reload
systemctl enable tetris-vnc.service tetris-novnc.service tetris.service
systemctl restart tetris-vnc.service tetris-novnc.service
systemctl restart tetris.service

IP=$(hostname -I 2>/dev/null | awk '{print $1}')
echo
echo "== 완료. 노트북 브라우저에서 접속하세요:"
echo "   http://${IP:-라즈베리파이IP}:6080/vnc.html?autoconnect=1&resize=scale"
echo "   (접속이 막히면: ssh -L 6081:localhost:6080 $U@${IP:-IP} 후 http://localhost:6081/vnc.html?autoconnect=1)"
