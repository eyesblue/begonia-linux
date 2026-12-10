#!/bin/sh
# Collect the packages of this project from the local pmbootstrap
# repositories, for GitHub Pages (branch apk-pages, directory apk/):
# - <out>/aarch64/: packages this port maintains (device, kernel, firmware)
#   with a signed APKINDEX: the @begonia repository.
# - <out>/patches/aarch64/: patched builds of official packages as
#   standalone signed .apk files, with PACKAGES (name version) and
#   SHA256SUMS, but no APKINDEX. They must stay out of every repository
#   index: apk keeps an installed package that no repository has while it
#   is newer than the official one, and takes the official package once
#   that reaches its version; a copy in the tagged repository would be
#   replaced by the official build at once (docs/30).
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

owndirs="
device/testing/linux-postmarketos-mediatek-mt6785
device/testing/device-xiaomi-begonia
device/testing/firmware-xiaomi-begonia
"
patchdirs="
main/buffybox
main/postmarketos-ui-buffyboard
extra-repos/systemd/networkmanager
temp/pulseaudio
"

stage="$work/chroot_native/home/pmos/apkrepo"
sudo rm -rf "$stage"
sudo install -d -o 12345 -g 12345 "$stage/$arch" "$stage/patches/$arch"

# collect <dest> <pkgdir>...: copy the built packages of the current
# versions; list "name version" on stdout.
collect() {
	dest=$1; shift
	for d in "$@"; do
		# pkgver/pkgrel as abuild computes them (pkgver may use variables;
		# APKBUILDs may use bash syntax, so source them with bash).
		v=$(cd "$ports/$d" && bash -c '. ./APKBUILD; echo "$pkgver-r$pkgrel"')
		names=$(cd "$ports/$d" && bash -c '. ./APKBUILD; echo $pkgname; for s in $subpackages; do echo "${s%%:*}"; done')
		for n in $names; do
			n=$(eval echo "$n")
			f=$(ls "$work"/packages/*/"$arch/$n-$v.apk" 2>/dev/null | head -n1)
			if [ -z "$f" ]; then echo "missing: $n-$v" >&2; continue; fi
			sudo cp "$f" "$dest/"
			echo "$n $v"
		done
	done
}
# shellcheck disable=SC2086
collect "$stage/$arch" $owndirs >/dev/null
list=$(mktemp)
# shellcheck disable=SC2086
collect "$stage/patches/$arch" $patchdirs | LC_ALL=C sort > "$list"

$pmb chroot --add abuild --user -- sh -ec "cd /home/pmos/apkrepo/$arch &&
	apk index --allow-untrusted --rewrite-arch $arch -o APKINDEX.tar.gz *.apk &&
	abuild-sign -k /home/pmos/.abuild/$key APKINDEX.tar.gz"

mkdir -p "$out"
rm -rf "$out/$arch" "$out/patches"
cp -r "$stage/$arch" "$out/"
mkdir -p "$out/patches"
cp -r "$stage/patches/$arch" "$out/patches/"
mv "$list" "$out/patches/$arch/PACKAGES"
(cd "$out/patches/$arch" && sha256sum ./*.apk | sed 's| \./| |' > SHA256SUMS)
cp "$work/config_abuild/$key.pub" "$out/"
ls -la "$out/$arch" "$out/patches/$arch"
