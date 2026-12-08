# postmarketOS for Redmi Note 8 Pro (begonia, MT6785)

English | [繁體中文](#繁體中文)

Mainline Linux and postmarketOS on the Xiaomi Redmi Note 8 Pro
(MediaTek Helio G90T / MT6785, codename **begonia**).

This repository holds the porting notes (`docs/`), the patches exported from
the pmaports branch (`pmaports-patches/`) and helper files. The packages
themselves live in the pmaports branch
[`begonia-release`](https://github.com/eyesblue/pmaports-begonia/tree/begonia-release),
and ready-to-flash images are on the
[Releases](https://github.com/eyesblue/redmi-note8pro-postmarketos/releases) page.

> **Status: experimental.** Linux 7.4-rc5 (a release candidate), text
> console UI (buffyboard on-screen keyboard). Tested on one device with the
> CSOT panel. Use at your own risk; flashing erases the userdata partition.

## What works

| Area | Status |
|---|---|
| Boot, display (DSI panel, GPU panfrost), backlight | works |
| Touch screen (Novatek NT36672A over SPI) | works |
| Wi-Fi (internal CONNSYS, 2.4/5 GHz) | works |
| Bluetooth (LE and classic, A2DP) | works |
| USB device mode (USB network, SSH), USB OTG host, USB-C docks | works |
| SD card | works (UHS-I SDR104) |
| Charging, battery level and temperature, thermal throttling | works (5 V only) |
| Audio: speaker, headset, headset keys, microphones | works (ALSA UCM, PulseAudio) |
| Sensors: accelerometer, ambient light, proximity, magnetometer | works |
| Screen off/on, s2idle suspend, power off, power-off charging | works |

## Not supported

Modem (calls, SMS, mobile data), cameras, GPS, FM radio, fingerprint, NFC,
fast charging (9 V, SMB1351), Bluetooth HFP, hardware video decoding.
The Tianma panel variant has an image but was **not tested** on hardware.

## Flashing

Requirements: an unlocked bootloader (Mi Unlock), `fastboot`, and the files
from a release: `boot.img`, `xiaomi-begonia.img` (rootfs),
`vbmeta-disabled.img`. Use the boot image that matches your panel
(`csot` or `tianma`).

**Back up your stock partitions first**, at least `boot`, `vbmeta`,
`userdata`, and the calibration partitions (`nvram`, `nvdata`, `persist`,
`proinfo`).

1. Power off, then hold Power + Volume down to enter fastboot.
2. Flash:

   ```sh
   fastboot flash vbmeta vbmeta-disabled.img
   fastboot flash boot boot.img
   fastboot flash userdata xiaomi-begonia.img
   fastboot reboot
   ```

   The bootloader cannot `fastboot boot` from RAM; flash the boot partition.
3. Log in as `user`, password `147147`. **Change it right away** with
   `passwd`: SSH is enabled.

To go back to Android, flash your stock `boot`, `vbmeta` and `userdata`.

## Building from source

```sh
git clone -b begonia-release https://github.com/eyesblue/pmaports-begonia.git pmaports
pmbootstrap --aports "$PWD/pmaports" init     # device: xiaomi-begonia, kernel: csot, UI: buffyboard
pmbootstrap install
pmbootstrap export
```

A cold kernel build takes several hours.

## Repository layout

| Path | Content |
|---|---|
| `docs/` | Porting notes in Traditional Chinese: findings, upstream searches, test results |
| `pmaports-patches/` | Patches exported from the pmaports branch, by kernel series |
| `device-files/` | Reference copies of device files (UCM, touch logger) |

## Credits

Based on Linux mainline, the mt6785-mainline project and Dinolek's
postmarketOS port (pmaports MR !8852). The stock begonia kernel source was
used only as a hardware reference.

---

## 繁體中文

在小米 Redmi Note 8 Pro（MediaTek Helio G90T／MT6785，代號 **begonia**）上執行主線
Linux 與 postmarketOS。

本 repo 放的是移植紀錄（`docs/`）、從 pmaports 分支匯出的補丁（`pmaports-patches/`）
與輔助檔案。套件本身在 pmaports 分支
[`begonia-release`](https://github.com/eyesblue/pmaports-begonia/tree/begonia-release)，
可直接刷寫的映像在 [Releases](https://github.com/eyesblue/redmi-note8pro-postmarketos/releases)。

> **狀態：實驗性質。** Linux 7.4-rc5（候選版），文字介面（buffyboard 螢幕鍵盤）。
> 只在一台 CSOT 面板的機器上測試過。刷寫會清除 userdata 分割區，風險自負。

**可用**：開機、螢幕與 GPU、觸控、Wi-Fi、藍牙、USB（裝置模式、OTG、擴充座）、SD 卡、
充電（僅 5 V）與電量、溫控、喇叭、耳機與按鍵、麥克風、各種感測器、熄屏、s2idle 休眠、
關機與關機充電。

**不支援**：數據機（通話、簡訊、行動網路）、相機、GPS、FM、指紋、NFC、快充
（9 V、SMB1351）、藍牙 HFP、影片硬體解碼。Tianma 面板版有映像，但**沒有實機測試**。

**刷機**：需先解鎖 bootloader，並**先備份原廠分割區**（至少 `boot`、`vbmeta`、`userdata`，
以及校正資料 `nvram`、`nvdata`、`persist`、`proinfo`）。關機後按住「電源＋音量下」進入
fastboot，依序刷入 `vbmeta-disabled.img`、對應面板的 `boot.img`、`xiaomi-begonia.img`
（userdata），再重開機。這台的 bootloader 不支援 `fastboot boot`。

**登入**：帳號 `user`，密碼 `147147`。SSH 預設開啟，**登入後請立刻用 `passwd` 改密碼**。

詳細的調查與測試過程見 `docs/`，建議從
[docs/18](docs/18-Linux7.3-rebase-2026-12-03.md) 與
[docs/29](docs/29-Linux7.4上機測試-2026-12-07.md) 開始讀。
