#!/bin/sh

# Temporary 5 GHz WPA2 Enterprise client test for Nokia G-2425G-A.
# Run interactively over the wired SSH connection. Changes remain uncommitted.
set -eu

if [ ! -t 0 ]; then
	echo 'Run this script in an interactive SSH shell.' >&2
	exit 1
fi

if ! apk info 2>/dev/null | grep -qx 'wpad-mbedtls'; then
	echo 'wpad-mbedtls is required for EAP TTLS/MSCHAPV2.' >&2
	exit 1
fi

printf 'STUD username: '
IFS= read -r STUD_USER
printf 'STUD password: '
IFS= read -r -s STUD_PASS
printf '\n'

if [ -z "$STUD_USER" ] || [ -z "$STUD_PASS" ]; then
	echo 'Username and password are both required.' >&2
	unset STUD_USER STUD_PASS
	exit 1
fi

uci set network.wwan=interface
uci set network.wwan.proto=dhcp
uci set wireless.radio1.country=IN
uci set wireless.radio1.channel=auto
uci set wireless.stud=wifi-iface
uci set wireless.stud.device=radio1
uci set wireless.stud.mode=sta
uci set wireless.stud.network=wwan
uci set wireless.stud.ssid=STUD
uci set wireless.stud.encryption=wpa2
uci set wireless.stud.eap_type=ttls
uci set wireless.stud.auth=MSCHAPV2
uci set "wireless.stud.identity=$STUD_USER"
uci set "wireless.stud.password=$STUD_PASS"
unset STUD_USER STUD_PASS

echo 'Starting 5 GHz STUD connection...'
wifi reload
sleep 20
ifstatus wwan
ping -c 2 -W 2 1.1.1.1 || true

echo 'Settings are temporary until you explicitly commit wireless and network.'
