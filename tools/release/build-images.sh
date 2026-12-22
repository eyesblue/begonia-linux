#!/bin/sh
# Build the prebuilt images of one release on the build VM.
#
#   tools/release/build-images.sh <version> <output dir>
#
# For each panel (csot, tianma): pmbootstrap install with the release
# password, write /etc/begonia-release, check the image, export boot.img
# and the userdata image (Android sparse, for fastboot). Needs img2simg
# (android-tools) on the VM. Then write vbmeta-disabled.img and
# SHA256SUMS. The begonia repository line and key come with
# device-xiaomi-begonia (untagged, /usr/lib/apk), so the image needs no
# extra apk configuration. The check compares the installed packages with
# the APKINDEX of build-apk-repo.sh ($APKREPO, default ~/release/apk), so
# build the repository first. Uses the pmbootstrap configuration of the VM
# (device xiaomi-begonia, UI buffyboard, systemd, ssh_keys = False).
set -eu

ver=${1:?version}
out=${2:?output dir}
pmb=${PMB:-$HOME/nura/venv/bin/pmbootstrap}
work=$($pmb config work)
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
tar -xzOf "$apkrepo/aarch64/APKINDEX.tar.gz" APKINDEX > "$tmp/APKINDEX"
pkgsums "$tmp/APKINDEX" > "$tmp/repo-sums"
test -s "$tmp/repo-sums" || {
	echo "no APKINDEX in $apkrepo; run build-apk-repo.sh first" >&2; exit 1; }

test "$($pmb config ssh_keys)" = False || {
	echo "set ssh_keys = False in the pmbootstrap config first" >&2; exit 1; }

orig_kernel=$($pmb config kernel)
for panel in csot tianma; do
	$pmb config kernel "$panel"
	# Release the loop device of the previous install; otherwise mkfs on
	# /dev/installp2 fails with "No such device or address".
	$pmb shutdown
	# Start from empty chroots: pmbootstrap reuses chroot_rootfs, so the
	# kernel subpackage of the previous panel would stay installed (v0.2.0
	# rebuild, 2026-12-22: both csot and tianma ended up in each image).
	# Built packages and the apk cache are kept.
	$pmb -y zap
	# --no-sparse: the image is changed below and made sparse afterwards
	# (deviceinfo_flash_sparse would otherwise give an Android sparse
	# image that cannot be loop-mounted).
	$pmb -y install --no-sparse --password "$password"
	img="$work/chroot_native/home/pmos/rootfs/xiaomi-begonia.img"

	# Mount the root partition (p2). The image uses 4096-byte sectors
	# (deviceinfo_rootfs_image_sector_size).
	loop=$(sudo losetup -fP -b 4096 --show "$img")
	mnt=$(mktemp -d)
	sudo mount "${loop}p2" "$mnt"
	printf '%s\n' "$ver" | sudo tee "$mnt/etc/begonia-release" >/dev/null
	# Make sure the image got this release's builds (pmbootstrap takes
	# the local packages; same checksums as the repository) and the
	# repository configuration from device-xiaomi-begonia.
	pkgsums "$mnt/lib/apk/db/installed" |
		LC_ALL=C join - "$tmp/repo-sums" | awk '$2 != $3 { print $1 }' \
		> "$tmp/mismatch"
	for f in usr/lib/apk/repositories.d/90-begonia.list \
		usr/lib/apk/keys/pmos@local-6b0d38fc.rsa.pub; do
		test -s "$mnt/$f" || echo "$f" >> "$tmp/mismatch"
	done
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
