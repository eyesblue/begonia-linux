#!/bin/sh
# Power the MT6785 internal Wi-Fi on or off through WMT, for the begonia
# conn/Wi-Fi vendor drivers (mt6785-mainline/linux MR !2). They do not
# autoprobe. Loading wlan_gen4m pulls in wmt_drv and mtk-vendor-btif;
# wmt_drv initialises WMT and creates /dev/wmtWifi during module init,
# and writing 1 there makes the conn MCU start Wi-Fi, after which gen4m
# registers wlan0. Used by both the OpenRC service and the systemd unit.
set -eu

# Hand gen4m the per-device Wi-Fi NVRAM record (TX power and other RF
# settings) before Wi-Fi starts, as Android's wlan_assistant does: the
# nvdata file APCFG/APRDEB/WIFI without its 2-byte trailer, after the tag
# "WR-BUF:NVRAM", in a single write() (dd with one block of the whole
# size; a shell redirection may split it). nvdata is only mounted
# read-only, with noload so that ext4 does not replay its journal.
# Without the record Wi-Fi still starts, on the firmware defaults.
send_nvram() {
	part=/dev/disk/by-partlabel/nvdata
	[ -e "$part" ] || return 0
	mnt=$(mktemp -d)
	if mount -t ext4 -o ro,noload,nodev,nosuid,noexec "$part" "$mnt"; then
		rec=$mnt/APCFG/APRDEB/WIFI
		size=$(stat -c %s "$rec" 2>/dev/null || echo 0)
		if [ "$size" -gt 2 ]; then
			buf=$(mktemp)
			{ printf 'WR-BUF:NVRAM'; head -c $((size - 2)) "$rec"; } >"$buf"
			dd if="$buf" of=/dev/wmtWifi bs="$(stat -c %s "$buf")" \
				count=1 2>/dev/null ||
				echo "mediatek-wifi: NVRAM not accepted" >&2
			rm -f "$buf"
		else
			echo "mediatek-wifi: no NVRAM record in nvdata" >&2
		fi
		umount "$mnt"
	fi
	rmdir "$mnt"
}

case "${1:-}" in
start)
	if ! modprobe -nq wlan_gen4m; then
		echo "mediatek-wifi: no wlan_gen4m for kernel $(uname -r), skipping" >&2
		exit 0
	fi
	modprobe wlan_gen4m
	send_nvram || true
	printf 1 > /dev/wmtWifi
	;;
stop)
	if [ -e /dev/wmtWifi ]; then
		printf 0 > /dev/wmtWifi
	fi
	;;
*)
	echo "usage: $0 start|stop" >&2
	exit 2
	;;
esac
