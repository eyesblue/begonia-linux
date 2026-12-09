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
   printf '%s\n@begonia %s\n' https://eyesblue.github.io/begonia-linux/apk https://eyesblue.github.io/begonia-linux/apk | sudo tee /etc/apk/repositories.d/begonia.list
   ```

   Both lines point to the same repository. The untagged line lets `apk upgrade` and install_if (for example `device-xiaomi-begonia-x11` pulled in with Xfce) use this project's packages, as with the postmarketOS repositories; the `@begonia` line keeps `package@begonia` working.

   **Users of the v0.1.0 image**: the image only has the `@begonia` line, so installing Xfce does not pull in `-x11` (Xorg does not start and the screen stays on an empty tty7), and device and kernel packages are not updated by `apk upgrade`. Run the command above once to add the untagged line, then `sudo apk update && sudo apk upgrade`.
4. **Update the index**: `sudo apk update`. The output must include `eyesblue.github.io/begonia-linux/apk` and must not show `UNTRUSTED signature`.

To update all packages afterwards:

```sh
sudo apk update && sudo apk upgrade
```

Kernel and device package updates rewrite the `boot` partition, so keep the phone on power and reboot when it finishes.

## 3. Optional packages

### Install and remove

```sh
sudo apk add <package name>          # install
apk info -v <package name>           # show the installed version
sudo apk del <package name>          # remove
```

With both repository lines from section 2, packages maintained by this project are used automatically when their version is higher; `@begonia` after the name (for example `pulseaudio@begonia`) takes a package from this project's repository explicitly. Other packages come directly from the official Nura/Alpine repositories.

### Package list

| Package | Purpose | Install command |
| --- | --- | --- |
| **Xfce desktop**: `postmarketos-ui-xfce4`, `xf86-input-libinput` | Xfce desktop running on Xorg + LightDM. Once installed, `device-xiaomi-begonia-x11` (DRM node configuration) and `device-xiaomi-begonia-xfce4` (auto-rotation) are pulled in automatically (the repository needs both lines from section 2; without `-x11`, Xorg fails with "Cannot run in framebuffer mode" and the screen stays on an empty tty7). `xf86-input-libinput` must be installed, otherwise touch does not respond in X. | `sudo apk add postmarketos-ui-xfce4 xf86-input-libinput` |
| `device-xiaomi-begonia-x11` (automatic) | Makes Xorg use the correct graphics device: after the boot screen is taken over by simpledrm, `mediatek-drm` becomes card1 and `panfrost` is card0, so modesetting and the GPU node must be specified. Installed automatically when `xorg-server` is installed. | Automatic |
| `device-xiaomi-begonia-xfce4` (automatic) | Makes the Xfce display and touch rotate with the phone orientation: reads the accelerometer through iio-sensor-proxy, rotates the screen with XRandR, and remaps touch with `xinput`. Installed automatically when `postmarketos-ui-xfce4` is installed. | Automatic |
| `onboard` | On-screen keyboard for Xfce. Alpine's onboard 1.4.4.6-r0 and later include the fix for the GIL crash on udev events, so this project no longer ships its own build. If you installed `onboard@begonia`, run the command on the right once to switch back to the official package. | `sudo apk add onboard` |
| `pulseaudio@begonia` (17.0-r99) | Sound server. The official build aborts at logout; this project's build removes the bluetooth upower D-Bus listener that caused the problem. Xfce volume control and Bluetooth headsets (A2DP) need it. | `sudo apk add pulseaudio@begonia pulseaudio-bluez@begonia` |
| Bluetooth tools: `bluez`, `bluez-btmgmt` | Bluetooth pairing and management (`bluetoothctl`). | `sudo apk add bluez` |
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
