# Xiaomi Redmi Note 8 Pro (begonia) · Nura Linux

> [!WARNING]
> These are test images and may contain bugs. Make sure you understand the procedure and the risks, and back up your data before downloading or flashing. Flashing erases the internal `userdata` partition. The authors take no responsibility for any loss caused by using these images.

[繁體中文](README.zh-TW.md)

A port of [Nura](https://nura.eco) (formerly postmarketOS) to the **Xiaomi Redmi Note 8 Pro** (codename begonia, MediaTek Helio G90T / MT6785) on mainline Linux 7.4. The prebuilt image boots to a **text console** with a touch on-screen keyboard; the Xfce desktop can be installed on top.

> [!IMPORTANT]
> **Login: `user`　Password: `00000000` (eight zeros)**
> SSH is enabled. Change the password with `passwd` right after the first login.

## Contents

- **Download and install** · [Download v0.2.1](#download-v021) · [Install and first login](#install-and-first-login) · [Full install guide](docs/INSTALL.en.md)
- **Optional packages** · [Overview](#optional-packages) · [Package guide](docs/PACKAGES.en.md)
- **Hardware** · [Summary](#hardware-support) · [Full hardware table and test results](docs/HARDWARE.en.md)
- **Build from source** · [Build the kernel and the system image](docs/BUILD.en.md) · [Package recipes (begonia/pmaports)](https://github.com/eyesblue/begonia-linux/tree/begonia/pmaports) · [Kernel source (begonia/kernel)](https://github.com/eyesblue/begonia-linux/tree/begonia/kernel) · [Recipe snapshot packages/](packages/)
- **Porting notes** (Traditional Chinese) · [Index by subsystem](docs/porting/README.md) · [Version history](docs/porting/HISTORY.md) · [Unsupported and open issues](docs/porting/NOT-SUPPORTED.md) · [AI handoff](docs/porting/AI-HANDOFF.md)
- **Maintainers** · [Release procedure](docs/RELEASE.md) · [Raw development notes docs/01–29](docs/)

## Download v0.2.1

| File | Purpose |
| --- | --- |
| [begonia-csot-boot.img](https://github.com/eyesblue/begonia-linux/releases/download/v0.2.1/begonia-csot-boot.img) | Boot image (kernel, initramfs, DTB) for the CSOT panel, flash to `boot` |
| [begonia-csot-rootfs.img](https://github.com/eyesblue/begonia-linux/releases/download/v0.2.1/begonia-csot-rootfs.img) | System image for the CSOT panel, flash to `userdata` |
| [begonia-tianma-boot.img](https://github.com/eyesblue/begonia-linux/releases/download/v0.2.1/begonia-tianma-boot.img) | Boot image for the Tianma panel (**not tested on hardware**) |
| [begonia-tianma-rootfs.img](https://github.com/eyesblue/begonia-linux/releases/download/v0.2.1/begonia-tianma-rootfs.img) | System image for the Tianma panel (**not tested on hardware**) |
| [vbmeta-disabled.img](https://github.com/eyesblue/begonia-linux/releases/download/v0.2.1/vbmeta-disabled.img) | vbmeta with verification disabled, flash to `vbmeta` |
| [SHA256SUMS](https://github.com/eyesblue/begonia-linux/releases/download/v0.2.1/SHA256SUMS) | SHA-256 checksums |

v0.2.1: kernel `linux-postmarketos-mediatek-mt6785` 7.4-r9 (Linux 7.4 final), `device-xiaomi-begonia` 7-r42, UI `buffyboard`, systemd; the begonia repository is set up untagged by the device package. Bug fixes: received Wi-Fi packets held back for many seconds, slow Wi-Fi after using the hotspot, Wi-Fi/Bluetooth recovery after a chip reset, USB dead after a Type-C chip reset, DNS after switching the hotspot quickly, dropped Bluetooth packets, and touch controller power. Older versions update with `sudo apk update && sudo apk upgrade`. [GitHub release](https://github.com/eyesblue/begonia-linux/releases/tag/v0.2.1); for the features see [v0.2.0](https://github.com/eyesblue/begonia-linux/releases/tag/v0.2.0)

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

Sound is only available to the user logged in on the phone itself; if playback over SSH or a remote desktop is silent, see [this note in the install guide](docs/INSTALL.en.md#no-sound-when-playing-from-ssh-or-a-remote-desktop).

Backup list, rescue steps and details: [install guide](docs/INSTALL.en.md).

## Optional packages

The image ships the text console only. Install these packages as needed. This project's packages (kernel, device packages, patched official packages) are in a signed repository on GitHub Pages that the device package sets up by itself (untagged, as the postmarketOS nightly repositories are). They install like official packages, and their subpackages come along automatically.

| Package | What it does | Install |
| --- | --- | --- |
| Xfce desktop: `postmarketos-ui-xfce4`, `xf86-input-libinput` | Xfce on Xorg + LightDM; the Xorg graphics setup `device-xiaomi-begonia-x11` is installed automatically. Then run `sudo systemctl set-default graphical.target` and reboot. | `sudo apk add postmarketos-ui-xfce4 xf86-input-libinput` |
| `device-xiaomi-begonia-xfce4` | Keeps Xfce touch aligned with the screen rotation; automatic rotation with the phone orientation is **off by default**, turn it on or off per user with `begonia-autorotate on`/`off`/`status` (no sudo; run `on` in an Xfce terminal on the phone, over SSH it only saves the setting for the next login). **Optional**, not installed automatically; pulls in python3 and iio-sensor-proxy (about 38 MiB). Without it the screen stays in portrait. | `sudo apk add device-xiaomi-begonia-xfce4` |
| `onboard` | On-screen keyboard for Xfce (Alpine's build; 1.4.4.6 and later include the fix for the crash on udev events). | `sudo apk add onboard` |
| `bluez` | Bluetooth pairing and management (`bluetoothctl`); the subpackages for Bluetooth networking and headphones are installed automatically. | `sudo apk add bluez` |
| `iio-sensor-proxy` | Sensor service; `monitor-sensor` shows accelerometer, light, proximity and compass readings. | `sudo apk add iio-sensor-proxy` |
| System and kernel updates | Newer kernel, device and patched packages than the image. Rewrites the boot partition; keep the phone charging and reboot afterwards. | `sudo apk update && sudo apk upgrade` |

> [!IMPORTANT]
> **On v0.1.0 images, convert the repository setup once** (v0.1.0 uses a setup tagged `@begonia`, which leaves out required subpackages when installing Xfce):
>
> ```sh
> sudo apk update && sudo apk add -u device-xiaomi-begonia@begonia && sudo begonia-upgrade
> ```

PulseAudio, NetworkManager, buffybox and `postmarketos-ui-buffyboard` are official packages patched by this project. They are versioned like postmarketOS forks, take precedence over the official packages, and are rebuilt by this project when the official ones are updated. Details of each package, the patches, the built-in packages and switching the panel version: [packages](docs/PACKAGES.en.md).

## Hardware support

| Area | Status |
| --- | --- |
| Display and input | CSOT panel, backlight, GPU (Panfrost), touch (5 fingers), power and volume keys, vibration ✅ · Tianma panel ❔ untested |
| Networking | Wi-Fi (2.4 / 5 GHz), Bluetooth (LE, A2DP), USB networking, USB Ethernet ✅ |
| USB and storage | USB OTG, USB-C docks, microSD (SDR104), UFS ✅ |
| Power | Charging (5 V), battery level, thermal protection and throttling, s2idle, power off, off-mode charging ✅ · 9 V fast charging ❌ |
| Audio | Speaker, earpiece, headset, microphones, jack detection ✅ |
| Sensors | Accelerometer, gyroscope, magnetometer, proximity, ambient light ✅ |
| Video | Hardware decoding of H.264, HEVC, VP8, VP9, MPEG-2, MPEG-4 (mpv via VA-API; Firefox and Parole still decode / convert on the CPU) ✅ |
| Not provided | Calls and mobile data, cameras, GPS, FM, fingerprint, NFC (untested) |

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
