#!/bin/sh
# Temporary RAM-session test for pins found in the stock G2425GA LED table.
# Run as: sh /tmp/test-led-gpio.sh 8
set -eu

case "${1:-}" in
    1|3|4|5|6|7|8|10|22|23|28) gpio=$1 ;;
    *) echo "Use one of: 1 3 4 5 6 7 8 10 22 23 28" >&2; exit 2 ;;
esac

base=$(cat /sys/class/gpio/gpiochip*/base)
pin=$((base + gpio))
echo "$pin" > /sys/class/gpio/export
dir="/sys/class/gpio/gpio$pin"
cleanup() {
    echo in > "$dir/direction" 2>/dev/null || true
    echo "$pin" > /sys/class/gpio/unexport 2>/dev/null || true
}
trap cleanup EXIT HUP INT TERM

echo "SoC GPIO$gpio (sysfs GPIO$pin): watch the front panel"
sleep 2
echo "GPIO$gpio HIGH for 3 seconds"
echo high > "$dir/direction"
sleep 3
echo "GPIO$gpio LOW for 3 seconds"
echo 0 > "$dir/value"
sleep 3
echo "GPIO$gpio restored to input"
