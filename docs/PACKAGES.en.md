# Package reference and optional packages

[繁體中文](PACKAGES.md) · [Home](../README.md)

The prebuilt image provides only a **text console (Console)**: after boot you get a Linux text interface with the buffyboard on-screen keyboard, which you can type on by touch. This page explains:

1. [Which project packages are built into the image](#1-project-packages-built-into-the-image)
2. [How to set up the `@begonia` repository](#2-set-up-the-begonia-repository) (needed for installing optional packages and for later updates)
3. [Optional packages](#3-optional-packages), including the Xfce desktop

## 1. Project packages built into the image

| Package | Purpose |
| --- | --- |
| `linux-postmarketos-mediatek-mt6785` | Kernel: Linux v7.4-rc5 plus the mt6785-mainline SoC support and this project's begonia patches (Wi-Fi, Bluetooth, charging, audio, sensors, display power management, and more). |
| `device-xiaomi-begonia` | Main device package: boot image parameters (`deviceinfo`), kernel parameters, Wi-Fi startup service, ALSA UCM audio configuration, USB power-saving rules, sensor rules, hardware watchdog, automatic reboot on oops, and the `reboot-bootloader` command. |
| `device-xiaomi-begonia-kernel-csot` / `-kernel-tianma` | The DTB for the selected panel. Choose one of the two; the image comes with one preinstalled according to its panel version. |
| `device-xiaomi-begonia-buffyboard` | Power button handling for the console: short press turns the screen off/on, a 4-second long press powers off. Installed automatically when `postmarketos-ui-buffyboard` is installed. |
| `firmware-xiaomi-begonia-connectivity` | Wi-Fi/Bluetooth chip (CONNSYS) firmware. |
| `firmware-xiaomi-begonia-touchscreen` | Touch IC (Novatek NT36672A) firmware. |
| `buffyboard` (buffybox 3.6.0-r2) | On-screen keyboard, with two fixes added: the getty drop-in uses `pkill` to send signals; while the screen is off only a touch wakes it, so typing does not wake it by mistake. |
| `postmarketos-ui-buffyboard` (4-r2) | Console UI package, with the systemd unit fixed. |
| `networkmanager` (99991.58.0-r3) | Fixes an error of `nm-initrd-generator` under POSIX sh. |

Files that `device-xiaomi-begonia` installs on the system:

| File | Purpose |
| --- | --- |
| `/usr/libexec/mediatek-wifi`, `mediatek-wifi.service` | Start the vendor WMT driver at boot and turn on Wi-Fi (MediaTek CONNSYS requires writing to `/dev/wmtWifi` first). |
| `/usr/lib/NetworkManager/conf.d/mediatek-wifi-unmanaged.conf` | Keeps NetworkManager from managing the interface until Wi-Fi has started. |
| `/usr/lib/NetworkManager/conf.d/60-begonia-wifi-powersave.conf` | Enables Wi-Fi power saving by default. |
| `/usr/lib/udev/rules.d/60-begonia-usb-runtime-pm.rules` | Lets the USB controller enter power saving when no USB device is attached. |
| `/usr/lib/udev/rules.d/99-begonia-iio-sensor-proxy.rules` | Uses only the TSL2591 for ambient light; the STK3332 is used only as a proximity sensor. |
| `/usr/lib/systemd/system.conf.d/90-begonia-watchdog.conf` | systemd feeds the hardware watchdog (30 seconds). |
| `/usr/lib/sysctl.d/90-begonia-recovery.conf` | Automatically reboots 10 seconds after a kernel oops (`panic_on_oops=1`); the oops content is kept in ramoops. |
| `/usr/share/alsa/ucm2/MediaTek/mt6785-begonia/` | Audio UCM: speaker (TFA9874), headphone, and microphone routing. |
| `/usr/bin/reboot-bootloader` | Reboots into fastboot. |
| `/boot/empty.dtbo` | The empty dtbo the bootloader needs (placed in the boot.img recovery_dtbo). |
| Kernel parameters | `fbcon=font:TER16x32 consoleblank=300 mem_sleep_default=s2idle`: large-font console, screen off after 5 minutes of inactivity, s2idle for suspend. |

## 2. Set up the begonia repository

This project's packages (newer kernels, device packages, optional packages) are in a signed package repository on GitHub Pages. Prebuilt images from 2026-12 onward are already configured; for self-built or older images, set it up once with the steps below.

On the phone (console or SSH):

1. **Connect to the network**: `nmcli device wifi connect "<SSID>" --ask`, then confirm with `ping -c 3 eyesblue.github.io`.
2. **Add the signing public key** (once only):

   ```sh
   sudo wget -O /etc/apk/keys/pmos@local-6b0d38fc.rsa.pub \
     https://eyesblue.github.io/begonia-linux/apk/pmos@local-6b0d38fc.rsa.pub
   ```
3. **Add the repository** (once only):

   ```sh
   sudo mkdir -p /etc/apk/repositories.d
   echo "@begonia https://eyesblue.github.io/begonia-linux/apk" | sudo tee /etc/apk/repositories.d/begonia.list
   ```

   This is a tagged repository: apk only takes packages from it when the name is written with `@begonia`, and **does not pull in its subpackages automatically** (install_if). Name the subpackages you need explicitly; see the X11 and Bluetooth note in section 3.
4. **Update the index**: `sudo apk update`. The output must include `eyesblue.github.io/begonia-linux/apk` and must not show `UNTRUSTED signature`.

To update all packages afterwards, including the `@begonia` fixes:

```sh
sudo begonia-upgrade
```

`begonia-upgrade` comes with `device-xiaomi-begonia` 7-r27 and is also mentioned at login. It rewrites every installed package that the `@begonia` repository provides as `name@begonia` in world, then runs `apk upgrade`. A plain `sudo apk upgrade` leaves untagged world entries (such as the device and kernel packages of the v0.1.0 image) at their installed version; see [docs/30](30-套件庫標籤與修正包更新-2026-12-09.md) (Chinese).

Images after v0.1.0 already have these packages written as `@begonia` in world, so `sudo apk update && sudo apk upgrade` updates them too; `begonia-upgrade` also covers packages installed later.

The v0.1.0 image does not have the command yet; run once:

```sh
sudo apk update && sudo apk add device-xiaomi-begonia@begonia && sudo begonia-upgrade
```

Kernel and device package updates rewrite the `boot` partition, so keep the phone on power and reboot when it finishes.

## 3. Optional packages

### Install and remove

```sh
sudo apk add <package name>          # install
apk info -v <package name>           # show the installed version
sudo apk del <package name>          # remove
```

Packages maintained by this project need `@begonia` after the name (for example `pulseaudio@begonia`) so that apk takes them from this project's repository; other packages come directly from the official Nura/Alpine repositories.

> [!IMPORTANT]
> **To use X11 (Xfce), install these optional packages with it, otherwise it does not work**:
>
> ```sh
> sudo apk add postmarketos-ui-xfce4 xf86-input-libinput device-xiaomi-begonia-x11@begonia pulseaudio-utils-x11@begonia
> ```
>
> Images after v0.1.0 already include `-x11` and `pulseaudio-utils-x11`; keeping them in the command does no harm. To rotate the screen with the phone, also install `device-xiaomi-begonia-xfce4@begonia` (see the table).
>
> apk does not pull subpackages in from a tagged repository. Without `device-xiaomi-begonia-x11@begonia`, Xorg fails with "Cannot run in framebuffer mode", the screen stays on an empty tty7 and the power key seems to do nothing. Bluetooth likewise: `sudo apk add bluez networkmanager-bluetooth@begonia pulseaudio-bluez@begonia`.

### Package list

| Package | Purpose | Install command |
| --- | --- | --- |
| **Xfce desktop**: `postmarketos-ui-xfce4`, `xf86-input-libinput` | Xfce desktop running on Xorg + LightDM. Install it together with `device-xiaomi-begonia-x11@begonia` (DRM node configuration, required) and `pulseaudio-utils-x11@begonia` (sound integration for the X session); see the note above. Auto-rotation is the separate `-xfce4` package below. `xf86-input-libinput` must be installed, otherwise touch does not respond in X. | `sudo apk add postmarketos-ui-xfce4 xf86-input-libinput device-xiaomi-begonia-x11@begonia pulseaudio-utils-x11@begonia` |
| `device-xiaomi-begonia-x11@begonia` | Makes Xorg use the correct graphics device: after the boot screen is taken over by simpledrm, `mediatek-drm` becomes card1 and `panfrost` is card0, so modesetting and the GPU node must be specified. **Required for X11**; not installed automatically. Preinstalled in images after v0.1.0. | See the Xfce row |
| `device-xiaomi-begonia-xfce4@begonia` | Makes the Xfce display and touch rotate with the phone orientation: reads the accelerometer through iio-sensor-proxy, rotates the screen with XRandR, and remaps touch with `xinput`. **Optional**: install it if you want the screen to follow the orientation; it pulls in python3 and iio-sensor-proxy (about 38 MiB). Without it the screen stays in portrait. | `sudo apk add device-xiaomi-begonia-xfce4@begonia` |
| `onboard` | On-screen keyboard for Xfce. Alpine's onboard 1.4.4.6-r0 and later include the fix for the GIL crash on udev events, so this project no longer ships its own build. If you installed `onboard@begonia`, run the command on the right once to switch back to the official package. | `sudo apk add onboard` |
| `pulseaudio@begonia` (17.0-r99) | Sound server. The official build aborts at logout; this project's build removes the bluetooth upower D-Bus listener that caused the problem. Xfce volume control and Bluetooth headsets (A2DP) need it. | `sudo apk add pulseaudio@begonia pulseaudio-bluez@begonia` |
| Bluetooth tools: `bluez`, `bluez-btmgmt` + `networkmanager-bluetooth@begonia`, `pulseaudio-bluez@begonia` | Bluetooth pairing and management (`bluetoothctl`), Bluetooth networking and headphones; the two `@begonia` subpackages are not installed automatically. | `sudo apk add bluez networkmanager-bluetooth@begonia pulseaudio-bluez@begonia` |
| Sensor service: `iio-sensor-proxy` | Accelerometer, ambient light, proximity, and magnetometer, made available to the desktop environment; `monitor-sensor` shows the readings. | `sudo apk add iio-sensor-proxy` |
| Chinese input: `fcitx5`, `fcitx5-chewing`, `font-noto-cjk` | Zhuyin input and Chinese fonts under Xfce. | `sudo apk add fcitx5 fcitx5-chewing fcitx5-gtk font-noto-cjk` |

### Switch the boot target after installing Xfce

```sh
sudo systemctl set-default graphical.target       # boot into Xfce (LightDM login screen)
sudo systemctl set-default multi-user.target      # go back to the text console
```

The change takes effect after a reboot. Under Xfce the power button also works as: short press turns the screen off/on, 4-second long press powers off.

### Switch the panel version

If you flashed the wrong panel version and need the other DTB:

```sh
sudo apk add device-xiaomi-begonia-kernel-tianma   # or -kernel-csot
```

The install automatically removes the other one and rewrites the boot partition; reboot when it finishes.

## 4. Practices to avoid

- **Do not replace only the kernel image without the modules**: the Image and the modules must come from the same build.
- **Do not change `deviceinfo_flash_offset_kernel`**: a modified build does not boot. See [Porting issues: boot](porting/BOOT.md) (Chinese).
- To keep your own scripts or services on the phone, put them in `/usr/local` or `/etc`, and do not edit files installed by packages; they are overwritten when the package is upgraded.
