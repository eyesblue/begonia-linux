#!/bin/sh
# Add the signed @begonia package repository (GitHub Pages) to a begonia
# phone. Run as root on the phone, or inside a rootfs before exporting it.
#   sudo sh begonia-apk-repo.sh
set -eu

repo=https://eyesblue.github.io/begonia-linux/apk
key=pmos@local-6b0d38fc.rsa.pub
key_sha256=2eec03b57ccf2c606b2ddb077a8a1c0be135f386a1684b95d927d31722b4f30b

test "$(id -u)" -eq 0 || { echo "run as root" >&2; exit 1; }
tmp=$(mktemp)
trap 'rm -f "$tmp"' EXIT
wget -qO "$tmp" "$repo/$key"
printf '%s  %s\n' "$key_sha256" "$tmp" | sha256sum -c -
install -d -m 0755 /etc/apk/keys /etc/apk/repositories.d
install -m 0644 "$tmp" "/etc/apk/keys/$key"
# Both lines: untagged, so that apk upgrade and install_if (e.g.
# device-xiaomi-begonia-x11 with xorg-server) use this repository, as
# with the postmarketOS repositories; tagged, so that name@begonia and
# @begonia world entries keep working.
printf '%s\n@begonia %s\n' "$repo" "$repo" > /etc/apk/repositories.d/begonia.list
apk update
