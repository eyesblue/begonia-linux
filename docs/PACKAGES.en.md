# Package reference and optional packages

[繁體中文](PACKAGES.md) · [Home](../README.md)

The prebuilt image provides only a **text console (Console)**: after boot you get a Linux text interface with the buffyboard on-screen keyboard, which you can type on by touch. This page explains:

1. [Which project packages are built into the image](#1-project-packages-built-into-the-image)
2. [The begonia repository and how to update](#2-set-up-the-begonia-repository) (v0.1.0 needs a one-time conversion)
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

This project's packages are in a signed repository on GitHub Pages, `https://eyesblue.github.io/begonia-linux/apk`. The repository is **untagged** and is set up the same way as the postmarketOS nightly repositories: `device-xiaomi-begonia` (7-r29 and later) writes the repository line to `/usr/lib/apk/repositories.d/90-begonia.list` and installs the key in `/usr/lib/apk/keys/`. Images after v0.1.0 and systems built from this project's recipes need no extra setup.

To update all packages (including this project's kernel, device packages and patched official packages):

```sh
sudo apk update && sudo apk upgrade
```

`sudo begonia-upgrade` (mentioned at login) does the same and also converts the old v0.1.0 setup. Kernel and device package updates rewrite the `boot` partition, so keep the phone on power and reboot when it finishes.

### v0.1.0 images: convert the setup once

v0.1.0 has the repository as a line tagged `@begonia` (`/etc/apk/repositories.d/begonia.list`), and world may have `name@begonia` entries. Upgrade the device package to 7-r29 or later through the old setup, then let `begonia-upgrade` remove the old setup and update everything:

```sh
sudo apk update && sudo apk add -u device-xiaomi-begonia@begonia && sudo begonia-upgrade
```

Do not leave out `-u`: without it apk does not upgrade a package that is already installed. Afterwards `/etc/apk/repositories.d/begonia.list` is gone, `grep @begonia /etc/apk/world` prints nothing, and the PulseAudio 17.0-r99 build of v0.1.0 is upgraded to this project's current version.

### Manual setup without this project's device package

On the phone (console or SSH):

1. **Connect to the network**: `nmcli device wifi connect "<SSID>" --ask`, then check with `ping -c 3 eyesblue.github.io`.
2. **Add the signing key**:

   ```sh
   sudo wget -O /etc/apk/keys/pmos@local-6b0d38fc.rsa.pub \
     https://eyesblue.github.io/begonia-linux/apk/pmos@local-6b0d38fc.rsa.pub
   ```
3. **Add the repository**:

   ```sh
   echo "https://eyesblue.github.io/begonia-linux/apk" | sudo tee /etc/apk/repositories.d/begonia.list
   ```
4. **Update the index**: `sudo apk update`. The output must include `eyesblue.github.io/begonia-linux/apk` and must not show `UNTRUSTED signature`.

## 3. Optional packages

### Install and remove

```sh
sudo apk add <package name>          # install
apk info -v <package name>           # show the installed version
sudo apk del <package name>          # remove
```

This project's packages are installed by name like the official ones; the subpackages they need (install_if) come along automatically.

### Package list

| Package | Purpose | Install command |
| --- | --- | --- |
| **Xfce desktop**: `postmarketos-ui-xfce4`, `xf86-input-libinput` | Xfce desktop running on Xorg + LightDM. `device-xiaomi-begonia-x11` (graphics device setup for Xorg: after simpledrm takes over the boot screen, `mediatek-drm` becomes card1) and `pulseaudio-utils-x11` are installed with it automatically. `xf86-input-libinput` must be installed, otherwise touch does not respond in X. Then switch the boot target, see the next section. | `sudo apk add postmarketos-ui-xfce4 xf86-input-libinput` |
| `device-xiaomi-begonia-xfce4` | Xfce touch alignment and switchable automatic rotation: touch always follows the screen rotation through `xinput`; rotating the screen with the phone (accelerometer through iio-sensor-proxy, XRandR) is **off by default** and toggled with `begonia-autorotate on`/`off`/`status` (per user, `~/.config/begonia/autorotate`, no sudo; `on` over SSH only saves the setting for the next Xfce login). Since 7-r35. **Optional** and not installed automatically; it pulls in python3 and iio-sensor-proxy (about 38 MiB). Without it the screen stays in portrait. | `sudo apk add device-xiaomi-begonia-xfce4` |
| `onboard` | On-screen keyboard for Xfce. Alpine's onboard 1.4.4.6-r0 and later include the fix for the GIL crash on udev events, so this project no longer ships its own build. | `sudo apk add onboard` |
| Bluetooth tools: `bluez`, `bluez-btmgmt` | Bluetooth pairing and management (`bluetoothctl`). `networkmanager-bluetooth` (Bluetooth networking) and `pulseaudio-bluez` (Bluetooth headphones, A2DP) are installed with it automatically. | `sudo apk add bluez bluez-btmgmt` |
| Sensor service: `iio-sensor-proxy` | Accelerometer, ambient light, proximity, and magnetometer, made available to the desktop environment; `monitor-sensor` shows the readings. | `sudo apk add iio-sensor-proxy` |
| Chinese input: `fcitx5`, `fcitx5-chewing`, `font-noto-cjk` | Zhuyin input and Chinese fonts under Xfce. | `sudo apk add fcitx5 fcitx5-chewing fcitx5-gtk font-noto-cjk` |

### Patched official packages

This project patches four official packages. They are in the same repository, versioned the way pmaports versions its forks:

| Package | This project's version (official) | Fix | Versioning |
| --- | --- | --- | --- |
| PulseAudio | 999917.0-r0 (Alpine 17.0-r11) | The Bluetooth module listens to upower over D-Bus and makes PulseAudio abort at logout | Fork of the Alpine package with a `9999` pkgver prefix (as in pmaports `temp/` and `extra-repos/systemd/`), always newer than Alpine's |
| NetworkManager | 99991.58.0-r3 (pmOS r2) | Runs `nm-initrd-generator` with POSIX sh | pmOS's own package is already a `9999` fork; this project adds one to the pmOS pkgrel |
| buffybox (`buffyboard`) | 3.6.0-r2 (r0) | buffyboard getty and touch-to-wake fixes | pmaports package, pkgrel bump |
| `postmarketos-ui-buffyboard` | 4-r2 (r0) | systemd unit fix, getty drop-in | pmaports package, pkgrel bump |

- These versions take precedence over the official ones. When an official package is updated (new version or rebuild), this project reapplies its patch, rebuilds and publishes it; until then the phone stays on this project's version. This is how postmarketOS handles its forks; the release steps are in [RELEASE.md](RELEASE.md) (Chinese).
- The fixes are also to be sent upstream. Once upstream has released them, this project drops the fork. Run `sudo apk upgrade -a` once after that: `-a` switches packages that no repository provides back to the repository versions; otherwise the old `9999` build stays.
- Investigation and tests: [docs/30](30-套件庫標籤與修正包更新-2026-12-09.md) (Chinese).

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
