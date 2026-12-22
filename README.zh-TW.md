# Xiaomi Redmi Note 8 Pro（begonia）· Nura Linux

> [!WARNING]
> 這是測試用映像，系統可能存在錯誤。下載或刷機前請確認你了解操作與風險，並先備份資料。刷寫會清除手機內部 `userdata`。使用本映像造成的任何損失，專案作者概不負責。

[English](README.md)

本專案把 [Nura](https://nura.eco)（原 postmarketOS）移植到 **Xiaomi Redmi Note 8 Pro**（代號 begonia，MediaTek Helio G90T／MT6785），使用主線 Linux 7.4。預製映像開機後是**文字主控台（Console）**，搭配可觸控的螢幕鍵盤；Xfce 桌面可另行安裝。

> [!IMPORTANT]
> **登入帳號：`user`　密碼：`00000000`（八個數字 0）**
> SSH 預設開啟。登入後請立刻執行 `passwd` 改密碼。

## 目錄

- **下載與安裝** · [下載 v0.2.0](#下載-v020) · [安裝與首次登入](#安裝與首次登入) · [完整安裝指南](docs/INSTALL.md)
- **選裝套件** · [選裝套件一覽](#選裝套件) · [套件說明與安裝方法](docs/PACKAGES.md)
- **硬體支援** · [硬體摘要](#硬體支援) · [完整硬體表與實測紀錄](docs/HARDWARE.md)
- **自行建置** · [從原始碼建置 kernel 與系統映像](docs/BUILD.md) · [套件配方（begonia/pmaports）](https://github.com/eyesblue/begonia-linux/tree/begonia/pmaports) · [Kernel 原始碼（begonia/kernel）](https://github.com/eyesblue/begonia-linux/tree/begonia/kernel) · [配方快照 packages/](packages/)
- **移植歷程與技術文件** · [移植文件索引（依子系統）](docs/porting/README.md) · [版本時間線](docs/porting/HISTORY.md) · [不支援與未解決項目](docs/porting/NOT-SUPPORTED.md) · [AI 技術交接](docs/porting/AI-HANDOFF.md)
- **維護者** · [發布流程](docs/RELEASE.md) · [原始開發紀錄 docs/01～29](docs/)

## 下載 v0.2.0

| 檔案 | 用途 |
| --- | --- |
| [begonia-csot-boot.img](https://github.com/eyesblue/begonia-linux/releases/download/v0.2.0/begonia-csot-boot.img) | CSOT 面板的開機映像（kernel、initramfs、DTB），刷到 `boot` |
| [begonia-csot-rootfs.img](https://github.com/eyesblue/begonia-linux/releases/download/v0.2.0/begonia-csot-rootfs.img) | CSOT 面板的系統映像，刷到 `userdata` |
| [begonia-tianma-boot.img](https://github.com/eyesblue/begonia-linux/releases/download/v0.2.0/begonia-tianma-boot.img) | Tianma 面板的開機映像（**未經實機測試**） |
| [begonia-tianma-rootfs.img](https://github.com/eyesblue/begonia-linux/releases/download/v0.2.0/begonia-tianma-rootfs.img) | Tianma 面板的系統映像（**未經實機測試**） |
| [vbmeta-disabled.img](https://github.com/eyesblue/begonia-linux/releases/download/v0.2.0/vbmeta-disabled.img) | 停用驗證的 vbmeta，刷到 `vbmeta` |
| [SHA256SUMS](https://github.com/eyesblue/begonia-linux/releases/download/v0.2.0/SHA256SUMS) | 映像檔的 SHA-256 校驗值 |

v0.2.0 內容：kernel `linux-postmarketos-mediatek-mt6785` 7.4-r4（Linux 7.4 正式版）、`device-xiaomi-begonia` 7-r41、UI `buffyboard`、systemd；begonia 套件庫由裝置套件自動設定（不加標籤）。新增：Linux 7.4 正式版、Wi-Fi WPA3（SAE）、NetworkManager Wi-Fi 熱點（WPA2／WPA3 裝置可連、DNS 正常、只用 1～11 頻道）、9 V PD 快充與溫度分段、USB／OTG 修正、Chromium 硬體解碼修正、實驗性 H.264／HEVC 硬體編碼、Xfce 觸控修正（Xorg 驅動為 Xorg 21.1 重編）。v0.1.x 用 `sudo apk update && sudo apk upgrade` 更新即可。[GitHub 發布頁](https://github.com/eyesblue/begonia-linux/releases/tag/v0.2.0)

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

聲音只開放給在手機上登入的使用者；只從 SSH 或遠端桌面播放沒有聲音時，見 [安裝指南的說明](docs/INSTALL.md#從-ssh-或遠端桌面播放沒有聲音)。

完整步驟、備份清單與救援方法見 [安裝指南](docs/INSTALL.md)。

## 選裝套件

映像只內建文字主控台。下列套件可依需要安裝。本專案的套件（kernel、裝置套件、修補過的官方套件）放在 GitHub Pages 的簽章套件庫，由裝置套件自動設定（不加標籤，和 postmarketOS nightly 套件庫的做法相同），安裝方式和官方套件一樣，子套件也會自動裝上。

| 套件 | 作用 | 安裝指令 |
| --- | --- | --- |
| Xfce 桌面：`postmarketos-ui-xfce4`、`xf86-input-libinput` | Xorg＋LightDM 的 Xfce 桌面；Xorg 的顯示卡設定 `device-xiaomi-begonia-x11` 會自動裝上。安裝後執行 `sudo systemctl set-default graphical.target` 再重開。 | `sudo apk add postmarketos-ui-xfce4 xf86-input-libinput` |
| `device-xiaomi-begonia-xfce4` | Xfce 觸控一直跟著畫面方向對齊；依手機方向自動轉螢幕**預設關閉**，各帳號用 `begonia-autorotate on`／`off`／`status` 開關（不用 sudo；`on` 要在手機畫面的 Xfce 終端機執行，從 SSH 只會存設定、下次登入生效）。**選裝**，不會自動安裝；會一併安裝 python3 與 iio-sensor-proxy（約 38 MiB）。不裝就固定直向。 | `sudo apk add device-xiaomi-begonia-xfce4` |
| `onboard` | Xfce 的螢幕鍵盤（Alpine 官方版；1.4.4.6 起已含 udev 事件當掉的修正）。 | `sudo apk add onboard` |
| `bluez` | 藍牙配對與管理（`bluetoothctl`）；藍牙網路與藍牙耳機的子套件會自動裝上。 | `sudo apk add bluez` |
| `iio-sensor-proxy` | 感測器服務，`monitor-sensor` 可看加速度、光感、距離、磁力讀值。 | `sudo apk add iio-sensor-proxy` |
| 系統與 kernel 更新 | 取得比映像更新的 kernel、裝置套件與修補套件。會改寫開機分割區，請接著電源，完成後重開。 | `sudo apk update && sudo apk upgrade` |

> [!IMPORTANT]
> **v0.1.0 映像要先轉換一次套件庫設定**（v0.1.0 用的是加了 `@begonia` 標籤的設定，裝 Xfce 時會漏掉必要的子套件）：
>
> ```sh
> sudo apk update && sudo apk add -u device-xiaomi-begonia@begonia && sudo begonia-upgrade
> ```

PulseAudio、NetworkManager、buffybox、`postmarketos-ui-buffyboard` 是本專案修補過的官方套件，版號照 postmarketOS 的 fork 慣例，會蓋過官方版本，官方更新時由本專案重新編譯。各套件的詳細作用、修補內容、內建套件清單、切換面板版本，見 [套件說明](docs/PACKAGES.md)。

## 硬體支援

| 類別 | 狀態 |
| --- | --- |
| 顯示與輸入 | CSOT 面板、背光、GPU（Panfrost）、觸控（5 指）、電源與音量鍵、震動 ✅ · Tianma 面板 ❔ 未實測 |
| 網路 | Wi-Fi（2.4／5 GHz）、藍牙（LE、A2DP）、USB 網路、USB 有線網卡 ✅ |
| USB 與儲存 | USB OTG、USB-C 擴充座、microSD（SDR104）、UFS ✅ |
| 電源 | 充電（5 V）、電量、溫度保護與降頻、s2idle 休眠、關機、關機充電 ✅ · 9 V 快充 ❌ |
| 音效 | 喇叭、聽筒、耳機、麥克風、耳機偵測 ✅ |
| 感測器 | 加速度、陀螺儀、磁力、距離、環境光 ✅ |
| 影片 | 硬體解碼 H.264、HEVC、VP8、VP9、MPEG-2、MPEG-4（mpv 經 VA-API；Firefox、Parole 仍軟解／CPU 轉換） ✅ |
| 不提供 | 通話與行動數據、相機、GPS、FM、指紋、NFC（未驗證） |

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
