#!/bin/sh
# Copy the package recipes this project maintains from the pmaports branch
# into packages/ of the main branch, keeping the pmaports directory layout.
#
#   tools/release/sync-packages.sh <git dir or repo with begonia/pmaports>
set -eu

src=${1:?git repo containing branch begonia/pmaports}
ref=${REF:-begonia/pmaports}
top=$(git rev-parse --show-toplevel)
dirs="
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
rm -rf "$top/packages"
mkdir -p "$top/packages"
# shellcheck disable=SC2086
git -C "$src" archive "$ref" $dirs | tar -x -C "$top/packages"
printf 'pmaports commit: %s\n' "$(git -C "$src" rev-parse "$ref")" > "$top/packages/SOURCE"
