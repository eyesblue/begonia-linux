#!/bin/sh
# Build the prebuilt images of one release on the build VM.
#
#   tools/release/build-images.sh <version> <output dir>
#
# For each panel (csot, tianma): pmbootstrap install with the release
# password, add the @begonia repository and its public key to the rootfs,
# export boot.img and the userdata image. Then write vbmeta-disabled.img
# and SHA256SUMS. Uses the pmbootstrap configuration of the VM (device
# xiaomi-begonia, UI buffyboard, systemd, ssh_keys = False).
set -eu

ver=${1:?version}
out=${2:?output dir}
pmb=${PMB:-$HOME/nura/venv/bin/pmbootstrap}
work=$($pmb config work)
key=pmos@local-6b0d38fc.rsa.pub
repo=https://eyesblue.github.io/begonia-linux/apk
password=00000000
mkdir -p "$out"

test "$($pmb config ssh_keys)" = False || {
	echo "set ssh_keys = False in the pmbootstrap config first" >&2; exit 1; }

orig_kernel=$($pmb config kernel)
for panel in csot tianma; do
	$pmb config kernel "$panel"
	$pmb -y install --password "$password"
	img="$work/chroot_native/home/pmos/rootfs/xiaomi-begonia.img"

	# Add the @begonia repository to the root partition (p2).
	loop=$(sudo losetup -fP --show "$img")
	mnt=$(mktemp -d)
	sudo mount "${loop}p2" "$mnt"
	sudo install -d -m 0755 "$mnt/etc/apk/keys" "$mnt/etc/apk/repositories.d"
	sudo install -m 0644 "$work/config_abuild/$key" "$mnt/etc/apk/keys/$key"
	printf '@begonia %s\n' "$repo" | sudo tee "$mnt/etc/apk/repositories.d/begonia.list" >/dev/null
	printf '%s\n' "$ver" | sudo tee "$mnt/etc/begonia-release" >/dev/null
	sudo umount "$mnt"; rmdir "$mnt"
	sudo losetup -d "$loop"

	exp=$(mktemp -d)
	$pmb export --no-install "$exp"
	cp -L "$exp/boot.img" "$out/begonia-$panel-boot.img"
	cp -L "$exp/xiaomi-begonia.img" "$out/begonia-$panel-rootfs.img"
	rm -rf "$exp"
done
$pmb config kernel "$orig_kernel"

$pmb chroot --add avbtool -- avbtool make_vbmeta_image --flags 2 \
	--padding_size 2048 --output /home/pmos/vbmeta-disabled.img
cp "$work/chroot_native/home/pmos/vbmeta-disabled.img" "$out/"

cd "$out"
sha256sum begonia-*-boot.img begonia-*-rootfs.img vbmeta-disabled.img > SHA256SUMS
cat SHA256SUMS
