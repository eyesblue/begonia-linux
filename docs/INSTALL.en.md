# Install the prebuilt image

[繁體中文](INSTALL.md) · [Home](../README.md)

> [!WARNING]
> This is a test image and the system may contain bugs. Flashing **erases everything in the phone's internal `userdata` partition** (Android apps, photos, and so on). Back up first. The project authors are not responsible for any loss caused by using this image.

This page explains how to flash the prebuilt image from the GitHub Release onto a Redmi Note 8 Pro (begonia). To build from source yourself, see [BUILD.en.md](BUILD.en.md).

## 1. What you need

| Item | Description |
| --- | --- |
| Phone | Xiaomi Redmi Note 8 Pro (begonia, MT6785/Helio G90T) with an **unlocked bootloader** (using Xiaomi's official Mi Unlock) |
| Computer | Linux, macOS, or Windows with Android Platform Tools (`fastboot`) installed |
| Cable | A USB-C cable that supports data transfer |
| Images | `boot.img`, `rootfs.img` (pick csot or tianma according to your panel), `vbmeta-disabled.img`, and `SHA256SUMS` from the same Release |

## 2. Back up first (strongly recommended)

Before flashing, back up the partitions below using an Android-side tool or SP Flash Tool. You will need them if you want to return to Android later, or if the phone's calibration data (IMEI, Wi-Fi/Bluetooth addresses, sensor calibration) is damaged:

- `boot`, `vbmeta`, `userdata`
- Calibration data: `nvram`, `nvdata`, `nvcfg`, `persist`, `proinfo`, `protect1`, `protect2`

This project only flashes three partitions: `vbmeta`, `boot`, and `userdata`. It does not touch the calibration data partitions.

## 3. Choose the panel version

The Redmi Note 8 Pro comes with two display panels: **CSOT** and **Tianma**. They use different Device Trees.

| Version | Test status | Files |
| --- | --- | --- |
| CSOT | Fully tested on real hardware | `begonia-csot-boot.img`, `begonia-csot-rootfs.img` |
| Tianma | Images exist, **not tested on real hardware** (the developer does not have a Tianma unit) | `begonia-tianma-boot.img`, `begonia-tianma-rootfs.img` |

You cannot tell the panel from the outside. The project has **no confirmed** way to identify it yet; flashing the CSOT version first is recommended. If the screen stays completely black after boot:

1. The phone may still be booting normally. Connect a USB cable and check over SSH (see section 6).
2. Hold "Power + Volume Down" to return to fastboot, then flash the Tianma `boot.img` and `rootfs.img` instead.
3. If you confirm your panel model or a way to identify it, please open an issue and tell us.

## 4. Verify the files

Run this in the download directory:

```sh
sha256sum -c SHA256SUMS          # Linux
shasum -a 256 -c SHA256SUMS      # macOS
```

Every file must show `OK`. If any file does not match, download it again and do not flash.

## 5. Flashing

1. Power off the phone, hold "**Power + Volume Down**" until the FASTBOOT screen appears, then connect it to the computer.
2. Confirm the computer can see the phone:

   ```sh
   fastboot devices
   fastboot getvar product
   ```

   Confirm that it reports `product: begonia` (verified 2026-12-09). Any other value means it is not a Redmi Note 8 Pro; stop. `fastboot flash` itself does **not** check the model.
3. Flash in this order (CSOT version as the example):

   ```sh
   fastboot flash vbmeta vbmeta-disabled.img
   fastboot flash boot begonia-csot-boot.img
   fastboot erase userdata
   fastboot flash userdata begonia-csot-rootfs.img
   fastboot reboot
   ```

Notes:

- **You must flash vbmeta.** Without the verification-disabled vbmeta, the phone reboots at the Redmi logo.
- This phone's bootloader **does not support `fastboot boot`** (booting from memory); it reports `Booting FAILED` and stays at the logo screen. Always use `fastboot flash boot`.
- On first boot, the system automatically expands the root filesystem to fill `userdata` (sized to the actual phone, so 64/128 GB variants all work), so wait a little longer. After logging in, check with `df -h /`: the size should be close to the `userdata` capacity, not the 2.7G of the image. If it is still 2.7G, please report it.

## 6. First login

| Item | Value |
| --- | --- |
| Username | **`user`** |
| Password | **`00000000`** (eight zeros) |
| Hostname | `begonia` |

- **On the phone**: after boot, a text console and an on-screen keyboard (buffyboard) appear. Type the username and password by touch.
- **USB SSH**: connect to a computer; a USB network adapter appears on the computer. Run `ssh user@172.16.42.1`.
- **Wi-Fi SSH**: after connecting the phone to Wi-Fi, run `ssh user@<phone IP>`.

SSH is enabled by default. **Run `passwd` right after logging in to change the default password.**

## 7. Connect to the network

```sh
nmcli device wifi list
nmcli device wifi connect "<SSID>" --ask
```

Or use the text menu: `nmtui`.

## 8. Common operations after boot

| Operation | How |
| --- | --- |
| Screen off / on | Short-press the power button |
| Power off | Hold the power button for 4 seconds, or `sudo poweroff` |
| Reboot into fastboot | `sudo reboot-bootloader` |
| Update the system | `sudo apk update && sudo apk upgrade` (set up the `@begonia` repository first, see [PACKAGES.en.md](PACKAGES.en.md)) |
| Charging while off | Plug in a charger while powered off; the screen shows `Charging NN%` and turns off after 10 seconds. Short-press the power button to show the charge level again, hold the power button for about 2 seconds to boot normally, and unplugging the charger powers off |

### No sound when playing from SSH or a remote desktop

The default account is **not in the `audio` group**, the same as upstream postmarketOS (upstream removed `audio` and `video` from the default groups in 2026-06 for security reasons, [MR 8803](https://gitlab.postmarketos.org/postmarketOS/pmaports/-/merge_requests/8803)). Instead, systemd-logind automatically grants audio device access to **the user who is logged in on the phone itself**: when you log in on the phone with the text console or Xfce, sound works directly.

When nobody is logged in on the phone, there is no such access, for example:

- you only log in over SSH and play from there (`paplay`, `mpv`, and so on);
- you use a headless desktop that starts at boot without a login, such as Xvfb, VNC or RustDesk;
- something plays in the background from a systemd user service after boot.

PulseAudio then only shows the dummy output `auto_null` (`pactl list short sinks`), `aplay -l` says `no soundcards found`, and playback runs without errors but makes no sound.

If you need this kind of use, add the account to the `audio` group, then **reboot** (or end every login of this account, including SSH and background services) so the new group takes effect:

```sh
sudo addgroup user audio
sudo reboot
```

Trade-off: any program of this account (including ones run over SSH) can use the speaker and microphones directly, no matter who is using the phone. To undo it, run `sudo delgroup user audio` and reboot.

## 9. Return to Android

Enter fastboot and flash back the original `vbmeta`, `boot`, and `userdata` you backed up in section 2 (or use a MIUI fastboot ROM package).

## 10. Recovery

- A new `boot.img` does not boot: enter fastboot (hold "Power + Volume Down") and flash back the previous working `boot.img`.
- Do not change the kernel load address (`deviceinfo_flash_offset_kernel`) yourself; a modified build does not boot. See [Porting issues: boot](porting/BOOT.md) (Chinese).
