#!/bin/sh
# Build the prebuilt images of one release on the build VM.
#
#   tools/release/build-images.sh <version> <output dir>
#
# For each panel (csot, tianma): pmbootstrap install with the release
# password and the X11 subpackages (see below), add the @begonia repository and its public key to the rootfs,
# export boot.img and the userdata image (Android sparse, for fastboot).
# Needs img2simg (android-tools) on the VM. Then write vbmeta-disabled.img
# and SHA256SUMS. World entries of the packages this port maintains are
# written as name@begonia (see below). The package lists come from the
# output of build-apk-repo.sh ($APKREPO, default ~/release/apk: the
# APKINDEX and patches/aarch64/PACKAGES), so build the repository first.
# Uses the pmbootstrap configuration of the VM (device xiaomi-begonia,
# UI buffyboard, systemd, ssh_keys = False).
set -eu

ver=${1:?version}
out=${2:?output dir}
pmb=${PMB:-$HOME/nura/venv/bin/pmbootstrap}
work=$($pmb config work)
key=pmos@local-6b0d38fc.rsa.pub
repo=https://eyesblue.github.io/begonia-linux/apk
password=00000000
apkrepo=${APKREPO:-$HOME/release/apk}
mkdir -p "$out"

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
# name and checksum of each package of an APKINDEX or installed database
pkgsums() {
	awk 'BEGIN { RS = "" } {
		c = p = ""; n = split($0, l, "\n")
		for (i = 1; i <= n; i++) {
			if (l[i] ~ /^C:/) c = substr(l[i], 3)
			if (l[i] ~ /^P:/) p = substr(l[i], 3)
		}
		if (p != "") print p, c }' "$@" | LC_ALL=C sort
}
# name and version of each package of an installed database
pkgvers() {
	awk 'BEGIN { RS = "" } {
		v = p = ""; n = split($0, l, "\n")
		for (i = 1; i <= n; i++) {
			if (l[i] ~ /^V:/) v = substr(l[i], 3)
			if (l[i] ~ /^P:/) p = substr(l[i], 3)
		}
		if (p != "") print p, v }' "$@" | LC_ALL=C sort
}
tar -xzOf "$apkrepo/aarch64/APKINDEX.tar.gz" APKINDEX > "$tmp/APKINDEX"
pkgsums "$tmp/APKINDEX" > "$tmp/repo-sums"
# The @begonia repository has only the packages this port maintains
# (device, kernel, firmware). Patched builds of official packages
# (PulseAudio, NetworkManager, buffybox) are in no repository index; in
# the image they are installed packages that no repository has, kept while
# newer than the official ones (docs/30). Their world entries stay
# untagged.
sed -n 's/^P://p' "$tmp/APKINDEX" | sort -u > "$tmp/begonia"
test -s "$tmp/begonia" || {
	echo "no APKINDEX in $apkrepo; run build-apk-repo.sh first" >&2; exit 1; }
LC_ALL=C sort "$apkrepo/patches/aarch64/PACKAGES" > "$tmp/patches"

test "$($pmb config ssh_keys)" = False || {
	echo "set ssh_keys = False in the pmbootstrap config first" >&2; exit 1; }

orig_kernel=$($pmb config kernel)
for panel in csot tianma; do
	$pmb config kernel "$panel"
	# Release the loop device of the previous install; otherwise mkfs on
	# /dev/installp2 fails with "No such device or address".
	$pmb shutdown
	# --no-sparse: the image is changed below and made sparse afterwards
	# (deviceinfo_flash_sparse would otherwise give an Android sparse
	# image that cannot be loop-mounted).
	# Preinstall the two X11 subpackages that have no effect without Xorg
	# (two xorg.conf.d files; pax11publish and start-pulseaudio-x11).
	# Xorg would not pull them in later: the @begonia repository is
	# tagged, and the official pulseaudio-utils-x11 needs the official
	# pulseaudio-utils version (install_if). device-xiaomi-begonia-xfce4
	# (auto-rotation, pulls python3 and iio-sensor-proxy) stays optional;
	# pulseaudio-bluez pulls gst-plugins-base (X11, GL, cairo, pango) and
	# is installed by hand with Xfce or for Bluetooth headphones (README).
	$pmb -y install --no-sparse --password "$password" \
		--add device-xiaomi-begonia-x11,pulseaudio-utils-x11
	img="$work/chroot_native/home/pmos/rootfs/xiaomi-begonia.img"

	# Add the @begonia repository to the root partition (p2). The image
	# uses 4096-byte sectors (deviceinfo_rootfs_image_sector_size).
	loop=$(sudo losetup -fP -b 4096 --show "$img")
	mnt=$(mktemp -d)
	sudo mount "${loop}p2" "$mnt"
	sudo install -d -m 0755 "$mnt/etc/apk/keys" "$mnt/etc/apk/repositories.d"
	sudo install -m 0644 "$work/config_abuild/$key" "$mnt/etc/apk/keys/$key"
	printf '@begonia %s\n' "$repo" | sudo tee "$mnt/etc/apk/repositories.d/begonia.list" >/dev/null
	printf '%s\n' "$ver" | sudo tee "$mnt/etc/begonia-release" >/dev/null
	# apk takes a tagged repository only for world entries with the tag,
	# and dependencies do not inherit it. Write every installed package
	# this port maintains as name@begonia (as begonia-upgrade does), so
	# that "apk upgrade" updates them.
	sed -n 's/^P://p' "$mnt/lib/apk/db/installed" > "$tmp/installed"
	awk 'FILENAME == ARGV[1] { b[$0] = 1; next }
		FILENAME == ARGV[2] { if ($0 in b) i[$0] = 1; next }
		($0 in b) { w[$0 "@begonia"] = 1; delete i[$0]; next }
		{ w[$0] = 1 }
		END { for (p in i) w[p "@begonia"] = 1; for (x in w) print x }' \
		"$tmp/begonia" "$tmp/installed" "$mnt/etc/apk/world" |
		LC_ALL=C sort > "$tmp/world"
	sudo install -m 0644 "$tmp/world" "$mnt/etc/apk/world"
	# Make sure the image got this release's builds: the packages of the
	# @begonia repository by checksum, the patched packages by version.
	pkgsums "$mnt/lib/apk/db/installed" |
		LC_ALL=C join - "$tmp/repo-sums" | awk '$2 != $3 { print $1 }' \
		> "$tmp/mismatch"
	pkgvers "$mnt/lib/apk/db/installed" |
		LC_ALL=C join - "$tmp/patches" | awk '$2 != $3 { print $1 }' \
		>> "$tmp/mismatch"
	if [ -s "$tmp/mismatch" ]; then
		echo "not this release's build in the image:" $(cat "$tmp/mismatch") >&2
		sudo umount "$mnt"; sudo losetup -d "$loop"; exit 1
	fi
	sudo umount "$mnt"; rmdir "$mnt"
	# The mount above makes the last mount time newer than the last check
	# time. The initramfs only runs "e2fsck -p" (skipped on a clean fs),
	# and resize2fs then refuses to grow the root filesystem on first boot
	# ("Please run 'e2fsck -f' first"). A full check resets the time.
	sudo e2fsck -fy "${loop}p2"
	# The phone RTC is often behind; if the boot-time e2fsck runs a full
	# check, it stores that older time as the last check time. Clear the
	# last mount time (as after mkfs) so that resize2fs works regardless
	# of the clock.
	sudo debugfs -w -R "ssv mtime 0" "${loop}p2"
	sudo losetup -d "$loop"

	exp=$(mktemp -d)
	$pmb export --no-install "$exp"
	cp -L "$exp/boot.img" "$out/begonia-$panel-boot.img"
	rm -rf "$exp"
	# Sparse image for fastboot (the LK download buffer is smaller than
	# the raw image).
	img2simg "$img" "$out/begonia-$panel-rootfs.img"
done
$pmb config kernel "$orig_kernel"

$pmb chroot --add android-tools-avbtool -- avbtool make_vbmeta_image --flags 2 \
	--padding_size 2048 --output /home/pmos/vbmeta-disabled.img
cp "$work/chroot_native/home/pmos/vbmeta-disabled.img" "$out/"

cd "$out"
sha256sum begonia-*-boot.img begonia-*-rootfs.img vbmeta-disabled.img > SHA256SUMS
cat SHA256SUMS
