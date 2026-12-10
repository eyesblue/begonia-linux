# Xiaomi Redmi Note 8 Pro（begonia）· Nura Linux

> [!WARNING]
> 這是測試用映像，系統可能存在錯誤。下載或刷機前請確認你了解操作與風險，並先備份資料。刷寫會清除手機內部 `userdata`。使用本映像造成的任何損失，專案作者概不負責。

[English](README.md)

本專案把 [Nura](https://nura.eco)（原 postmarketOS）移植到 **Xiaomi Redmi Note 8 Pro**（代號 begonia，MediaTek Helio G90T／MT6785），使用主線 Linux 7.4。預製映像開機後是**文字主控台（Console）**，搭配可觸控的螢幕鍵盤；Xfce 桌面可另行安裝。

> [!IMPORTANT]
> **登入帳號：`user`　密碼：`00000000`（八個數字 0）**
> SSH 預設開啟。登入後請立刻執行 `passwd` 改密碼。

## 目錄

- **下載與安裝** · [下載 v0.1.0](#下載-v010) · [安裝與首次登入](#安裝與首次登入) · [完整安裝指南](docs/INSTALL.md)
- **選裝套件** · [選裝套件一覽](#選裝套件) · [套件說明與安裝方法](docs/PACKAGES.md)
- **硬體支援** · [硬體摘要](#硬體支援) · [完整硬體表與實測紀錄](docs/HARDWARE.md)
- **自行建置** · [從原始碼建置 kernel 與系統映像](docs/BUILD.md) · [套件配方（begonia/pmaports）](https://github.com/eyesblue/begonia-linux/tree/begonia/pmaports) · [Kernel 原始碼（begonia/kernel）](https://github.com/eyesblue/begonia-linux/tree/begonia/kernel) · [配方快照 packages/](packages/)
- **移植歷程與技術文件** · [移植文件索引（依子系統）](docs/porting/README.md) · [版本時間線](docs/porting/HISTORY.md) · [不支援與未解決項目](docs/porting/NOT-SUPPORTED.md) · [AI 技術交接](docs/porting/AI-HANDOFF.md)
- **維護者** · [發布流程](docs/RELEASE.md) · [原始開發紀錄 docs/01～29](docs/)

## 下載 v0.1.0

| 檔案 | 用途 |
| --- | --- |
| [begonia-csot-boot.img](https://github.com/eyesblue/begonia-linux/releases/download/v0.1.0/begonia-csot-boot.img) | CSOT 面板的開機映像（kernel、initramfs、DTB），刷到 `boot` |
| [begonia-csot-rootfs.img](https://github.com/eyesblue/begonia-linux/releases/download/v0.1.0/begonia-csot-rootfs.img) | CSOT 面板的系統映像，刷到 `userdata` |
| [begonia-tianma-boot.img](https://github.com/eyesblue/begonia-linux/releases/download/v0.1.0/begonia-tianma-boot.img) | Tianma 面板的開機映像（**未經實機測試**） |
| [begonia-tianma-rootfs.img](https://github.com/eyesblue/begonia-linux/releases/download/v0.1.0/begonia-tianma-rootfs.img) | Tianma 面板的系統映像（**未經實機測試**） |
| [vbmeta-disabled.img](https://github.com/eyesblue/begonia-linux/releases/download/v0.1.0/vbmeta-disabled.img) | 停用驗證的 vbmeta，刷到 `vbmeta` |
| [SHA256SUMS](https://github.com/eyesblue/begonia-linux/releases/download/v0.1.0/SHA256SUMS) | 映像檔的 SHA-256 校驗值 |

v0.1.0 內容：kernel `linux-postmarketos-mediatek-mt6785` 7.4_rc5-r4、`device-xiaomi-begonia` 7-r26、UI `buffyboard`、systemd。[GitHub 發布頁](https://github.com/eyesblue/begonia-linux/releases/tag/v0.1.0)

## 安裝與首次登入

需要**已解鎖 bootloader** 的 Redmi Note 8 Pro、USB 資料線，以及電腦上的 `fastboot`。安裝會清除手機 `userdata` 的所有資料，請先備份（包含 `nvram`、`nvdata`、`persist` 等校正分割區）。

```sh
sha256sum -c SHA256SUMS
fastboot flash vbmeta vbmeta-disabled.img
fastboot flash boot begonia-csot-boot.img
fastboot erase userdata
fastboot flash userdata begonia-csot-rootfs.img
fastboot reboot
```

- 進 fastboot：關機後按住「**電源＋音量下**」。
- 先試 CSOT 版；開機後螢幕一直全黑，改刷 Tianma 版。
- 這台的 bootloader **不支援 `fastboot boot`**，一定要用 `fastboot flash boot`。

首次登入帳號 **`user`**，密碼 **`00000000`**。可以在手機上用螢幕鍵盤登入，也可以接 USB 後 `ssh user@172.16.42.1`。連 Wi-Fi：`nmcli device wifi connect "<SSID>" --ask`。

完整步驟、備份清單與救援方法見 [安裝指南](docs/INSTALL.md)。

## 選裝套件

映像只內建文字主控台。下列套件可依需要安裝；標 `@begonia` 的來自本專案在 GitHub Pages 的簽章套件庫（映像已預先設定，其他情況見[設定方法](docs/PACKAGES.md#2-設定-begonia-套件庫)），其餘來自 Nura／Alpine 官方套件庫。

> [!IMPORTANT]
> **要使用 X11（Xfce 桌面），務必連同下列 `@begonia` 選裝套件一起安裝，否則無法正常執行**（Xorg 起不來，畫面停在空白，電源鍵看起來沒反應）：
>
> ```sh
> sudo apk add postmarketos-ui-xfce4 xf86-input-libinput device-xiaomi-begonia-x11@begonia pulseaudio-utils-x11
> ```
>
> - `device-xiaomi-begonia-x11@begonia`：Xorg 的顯示卡設定，**必要**。
> - `pulseaudio-utils-x11`：X 工作階段的音效整合。
> - v0.1.0 之後的映像已預裝這兩個；指令裡照寫也沒關係。
>
> **接著安裝 PulseAudio 修補檔**（藍牙音訊模組；官方版在登出時會讓 PulseAudio 中止）。使用藍牙耳機時也要裝：
>
> ```sh
> wget https://eyesblue.github.io/begonia-linux/apk/patches/aarch64/pulseaudio-bluez-17.0-r12.apk
> sudo apk add ./pulseaudio-bluez-17.0-r12.apk && sudo apk add pulseaudio-bluez
> rm pulseaudio-bluez-17.0-r12.apk
> ```
>
> 修補檔不在套件庫裡，不會擋住官方更新：官方版號超過本專案版本時，`apk upgrade` 會自動換成官方版。官方版有問題時，也可以換回本專案版本並固定下來，做法見[修補過的官方套件](docs/PACKAGES.md#修補過的官方套件)。
>
> **想讓 Xfce 畫面隨手機方向旋轉**，再加裝自動旋轉套件（會一併安裝 python3 與 iio-sensor-proxy，約 38 MiB）：
>
> ```sh
> sudo apk add device-xiaomi-begonia-xfce4@begonia
> ```
>
> 本專案套件庫是加標籤的 `@begonia`，apk 不會自動帶入裡面的子套件，必須像上面一樣寫出 `@begonia`。藍牙：`sudo apk add bluez networkmanager-bluetooth`，耳機再裝上面的 PulseAudio 修補檔。

| 套件 | 作用 | 安裝指令 |
| --- | --- | --- |
| Xfce 桌面：`postmarketos-ui-xfce4`、`xf86-input-libinput` ＋ 上方兩個選裝套件 | Xorg＋LightDM 的 Xfce 桌面。少了 `device-xiaomi-begonia-x11@begonia` Xorg 起不來。安裝後執行 `sudo systemctl set-default graphical.target` 再重開。 | `sudo apk add postmarketos-ui-xfce4 xf86-input-libinput device-xiaomi-begonia-x11@begonia pulseaudio-utils-x11` |
| `device-xiaomi-begonia-xfce4@begonia` | Xfce 畫面與觸控隨手機方向自動旋轉（沒有旋轉鎖定）。不裝就固定直向。 | `sudo apk add device-xiaomi-begonia-xfce4@begonia` |
| `onboard` | Xfce 的螢幕鍵盤（Alpine 官方版；1.4.4.6 起已含 udev 事件當掉的修正）。 | `sudo apk add onboard` |
| PulseAudio 修補檔 `pulseaudio-bluez` 17.0-r12 | 修正官方版登出時中止的問題（藍牙音訊模組）。裝 Xfce 或使用藍牙耳機時安裝。 | 見上方提醒的指令 |
| `bluez`、`networkmanager-bluetooth` | 藍牙配對與管理（`bluetoothctl`）、藍牙網路；藍牙耳機另裝上面的 PulseAudio 修補檔。 | `sudo apk add bluez networkmanager-bluetooth` |
| `iio-sensor-proxy` | 感測器服務，`monitor-sensor` 可看加速度、光感、距離、磁力讀值。 | `sudo apk add iio-sensor-proxy` |
| `fcitx5-chewing`、`font-noto-cjk` | Xfce 下的注音輸入與中文字型。 | `sudo apk add fcitx5 fcitx5-chewing fcitx5-gtk font-noto-cjk` |
| 系統與 kernel 更新 | 取得比映像更新的 kernel 與裝置套件。會改寫開機分割區，請接著電源，完成後重開。v0.1.0 的 PulseAudio 17.0-r99 會換回官方版（藍牙模組換成修補檔）。v0.1.0 請先執行一次 `sudo apk update && sudo apk add device-xiaomi-begonia@begonia`。 | `sudo begonia-upgrade` |

各套件的詳細作用、內建套件清單、切換面板版本，見 [套件說明](docs/PACKAGES.md)。

## 硬體支援

| 類別 | 狀態 |
| --- | --- |
| 顯示與輸入 | CSOT 面板、背光、GPU（Panfrost）、觸控（5 指）、電源與音量鍵、震動 ✅ · Tianma 面板 ❔ 未實測 |
| 網路 | Wi-Fi（2.4／5 GHz）、藍牙（LE、A2DP）、USB 網路、USB 有線網卡 ✅ |
| USB 與儲存 | USB OTG、USB-C 擴充座、microSD（SDR104）、UFS ✅ |
| 電源 | 充電（5 V）、電量、溫度保護與降頻、s2idle 休眠、關機、關機充電 ✅ · 9 V 快充 ❌ |
| 音效 | 喇叭、聽筒、耳機、麥克風、耳機偵測 ✅ |
| 感測器 | 加速度、陀螺儀、磁力、距離、環境光 ✅ |
| 不提供 | 通話與行動數據、相機、GPS、FM、指紋、NFC（未驗證）、影片硬解 |

詳細硬體表與每項的測試方法見 [硬體支援與驗證](docs/HARDWARE.md)。

## 自行建置

```sh
git clone --single-branch --branch begonia/pmaports https://github.com/eyesblue/begonia-linux.git begonia-pmaports
cd begonia-pmaports
pmbootstrap -p "$PWD" init          # edge／xiaomi／begonia／csot／buffyboard／systemd
pmbootstrap -p "$PWD" install --password 00000000
pmbootstrap -p "$PWD" export ./export
```

完整說明（含只編 kernel、kconfig 檢查、vbmeta 產生）見 [建置說明](docs/BUILD.md)。

## 移植文件

過去移植遇到的每個問題、原因、解法與驗證，都依子系統整理在 [docs/porting/](docs/porting/README.md)：開機與重置、顯示、Wi-Fi／藍牙、USB 與儲存、電源與溫控、音效、觸控與感測器、使用者空間、建置環境、kernel 版本遷移。要接手移植的人（或 AI）請從 [AI 技術交接](docs/porting/AI-HANDOFF.md) 開始讀。

## 致謝

以 Linux 主線、[mt6785-mainline](https://github.com/kalpakprod/mt6785-linux)、Dinolek 的 postmarketOS 移植（pmaports MR !8852）為基礎。原廠 begonia kernel 原始碼只作為硬體行為的參考。
