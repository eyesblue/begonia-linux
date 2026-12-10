# Xiaomi Redmi Note 8 Pro (begonia) · Nura Linux

> [!WARNING]
> These are test images and may contain bugs. Make sure you understand the procedure and the risks, and back up your data before downloading or flashing. Flashing erases the internal `userdata` partition. The authors take no responsibility for any loss caused by using these images.

[繁體中文](README.zh-TW.md)

A port of [Nura](https://nura.eco) (formerly postmarketOS) to the **Xiaomi Redmi Note 8 Pro** (codename begonia, MediaTek Helio G90T / MT6785) on mainline Linux 7.4. The prebuilt image boots to a **text console** with a touch on-screen keyboard; the Xfce desktop can be installed on top.

> [!IMPORTANT]
> **Login: `user`　Password: `00000000` (eight zeros)**
> SSH is enabled. Change the password with `passwd` right after the first login.

## Contents

- **Download and install** · [Download v0.1.0](#download-v010) · [Install and first login](#install-and-first-login) · [Full install guide](docs/INSTALL.en.md)
- **Optional packages** · [Overview](#optional-packages) · [Package guide](docs/PACKAGES.en.md)
- **Hardware** · [Summary](#hardware-support) · [Full hardware table and test results](docs/HARDWARE.en.md)
- **Build from source** · [Build the kernel and the system image](docs/BUILD.en.md) · [Package recipes (begonia/pmaports)](https://github.com/eyesblue/begonia-linux/tree/begonia/pmaports) · [Kernel source (begonia/kernel)](https://github.com/eyesblue/begonia-linux/tree/begonia/kernel) · [Recipe snapshot packages/](packages/)
- **Porting notes** (Traditional Chinese) · [Index by subsystem](docs/porting/README.md) · [Version history](docs/porting/HISTORY.md) · [Unsupported and open issues](docs/porting/NOT-SUPPORTED.md) · [AI handoff](docs/porting/AI-HANDOFF.md)
- **Maintainers** · [Release procedure](docs/RELEASE.md) · [Raw development notes docs/01–29](docs/)

## Download v0.1.0

| File | Purpose |
| --- | --- |
| [begonia-csot-boot.img](https://github.com/eyesblue/begonia-linux/releases/download/v0.1.0/begonia-csot-boot.img) | Boot image (kernel, initramfs, DTB) for the CSOT panel, flash to `boot` |
| [begonia-csot-rootfs.img](https://github.com/eyesblue/begonia-linux/releases/download/v0.1.0/begonia-csot-rootfs.img) | System image for the CSOT panel, flash to `userdata` |
| [begonia-tianma-boot.img](https://github.com/eyesblue/begonia-linux/releases/download/v0.1.0/begonia-tianma-boot.img) | Boot image for the Tianma panel (**not tested on hardware**) |
| [begonia-tianma-rootfs.img](https://github.com/eyesblue/begonia-linux/releases/download/v0.1.0/begonia-tianma-rootfs.img) | System image for the Tianma panel (**not tested on hardware**) |
| [vbmeta-disabled.img](https://github.com/eyesblue/begonia-linux/releases/download/v0.1.0/vbmeta-disabled.img) | vbmeta with verification disabled, flash to `vbmeta` |
| [SHA256SUMS](https://github.com/eyesblue/begonia-linux/releases/download/v0.1.0/SHA256SUMS) | SHA-256 checksums |

v0.1.0: kernel `linux-postmarketos-mediatek-mt6785` 7.4_rc5-r4, `device-xiaomi-begonia` 7-r26, UI `buffyboard`, systemd. [Release page](https://github.com/eyesblue/begonia-linux/releases/tag/v0.1.0)

## Install and first login

You need a Redmi Note 8 Pro with an **unlocked bootloader**, a USB data cable and `fastboot` on your computer. Installing erases all data in `userdata`; back up first, including the calibration partitions (`nvram`, `nvdata`, `persist`, …).

```sh
sha256sum -c SHA256SUMS
fastboot flash vbmeta vbmeta-disabled.img
fastboot flash boot begonia-csot-boot.img
fastboot erase userdata
fastboot flash userdata begonia-csot-rootfs.img
fastboot reboot
```

- Enter fastboot: power off, then hold **Power + Volume down**.
- Try the CSOT images first; if the screen stays black after boot, flash the Tianma images.
- The bootloader **cannot `fastboot boot`**; always use `fastboot flash boot`.

Log in as **`user`** with password **`00000000`**, on the phone with the on-screen keyboard, or over USB with `ssh user@172.16.42.1`. Wi-Fi: `nmcli device wifi connect "<SSID>" --ask`.

Backup list, rescue steps and details: [install guide](docs/INSTALL.en.md).

## Optional packages

The image ships the text console only. Packages marked `@begonia` come from this project's signed repository on GitHub Pages (preconfigured in the image; otherwise see [setup](docs/PACKAGES.en.md#2-set-up-the-begonia-repository)); the others come from the Nura / Alpine repositories.

> [!IMPORTANT]
> **To use X11 (the Xfce desktop), install these optional `@begonia` packages with it, otherwise it does not work** (Xorg does not start, the screen stays blank and the power key seems to do nothing):
>
> ```sh
> sudo apk add postmarketos-ui-xfce4 xf86-input-libinput device-xiaomi-begonia-x11@begonia pulseaudio-utils-x11
> ```
>
> - `device-xiaomi-begonia-x11@begonia`: graphics device setup for Xorg, **required**.
> - `pulseaudio-utils-x11`: sound integration for the X session.
> - Images after v0.1.0 already include these two; keeping them in the command does no harm.
>
> **Then install the PulseAudio patch** (the Bluetooth audio module; with the official one PulseAudio aborts at logout). Install it for Bluetooth headphones as well:
>
> ```sh
> wget https://eyesblue.github.io/begonia-linux/apk/patches/aarch64/pulseaudio-bluez-17.0-r12.apk
> sudo apk add ./pulseaudio-bluez-17.0-r12.apk && sudo apk add pulseaudio-bluez
> rm pulseaudio-bluez-17.0-r12.apk
> ```
>
> The patch is not in any repository and does not block official updates: once the official version is higher than this project's, `apk upgrade` switches to the official package. If the official package misbehaves, you can go back to this project's build and stay on it; see [Patched official packages](docs/PACKAGES.en.md#patched-official-packages).
>
> **To make the Xfce screen rotate with the phone**, also install the auto-rotation package (it pulls in python3 and iio-sensor-proxy, about 38 MiB):
>
> ```sh
> sudo apk add device-xiaomi-begonia-xfce4@begonia
> ```
>
> This project's repository is tagged `@begonia`, and apk does not pull in its subpackages automatically; name them with `@begonia` as above. Bluetooth: `sudo apk add bluez networkmanager-bluetooth`, plus the PulseAudio patch above for headphones.

| Package | What it does | Install |
| --- | --- | --- |
| Xfce desktop: `postmarketos-ui-xfce4`, `xf86-input-libinput` + the two packages above | Xfce on Xorg + LightDM. Without `device-xiaomi-begonia-x11@begonia` Xorg does not start. Then run `sudo systemctl set-default graphical.target` and reboot. | `sudo apk add postmarketos-ui-xfce4 xf86-input-libinput device-xiaomi-begonia-x11@begonia pulseaudio-utils-x11` |
| `device-xiaomi-begonia-xfce4@begonia` | Rotates the Xfce display and touch with the phone orientation (no rotation lock). Without it the screen stays in portrait. | `sudo apk add device-xiaomi-begonia-xfce4@begonia` |
| `onboard` | On-screen keyboard for Xfce (Alpine's build; 1.4.4.6 and later include the fix for the crash on udev events). | `sudo apk add onboard` |
| PulseAudio patch `pulseaudio-bluez` 17.0-r12 | Fixes the abort at logout of the official build (Bluetooth audio module). Install it with Xfce or for Bluetooth headphones. | See the commands in the note above |
| `bluez`, `networkmanager-bluetooth` | Bluetooth pairing and management (`bluetoothctl`), Bluetooth networking; for headphones also install the PulseAudio patch above. | `sudo apk add bluez networkmanager-bluetooth` |
| `iio-sensor-proxy` | Sensor service; `monitor-sensor` shows accelerometer, light, proximity and compass readings. | `sudo apk add iio-sensor-proxy` |
| System and kernel updates | Newer kernel and device packages than the image. Rewrites the boot partition; keep the phone charging and reboot afterwards. Replaces the PulseAudio 17.0-r99 build of v0.1.0 with the official packages (the Bluetooth module with the patch). On v0.1.0 run `sudo apk update && sudo apk add device-xiaomi-begonia@begonia` once first. | `sudo begonia-upgrade` |

## Hardware support

| Area | Status |
| --- | --- |
| Display and input | CSOT panel, backlight, GPU (Panfrost), touch (5 fingers), power and volume keys, vibration ✅ · Tianma panel ❔ untested |
| Networking | Wi-Fi (2.4 / 5 GHz), Bluetooth (LE, A2DP), USB networking, USB Ethernet ✅ |
| USB and storage | USB OTG, USB-C docks, microSD (SDR104), UFS ✅ |
| Power | Charging (5 V), battery level, thermal protection and throttling, s2idle, power off, off-mode charging ✅ · 9 V fast charging ❌ |
| Audio | Speaker, earpiece, headset, microphones, jack detection ✅ |
| Sensors | Accelerometer, gyroscope, magnetometer, proximity, ambient light ✅ |
| Not provided | Calls and mobile data, cameras, GPS, FM, fingerprint, NFC (untested), hardware video decoding |

## Build from source

```sh
git clone --single-branch --branch begonia/pmaports https://github.com/eyesblue/begonia-linux.git begonia-pmaports
cd begonia-pmaports
pmbootstrap -p "$PWD" init          # edge / xiaomi / begonia / csot / buffyboard / systemd
pmbootstrap -p "$PWD" install --password 00000000
pmbootstrap -p "$PWD" export ./export
```

Details, including a kernel-only build: [build guide](docs/BUILD.en.md).

## Porting notes

Every problem met during the port, with cause, fix and verification, is written up by subsystem in [docs/porting/](docs/porting/README.md) (Traditional Chinese). Anyone (or any AI) continuing the port should start with the [AI handoff](docs/porting/AI-HANDOFF.md).

## Credits

Built on mainline Linux, [mt6785-mainline](https://github.com/kalpakprod/mt6785-linux) and Dinolek's postmarketOS port (pmaports MR !8852). The stock begonia kernel source was used only as a hardware reference.
