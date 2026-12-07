#!/usr/bin/env bash
set -euo pipefail

DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DISP=":99"
VNC_PORT=5900
WEB_PORT=6080

PIDS=()
cleanup() {
  for pid in "${PIDS[@]:-}"; do
    kill "$pid" 2>/dev/null || true
  done
}
trap cleanup EXIT INT TERM

# Start virtual X display matching Tetris window size (480x640)
Xvfb "$DISP" -screen 0 480x640x24 -nolisten tcp >/tmp/tetris_xvfb.log 2>&1 &
PIDS+=($!)

# Wait until Xvfb socket is ready
for _ in $(seq 1 30); do
  if [ -S "/tmp/.X11-unix/X${DISP#:}" ]; then
    break
  fi
  sleep 0.1
done

x11vnc -display "$DISP" -forever -shared -nopw -listen 127.0.0.1 -rfbport "$VNC_PORT" >/tmp/tetris_x11vnc.log 2>&1 &
PIDS+=($!)

websockify --web=/usr/share/novnc "$WEB_PORT" "127.0.0.1:$VNC_PORT" >/tmp/tetris_novnc.log 2>&1 &
PIDS+=($!)

echo "noVNC ready: http://10.121.174.6:${WEB_PORT}/vnc.html?autoconnect=1"
echo "Or via SSH tunnel / IDE port forward: http://localhost:${WEB_PORT}/vnc.html?autoconnect=1"

cd "$DIR"
DISPLAY="$DISP" SDL_RENDER_DRIVER=software ./build/tetris "$@"
