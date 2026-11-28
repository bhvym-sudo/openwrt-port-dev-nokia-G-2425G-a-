#!/bin/sh
# Read-only stock-firmware inventory. Set SSHPASS in the environment to use
# sshpass, or remove the sshpass prefix to authenticate interactively.
set -eu
umask 077
dest=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)/stock-hardware
mkdir -p "$dest"
host=${1:-ONTUSER@192.168.1.1}
sshpass -e ssh -T -F /dev/null -o ConnectTimeout=8 -o StrictHostKeyChecking=accept-new "$host" 'sh -s' > "$dest/inventory.txt" <<'REMOTE'
section() { printf '\n===== %s =====\n' "$1"; }
section uname
uname -a
section cpuinfo
cat /proc/cpuinfo
section cmdline
cat /proc/cmdline
section mtd
cat /proc/mtd
section iomem
cat /proc/iomem
section pci
cat /proc/bus/pci/devices 2>/dev/null || true
for d in /sys/bus/pci/devices/*; do
  [ -d "$d" ] || continue
  printf '%s ' "$d"
  for x in vendor device subsystem_vendor subsystem_device class; do
    printf '%s=' "$x"
    cat "$d/$x" 2>/dev/null || true
  done
done
section interfaces
ifconfig -a 2>/dev/null || cat /proc/net/dev
section modules
cat /proc/modules
section leds
ls -l /sys/class/leds 2>/dev/null || true
section gpio
ls -l /sys/class/gpio 2>/dev/null || true
section device_tree
ls -ld /proc/device-tree /sys/firmware/devicetree/base 2>/dev/null || true
section mtd_sysfs
for d in /sys/class/mtd/mtd[0-9]*; do
  [ -d "$d" ] || continue
  printf '%s ' "$d"
  for x in name size erasesize writesize; do
    printf '%s=' "$x"
    cat "$d/$x" 2>/dev/null || true
  done
done
REMOTE
sshpass -e ssh -T -F /dev/null -o ConnectTimeout=8 -o StrictHostKeyChecking=accept-new "$host" 'dmesg' > "$dest/dmesg.txt"
printf '%s\n' "$dest"
