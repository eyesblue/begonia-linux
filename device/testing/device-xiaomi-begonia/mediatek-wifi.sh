#!/bin/sh
# Power the MT6785 internal Wi-Fi on or off through WMT, for the begonia
# conn/Wi-Fi vendor drivers (mt6785-mainline/linux MR !2). They do not
# autoprobe. Loading wlan_gen4m pulls in wmt_drv and mtk-vendor-btif;
# wmt_drv initialises WMT and creates /dev/wmtWifi during module init,
# and writing 1 there makes the conn MCU start Wi-Fi, after which gen4m
# registers wlan0. Used by both the OpenRC service and the systemd unit.
set -eu

case "${1:-}" in
start)
	if ! modprobe -nq wlan_gen4m; then
		echo "mediatek-wifi: no wlan_gen4m for kernel $(uname -r), skipping" >&2
		exit 0
	fi
	modprobe wlan_gen4m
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
