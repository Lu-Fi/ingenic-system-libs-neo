#!/bin/sh
# SU_LED_Command host test: fixture dir for the sysfs GPIO flow and the device-tree compatible file (openimp #1003)
set -e
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
mkdir -p "$T/gpio7"; : > "$T/export"; : > "$T/unexport"
for f in active_low direction value; do : > "$T/gpio7/$f"; done
cc -std=c11 -D_GNU_SOURCE -Wall -Wextra -Iinclude -Ilibsysutils -DSU_LED_GPIO_DIR="\"$T/\"" \
   -DSU_LED_DT_COMPAT="\"$T/compat\"" tests/test_su_led.c libsysutils/su_led.c -o "$T/t"
"$T/t"
