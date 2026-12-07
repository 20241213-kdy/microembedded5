#!/bin/sh
# Tetris Box 실행기: X 화면(HDMI 데스크톱 또는 VNC)이 준비될 때까지 기다렸다가 게임을 실행합니다.
# tetris.service 가 사용합니다. 설정은 /etc/default/tetris-box 에서 바꿉니다.
set -u

PROJECT="${TETRIS_DIR:?TETRIS_DIR not set}"
BIN="${TETRIS_BIN:-$PROJECT/build/tetris}"
ARGS="${TETRIS_ARGS:---fullscreen}"
SCORE="${TETRIS_SCORE:-$PROJECT/highscore.txt}"
WANT="${TETRIS_DISPLAY:-auto}"       # auto / :0 / :1 ...
WAIT="${TETRIS_WAIT_SEC:-0}"         # 0 = 화면이 생길 때까지 계속 대기
KMS="${TETRIS_KMSDRM:-0}"            # 1 = 대기 시간이 지나도 화면이 없으면 HDMI에 직접 출력

if [ ! -x "$BIN" ]; then
    echo "실행 파일이 없습니다: $BIN  (cmake -S . -B build && cmake --build build)" >&2
    exit 1
fi

find_display() {
    if [ "$WANT" != auto ]; then
        n="${WANT#:}"
        [ -S "/tmp/.X11-unix/X$n" ] && echo ":$n"
        return
    fi
    if [ -S /tmp/.X11-unix/X0 ]; then echo ":0"; return; fi
    for s in /tmp/.X11-unix/X*; do
        [ -S "$s" ] && { echo ":${s##*/X}"; return; }
    done
}

find_xauth() {
    if [ -n "${TETRIS_XAUTHORITY:-}" ]; then echo "$TETRIS_XAUTHORITY"; return; fi
    uid=$(id -u)
    for f in "/run/user/$uid/gdm/Xauthority" /run/user/"$uid"/.mutter-Xwaylandauth.* \
             "$HOME/.Xauthority" /run/user/"$uid"/xauth_*; do
        [ -f "$f" ] && { echo "$f"; return; }
    done
}

waited=0
while :; do
    d=$(find_display)
    [ -n "$d" ] && break
    if [ "$WAIT" -gt 0 ] && [ "$waited" -ge "$WAIT" ]; then
        if [ "$KMS" = 1 ]; then
            echo "X 화면이 없어 KMSDRM(HDMI 직접 출력)으로 실행합니다."
            export SDL_VIDEODRIVER=kmsdrm
            # shellcheck disable=SC2086
            exec "$BIN" $ARGS --score "$SCORE"
        fi
        echo "${WAIT}초 동안 X 화면을 찾지 못했습니다." >&2
        exit 1
    fi
    [ $((waited % 30)) -eq 0 ] && echo "X 화면을 기다리는 중... (${waited}초, /tmp/.X11-unix 확인)"
    sleep 1
    waited=$((waited + 1))
done

export DISPLAY="$d"
xa=$(find_xauth)
[ -n "$xa" ] && export XAUTHORITY="$xa"
export SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-x11}"
sleep "${TETRIS_START_DELAY:-2}"   # 데스크톱이 완전히 뜰 시간을 조금 줌

echo "실행: DISPLAY=$DISPLAY XAUTHORITY=${XAUTHORITY:-(없음)} $BIN $ARGS"
cd "$PROJECT" || exit 1
# shellcheck disable=SC2086
exec "$BIN" $ARGS --score "$SCORE"
