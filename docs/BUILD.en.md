# Build the kernel and system image from source

[繁體中文](BUILD.md) · [Home](../README.md)

This page explains how to download this project's Nura (postmarketOS) package recipes and build the kernel package and a complete system image yourself. If you only want to install a ready-made image, see [INSTALL.en.md](INSTALL.en.md).

## Where the source is

| Content | Location | Description |
| --- | --- | --- |
| Package recipes (pmaports) | Branch [`begonia/pmaports`](https://github.com/eyesblue/begonia-linux/tree/begonia/pmaports) | Official Nura pmaports `main` plus this project's 12 commits (the 9th drops temp/onboard, the 10th adds the login hints and `begonia-upgrade`, the 11th and 12th change how the patched official packages are published, ending with pmaports fork versioning and an untagged repository). **Building an image needs only this branch**; the kernel patches are all inside the recipes |
| Recipe snapshot | [`packages/`](../packages/) on this branch | A copy of the package directories kept in sync with `begonia/pmaports`, for easy browsing and comparison |
| Kernel source tree | Branch [`begonia/kernel`](https://github.com/eyesblue/begonia-linux/tree/begonia/kernel) | A Linux v7.4-rc5 snapshot plus all begonia patches (one commit per patch), for reading, bisecting, or building the kernel on its own |
| Past patches | [`pmaports-patches/`](../pmaports-patches/) | Patches exported from pmaports at each revision during development, in folders by kernel series |

Packages in the recipes:

| Package | Version | Purpose |
| --- | --- | --- |
| `linux-postmarketos-mediatek-mt6785` | 7.4_rc5-r4 | Kernel (v7.4-rc5 + mt6785-mainline + begonia patches, 224 patches in total) |
| `device-xiaomi-begonia` | 7-r29 | Device package: deviceinfo, boot parameters, firmware dependencies, UCM, services, and subpackages, repository setup |
| `firmware-xiaomi-begonia` | 20260618-r1 | Wi-Fi/Bluetooth (CONNSYS) and touchscreen firmware |
| `buffybox` | 3.6.0-r2 | buffyboard on-screen keyboard (with two fixes added) |
| `postmarketos-ui-buffyboard` | 4-r2 | Text-mode UI (fixes the systemd unit) |
| `networkmanager` (systemd extra repo) | 99991.58.0-r3 | Fixes nm-initrd-generator running under POSIX sh |
| `pulseaudio` (temp/) | 999917.0-r0 | Fixes an abort at logout (Bluetooth audio module; only used with a graphical UI or Bluetooth headphones) |

The last four are patched official packages, versioned like pmaports forks (a `9999` prefix for Alpine forks, pkgrel bumps for pmaports packages). They are rebuilt with the patch reapplied when the official packages are updated (see [PACKAGES](PACKAGES.en.md#patched-official-packages)).

The reason and evidence for each change are in the [porting issue index](porting/README.md) (Chinese).

## 1. Prepare the build environment

- **ARM64 or x86_64 Linux**. This project uses an Ubuntu 24.04 ARM64 VM in UTM (4 cores, 8 GB RAM plus swap).
- `pmbootstrap` 3.12 or later (this project uses 3.12.1), installed following the [pmbootstrap installation guide](https://docs.nura.eco/pmbootstrap/main/installation.html).
- **Disk space**: at least 15 GiB free, 30 GiB or more recommended (kernel build tree plus ccache).
- **Time**: the first (cold) kernel build takes several hours on a 4-core VM (about 9 hours for the first 7.4 build); later incremental builds take about 30 to 50 minutes.

## 2. Get the recipes and initialize

```sh
git clone --single-branch --branch begonia/pmaports \
  https://github.com/eyesblue/begonia-linux.git begonia-pmaports
cd begonia-pmaports

ports=$PWD
work="$HOME/begonia-pmb-work"
config="$HOME/begonia-pmb.cfg"
pmb() { pmbootstrap -c "$config" -p "$ports" -w "$work" "$@"; }

pmb init
```

Choices for `pmb init`:

| Question | Choice |
| --- | --- |
| Channel | `edge` |
| Vendor/Device | `xiaomi`/`begonia` |
| Kernel | `csot` (CSOT panel) or `tianma` (Tianma panel) |
| User interface | `buffyboard` (text UI plus on-screen keyboard, same as the prebuilt image) |
| systemd | Yes (`systemd`) |
| Username | `user` (the password is set at `install` time) |

It is recommended to set `ssh_keys` to `False`; otherwise your computer's SSH public keys are placed in the image (`pmbootstrap config ssh_keys` can only set it to True, so edit the config file directly and set `ssh_keys = False`).

## 3. Build the packages

```sh
pmb build linux-postmarketos-mediatek-mt6785      # longest; a cold build takes several hours
pmb build device-xiaomi-begonia firmware-xiaomi-begonia
pmb build buffybox postmarketos-ui-buffyboard
pmb build networkmanager pulseaudio
```

In fact `pmb install` automatically builds missing or outdated packages (`build_pkgs_on_install = True`). Building separately makes it easier to see which package failed.

Check that the kernel configuration meets Nura's requirements:

```sh
pmb kconfig check linux-postmarketos-mediatek-mt6785
```

## 4. Produce the system image

```sh
pmb install --password 00000000
pmb export "$PWD/export"
```

The `export` directory contains:

| File | Purpose |
| --- | --- |
| `boot.img` | kernel + initramfs + DTB, flashed to the `boot` partition |
| `xiaomi-begonia.img` | System image with two subpartitions, `/boot` and `/`, flashed to `userdata` |

Generate the verification-disabled vbmeta (only needed once):

```sh
avbtool make_vbmeta_image --flags 2 --padding_size 2048 --output vbmeta-disabled.img
```

Flashing is the same as for the prebuilt image; see [INSTALL.en.md](INSTALL.en.md#5-flashing).

## 5. Release process for the prebuilt images

The steps the project follows for each release (for maintainers); see [RELEASE.md](RELEASE.md) for details:

1. Commit package changes on `begonia/pmaports` (bump pkgrel, run `pmbootstrap checksum`).
2. Build the packages and verify by installing on the real device.
3. Sync the `packages/` snapshot and `pmaports-patches/`.
4. Run `install` and `export` separately with `kernel=csot` and `kernel=tianma`.
5. Generate `SHA256SUMS`, create the GitHub Release, and upload.
6. Update the begonia package repository (GitHub Pages).
7. Update the version table on the home page and the documentation.

## 6. Build only the kernel (without pmbootstrap)

For developers who want to change drivers or bisect. The code on the `begonia/kernel` branch is identical to the recipe with its patches applied; the kernel config is `config-postmarketos-mediatek-mt6785.aarch64` in the recipe.

Requirements: clang/lld (LLVM), the Rust toolchain and bindgen (the kernel enables the Rust binder), pahole, bison, flex, OpenSSL development files, libelf.

```sh
git clone --single-branch --branch begonia/kernel \
  https://github.com/eyesblue/begonia-linux.git begonia-kernel
cd begonia-kernel
out=../begonia-kernel-out; mkdir -p "$out"
cp ../begonia-pmaports/device/testing/linux-postmarketos-mediatek-mt6785/config-postmarketos-mediatek-mt6785.aarch64 "$out/.config"
make O="$out" ARCH=arm64 LLVM=1 olddefconfig
make O="$out" ARCH=arm64 LLVM=1 -j"$(nproc)" Image.gz modules dtbs
```

Notes:

- **The Image and the modules must come from the same build.** Do not force an old version string with `KERNELRELEASE=`, or module loading fails (see [Porting issues: build](porting/BUILD-ENV.md) (Chinese)).
- The config file contains toolchain information such as `CONFIG_CC_VERSION_TEXT`; running `olddefconfig` with a different clang version changes those lines. Before committing back to the recipe, keep only the options you really intend to change.
- There are two DTBs: `mediatek/mt6785-xiaomi-begonia-csot.dtb` and `mediatek/mt6785-xiaomi-begonia-tianma.dtb`.
- For testing on the device, it is still recommended to package it as an apk and install it with `apk add`, so that `mkinitfs` generates the boot image and writes it to the boot partition.
