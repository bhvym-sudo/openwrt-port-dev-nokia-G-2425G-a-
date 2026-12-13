#!/bin/sh
# Interactive 5 GHz uplink manager for the Nokia G-2425G-A.
# Run from a wired SSH session. Settings are saved only when requested.
set -u

[ -t 0 ] || { echo 'Run from an interactive SSH terminal.' >&2; exit 1; }
command -v iw >/dev/null 2>&1 || { echo 'iw is required.' >&2; exit 1; }
command -v uci >/dev/null 2>&1 || { echo 'uci is required.' >&2; exit 1; }
command -v whiptail >/dev/null 2>&1 || { echo 'whiptail is required.' >&2; exit 1; }

scan_file="$(mktemp /tmp/nokia-wifi-scan.XXXXXX)" || exit 1
net_file="$(mktemp /tmp/nokia-wifi-list.XXXXXX)" || exit 1
trap 'rm -f "$scan_file" "$net_file"' EXIT HUP INT TERM

status() {
	echo '5 GHz connection:'
	iw dev phy1-sta0 link 2>/dev/null || echo 'No client interface yet.'
	echo
	ifstatus wwan 2>/dev/null | grep -E '"up"|"address"|"nexthop"|"dns-server"' || true
}

scan_networks() {
	created=0
	if ! iw dev phy1-sta0 info >/dev/null 2>&1; then
		if iw phy phy1 interface add nokia-scan type managed 2>/dev/null; then
			ip link set nokia-scan up 2>/dev/null || true
			dev=nokia-scan
			created=1
		else
			whiptail --msgbox 'Could not create a 5 GHz scan interface.' 8 60
			return 1
		fi
	else
		dev=phy1-sta0
	fi

	whiptail --infobox 'Scanning 5 GHz networks...' 8 60
	if ! iw dev "$dev" scan >"$scan_file" 2>/dev/null; then
		iw dev "$dev" scan dump >"$scan_file" 2>/dev/null || true
	fi
	[ "$created" -eq 0 ] || iw dev nokia-scan del 2>/dev/null || true

	awk '
		function emit() {
			if (ssid != "") {
				kind = eap ? "Enterprise" : (psk ? "Password" : "Open")
				print ssid "\t" kind
			}
		}
		/^BSS / { emit(); ssid=""; eap=0; psk=0 }
		/^[[:space:]]*SSID: / {
			sub(/^[[:space:]]*SSID: /, "")
			ssid=$0
		}
		/Authentication suites:/ {
			if ($0 ~ /802\.1X/) eap=1
			if ($0 ~ /PSK|SAE/) psk=1
		}
		END { emit() }
	' "$scan_file" | sort -u >"$net_file"
	[ -s "$net_file" ] || {
		whiptail --msgbox 'No 5 GHz networks found. Try again after Wi-Fi starts.' 8 60
		return 1
	}
	return 0
}

connect_network() {
	ssid=$1
	kind=$2
	whiptail --yesno "Connect to $ssid ($kind)?" 8 70 || return 0

	if [ "$kind" = Enterprise ]; then
		if ! apk info 2>/dev/null | grep -qx wpad-mbedtls; then
			whiptail --msgbox 'Full wpad-mbedtls is required for Enterprise Wi-Fi.' 8 70
			return 1
		fi
		method="$(whiptail --title 'Enterprise authentication' --menu 'EAP method' 12 60 2 ttls 'TTLS with MSCHAPV2' peap 'PEAP with MSCHAPV2' 3>&1 1>&2 2>&3)" || return 0
		username="$(whiptail --inputbox 'Username' 9 70 3>&1 1>&2 2>&3)" || return 0
		secret="$(whiptail --passwordbox 'Password' 9 70 3>&1 1>&2 2>&3)" || return 0
		[ -n "$username" ] && [ -n "$secret" ] || {
			whiptail --msgbox 'Username and password are required.' 8 60
			return 1
		}
	elif [ "$kind" = Password ]; then
		secret="$(whiptail --passwordbox 'Wi-Fi password' 9 70 3>&1 1>&2 2>&3)" || return 0
		[ -n "$secret" ] || { whiptail --msgbox 'Password required.' 8 60; return 1; }
	fi

	uci set network.wwan=interface
	uci set network.wwan.proto=dhcp
	uci set wireless.radio1.country=IN
	uci set wireless.radio1.channel=auto
	uci set wireless.stud=wifi-iface
	uci set wireless.stud.device=radio1
	uci set wireless.stud.mode=sta
	uci set wireless.stud.network=wwan
	uci set "wireless.stud.ssid=$ssid"
	for field in key identity password eap_type auth ca_cert; do
		uci -q delete "wireless.stud.$field" 2>/dev/null || true
	done
	case "$kind" in
		Enterprise)
			uci set wireless.stud.encryption=wpa2
			uci set "wireless.stud.eap_type=$method"
			uci set wireless.stud.auth=MSCHAPV2
			uci set "wireless.stud.identity=$username"
			uci set "wireless.stud.password=$secret"
			unset method username secret
			;;
		Password)
			uci set wireless.stud.encryption=psk2
			uci set "wireless.stud.key=$secret"
			unset secret
			;;
		Open)
			uci set wireless.stud.encryption=none
			;;
	esac
	chmod 600 /etc/config/wireless 2>/dev/null || true
	whiptail --infobox 'Connecting to Wi-Fi and waiting for DHCP...' 8 70
	wifi reload
	sleep 20
	if ifstatus wwan 2>/dev/null | grep -q '"up": true'; then
		whiptail --title 'Connected' --msgbox "$(status)

Use Save in the main menu to keep this after reboot." 20 78
	else
		whiptail --title 'Connection failed' --msgbox "Still offline. Check the security type and credentials.

$(logread | grep -Ei 'wpa_supplicant.*(failed|reject|eap|connected)' | tail -8)" 20 78
	fi
}

while :; do
	choice="$(whiptail --title 'Nokia G-2425G-A Wi-Fi' --menu '5 GHz uplink' 16 72 6 \
		1 'Scan networks and connect' \
		2 'Connection status' \
		3 'Save current connection for reboot' \
		4 'Exit' 3>&1 1>&2 2>&3)" || exit 0
	case "$choice" in
		1)
			if scan_networks; then
				set --
				n=0
				while IFS="$(printf '\t')" read -r ssid kind; do
					n=$((n + 1))
					set -- "$@" "$n" "$ssid [$kind]"
				done <"$net_file"
				n="$(whiptail --title '5 GHz networks' --menu 'Select a network' 22 78 14 "$@" 3>&1 1>&2 2>&3)" || continue
				line="$(sed -n "${n}p" "$net_file")"
				if [ -n "$line" ]; then
					ssid="${line%%	*}"
					kind="${line#*	}"
					connect_network "$ssid" "$kind"
				fi
			fi
			;;
		2) whiptail --title 'Connection status' --msgbox "$(status)" 20 78 ;;
		3)
			if ifstatus wwan 2>/dev/null | grep -q '"up": true'; then
				uci commit network && uci commit wireless
				whiptail --msgbox 'Connection saved.' 8 50
			else
				whiptail --msgbox 'Connect successfully before saving.' 8 60
			fi
			;;
		4) exit 0 ;;
	esac
done
