#!/bin/sh
# 하드웨어 PWM 채널을 export하고 지정한 사용자가 쓸 수 있게 권한을 줍니다.
# 부팅할 때마다 한 번 필요합니다.  사용법: sudo scripts/pwm_setup.sh [chip=0] [channel=0] [owner]
# 사전 조건: /boot/firmware/config.txt 에 dtoverlay=pwm,pin=18,func=2 추가 후 재부팅
CHIP="/sys/class/pwm/pwmchip${1:-0}"
CH="${2:-0}"
OWNER="${3:-${PWM_USER:-${SUDO_USER:-root}}}"

# 부팅 직후 sysfs 노드가 늦게 올라오는 경우를 대비해 최대 3초 대기
i=0
while [ ! -d "$CHIP" ] && [ "$i" -lt 30 ]; do
    sleep 0.1
    i=$((i + 1))
done

if [ ! -d "$CHIP" ]; then
    echo "$CHIP 이(가) 없습니다. dtoverlay=pwm,pin=18,func=2 를 추가하고 재부팅했는지 확인하세요."
    echo "사용 가능한 PWM 칩: $(ls /sys/class/pwm 2>/dev/null)"
    exit 1
fi

[ -d "$CHIP/pwm$CH" ] || echo "$CH" > "$CHIP/export" || exit 1

i=0
while [ ! -e "$CHIP/pwm$CH/enable" ] && [ "$i" -lt 20 ]; do
    sleep 0.1
    i=$((i + 1))
done

if [ ! -e "$CHIP/pwm$CH/enable" ]; then
    echo "$CHIP/pwm$CH/enable 이(가) 생성되지 않았습니다."
    exit 1
fi

for f in period duty_cycle enable polarity; do
    [ -e "$CHIP/pwm$CH/$f" ] && chown "$OWNER" "$CHIP/pwm$CH/$f" && chmod u+rw "$CHIP/pwm$CH/$f"
done
echo "OK: $CHIP/pwm$CH 사용 준비 완료 (소유자: $OWNER)"
