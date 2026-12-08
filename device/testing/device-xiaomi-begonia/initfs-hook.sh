#!/bin/sh
# Power-off charging for the Redmi Note 8 Pro (begonia).
#
# With the PMIC power hold released on poweroff, plugging in a charger
# powers the phone on again. LK then boots the kernel with boot_mode 8
# (KERNEL_POWER_OFF_CHARGING_BOOT) or 9 (LOW_POWER_OFF_CHARGING_BOOT) in
# the ATAG_BOOT tag it copies to /chosen/atag,boot. Android handles this
# in user space (kpoc charger); postmarketOS has no equivalent since
# charging-sdl was removed (pmaports!3872, issue #1224), so do the
# minimum here, before the root filesystem is mounted:
#   - show the battery level on the splash, then turn the backlight off
#   - short press of the power key: show the level again
#   - hold the power key for 2 s: continue the normal boot
#   - charger unplugged for 3 s: power off
# If the charger state cannot be read, boot normally instead of powering
# off, so a missing driver cannot turn into a poweroff/power-on loop.

LOG="begonia-charging:"
TICK=0.25		# seconds per loop
HOLD_TICKS=8		# power key held this long continues booting
SCREEN_TICKS=40		# screen stays on this long after a key press
UNPLUG_TICKS=12		# charger absent this long powers off

log() {
	echo "<6>$LOG $1" > /dev/kmsg
}

# ATAG_BOOT: size, tag 0x41000802, boot_mode, boot_type (u32 each)
mode="$(od -An -tu4 -j8 -N4 /proc/device-tree/chosen/atag,boot 2>/dev/null | tr -d ' ')"
case "$mode" in
	8|9) ;;
	*) exit 0 ;;
esac

# 1: a charger is online, 0: none online, empty: no charger driver
charger_online() {
	_found=""
	for _psy in /sys/class/power_supply/*; do
		case "$(cat "$_psy/type" 2>/dev/null)" in
			USB|Mains) ;;
			*) continue ;;
		esac
		_found=0
		if [ "$(cat "$_psy/online" 2>/dev/null)" = "1" ]; then
			echo 1
			return
		fi
	done
	echo "$_found"
}

capacity() {
	for _psy in /sys/class/power_supply/*; do
		[ "$(cat "$_psy/type" 2>/dev/null)" = "Battery" ] || continue
		cat "$_psy/capacity" 2>/dev/null && return
	done
}

screen() {
	# $1: 0 on, 4 off (FB_BLANK_UNBLANK / FB_BLANK_POWERDOWN). Only the
	# backlight: blanking fb0 makes fbcon redraw the console over the
	# splash when it is unblanked.
	for _bl in /sys/class/backlight/*; do
		echo "$1" > "$_bl/bl_power" 2>/dev/null
	done
}

message() {
	plymouth display-message --text "$(printf '%b' "$1")" 2>/dev/null
}

show_level() {
	_cap="$(capacity)"
	message "Charging${_cap:+ $_cap%}\nHold the power key to start"
}

# The charger driver is probed by udev before the hooks run; give it a
# few seconds more, and boot normally if it never shows up.
state=""
for _ in $(seq 1 20); do
	state="$(charger_online)"
	[ -n "$state" ] && break
	sleep 0.5
done
if [ -z "$state" ]; then
	log "boot_mode $mode, no charger power supply, booting normally"
	exit 0
fi

log "boot_mode $mode, charger online $state, battery $(capacity)%"

# postmarketos-bootsplash makes the power key an Escape key for
# plymouth (XkbExtraEscButton), which toggles between the splash and the
# boot log. While charging the power key only wakes the screen, so run
# plymouth with XKB_KEY_VoidSymbol instead (plymouthd.conf is read
# before plymouthd.defaults and the first value set wins), and restore
# the normal configuration before continuing the boot.
PLY_CONF=/etc/plymouth/plymouthd.conf
PLY_SAVED=/tmp/begonia-plymouthd.conf

restart_plymouth() {
	command -v plymouthd > /dev/null || return
	plymouth quit 2>/dev/null
	for _ in $(seq 1 20); do
		plymouth --ping 2>/dev/null || break
		sleep 0.1
	done
	plymouthd --mode=boot --attach-to-session
	plymouth show-splash
}

if command -v plymouthd > /dev/null; then
	mkdir -p /etc/plymouth
	if [ -e "$PLY_CONF" ]; then
		cp "$PLY_CONF" "$PLY_SAVED"
	fi
	printf "[Daemon]\nXkbExtraEscButton=0xffffff\n" >> "$PLY_CONF"
	restart_plymouth
fi

continue_boot() {
	if [ -e "$PLY_SAVED" ]; then
		mv "$PLY_SAVED" "$PLY_CONF"
	else
		rm -f "$PLY_CONF"
	fi
	# Wait for the power key to be released, so the restarted plymouth
	# does not take the held key as Escape
	for _ in $(seq 1 50); do
		iskey KEY_POWER || break
		sleep 0.1
	done
	restart_plymouth
	message "Loading"
}

show_level

held=0
lit=$SCREEN_TICKS
absent=0
tick=0
while :; do
	if iskey KEY_POWER; then
		held=$((held + 1))
		if [ "$lit" -eq 0 ]; then
			screen 0
			show_level
		fi
		lit=$SCREEN_TICKS
		if [ "$held" -ge "$HOLD_TICKS" ]; then
			screen 0
			message "Starting"
			log "power key held, booting, battery $(capacity)%"
			continue_boot
			exit 0
		fi
	else
		held=0
	fi

	tick=$((tick + 1))
	if [ $((tick % 4)) -eq 0 ]; then
		if [ "$(charger_online)" = "0" ]; then
			absent=$((absent + 4))
		else
			absent=0
		fi
		if [ "$absent" -ge "$UNPLUG_TICKS" ]; then
			screen 0
			message "Charger removed, powering off"
			log "charger removed, powering off, battery $(capacity)%"
			sleep 1
			poweroff -f
		fi
		[ "$lit" -gt 0 ] && [ $((tick % 40)) -eq 0 ] && show_level
	fi

	if [ "$lit" -gt 0 ]; then
		lit=$((lit - 1))
		[ "$lit" -eq 0 ] && screen 4
	fi

	sleep "$TICK"
done
