#!/bin/sh
# Collect the packages this project maintains from the local pmbootstrap
# repositories and write a signed APKINDEX, for the begonia repository on
# GitHub Pages (branch apk-pages, directory apk/). The phones use it
# untagged: device-xiaomi-begonia installs the repository line and key
# (/usr/lib/apk/repositories.d, /usr/lib/apk/keys) like
# postmarketos-repo-nightly. Forks of official packages are in the same
# index with pmaports versioning (9999 pkgver prefix for Alpine forks,
# pkgrel bumps for pmaports packages) and must be rebuilt on top of
# official updates.
#
#   tools/release/build-apk-repo.sh <pmaports dir> <output dir>
#
# Only the versions that the pmaports branch currently builds are taken.
set -eu

ports=${1:?pmaports dir}
out=${2:?output dir}
pmb=${PMB:-$HOME/nura/venv/bin/pmbootstrap}
work=$($pmb config work)
key=pmos@local-6b0d38fc.rsa
arch=aarch64

pkgdirs="
device/testing/linux-postmarketos-mediatek-mt6785
device/testing/device-xiaomi-begonia
device/testing/firmware-xiaomi-begonia
main/buffybox
main/postmarketos-ui-buffyboard
extra-repos/systemd/networkmanager
temp/pulseaudio
temp/mesa
temp/libva-v4l2_request
temp/xf86-input-libinput
temp/xf86-video-fbdev
"

stage="$work/chroot_native/home/pmos/apkrepo"
sudo rm -rf "$stage"
sudo install -d -o 12345 -g 12345 "$stage/$arch"

for d in $pkgdirs; do
	# pkgver/pkgrel as abuild computes them (pkgver may use variables;
	# APKBUILDs may use bash syntax, so source them with bash).
	# CARCH: mesa adds subpackages (e.g. mesa-rusticl) per architecture.
	v=$(cd "$ports/$d" && CARCH=$arch bash -c '. ./APKBUILD; echo "$pkgver-r$pkgrel"')
	names=$(cd "$ports/$d" && CARCH=$arch bash -c '. ./APKBUILD; echo $pkgname; for s in $subpackages; do echo "${s%%:*}"; done')
	for n in $names; do
		n=$(eval echo "$n")
		f=$(ls "$work"/packages/*/"$arch/$n-$v.apk" 2>/dev/null | head -n1)
		if [ -z "$f" ]; then echo "missing: $n-$v" >&2; continue; fi
		sudo cp "$f" "$stage/$arch/"
	done
done

$pmb chroot --add abuild --user -- sh -ec "cd /home/pmos/apkrepo/$arch &&
	apk index --allow-untrusted --rewrite-arch $arch -o APKINDEX.tar.gz *.apk &&
	abuild-sign -k /home/pmos/.abuild/$key APKINDEX.tar.gz"

mkdir -p "$out"
rm -rf "$out/$arch"
cp -r "$stage/$arch" "$out/"
cp "$work/config_abuild/$key.pub" "$out/"
ls -la "$out/$arch"
