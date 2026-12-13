# 套件說明與選裝套件

[English](PACKAGES.en.md) · [回首頁](../README.zh-TW.md)

預製映像只提供**文字主控台（Console）**：開機後是 Linux 文字介面，搭配 buffyboard 螢幕鍵盤，可以觸控輸入。本頁說明：

1. [映像內建了哪些本專案套件](#1-映像內建的本專案套件)
2. [begonia 套件庫的設定與更新方法](#2-設定-begonia-套件庫)（v0.1.0 要轉換一次設定）
3. [可選安裝的套件](#3-選裝套件)，包含 Xfce 桌面

## 1. 映像內建的本專案套件

| 套件 | 作用 |
| --- | --- |
| `linux-postmarketos-mediatek-mt6785` | Kernel：Linux v7.4-rc5，加上 mt6785-mainline 的 SoC 支援與本專案的 begonia 補丁（Wi-Fi、藍牙、充電、音效、感測器、顯示電源管理等）。 |
| `device-xiaomi-begonia` | 裝置主套件：開機映像參數（`deviceinfo`）、kernel 參數、Wi-Fi 啟動服務、ALSA UCM 音效設定、USB 省電規則、感測器規則、硬體看門狗、oops 自動重開、`reboot-bootloader` 指令。 |
| `device-xiaomi-begonia-kernel-csot`／`-kernel-tianma` | 選擇面板對應的 DTB。兩者擇一，映像依面板版本預裝其中一個。 |
| `device-xiaomi-begonia-buffyboard` | Console 的電源鍵處理：短按熄屏／亮屏，長按 4 秒關機。裝了 `postmarketos-ui-buffyboard` 時自動安裝。 |
| `firmware-xiaomi-begonia-connectivity` | Wi-Fi／藍牙晶片（CONNSYS）韌體。 |
| `firmware-xiaomi-begonia-touchscreen` | 觸控 IC（Novatek NT36672A）韌體。 |
| `buffyboard`（buffybox 3.6.0-r2） | 螢幕鍵盤，加了兩個修正：getty drop-in 改用 `pkill` 送訊號；熄屏時只有觸碰才喚醒，打字不會誤喚醒。 |
| `postmarketos-ui-buffyboard`（4-r2） | Console UI 套件，修了 systemd unit。 |
| `networkmanager`（99991.58.0-r3） | 修 `nm-initrd-generator` 在 POSIX sh 下的錯誤。 |

`device-xiaomi-begonia` 裝進系統的檔案：

| 檔案 | 作用 |
| --- | --- |
| `/usr/libexec/mediatek-wifi`、`mediatek-wifi.service` | 開機時啟動廠商 WMT 驅動並打開 Wi-Fi（MediaTek CONNSYS 需要先寫 `/dev/wmtWifi`）。 |
| `/usr/lib/NetworkManager/conf.d/mediatek-wifi-unmanaged.conf` | Wi-Fi 啟動前讓 NetworkManager 先不管理介面。 |
| `/usr/lib/NetworkManager/conf.d/60-begonia-wifi-powersave.conf` | 預設開 Wi-Fi 省電。 |
| `/usr/lib/udev/rules.d/60-begonia-usb-runtime-pm.rules` | 沒接 USB 裝置時讓 USB 控制器進入省電。 |
| `/usr/lib/udev/rules.d/99-begonia-iio-sensor-proxy.rules` | 光感只用 TSL2591，STK3332 只當距離感測器。 |
| `/usr/lib/systemd/system.conf.d/90-begonia-watchdog.conf` | 由 systemd 餵硬體看門狗（30 秒）。 |
| `/usr/lib/sysctl.d/90-begonia-recovery.conf` | kernel oops 後 10 秒自動重開（`panic_on_oops=1`），oops 內容保留在 ramoops。 |
| `/usr/share/alsa/ucm2/MediaTek/mt6785-begonia/` | 音效 UCM：喇叭（TFA9874）、耳機、麥克風路由。 |
| `/usr/bin/reboot-bootloader` | 重開進 fastboot。 |
| `/boot/empty.dtbo` | bootloader 需要的空 dtbo（放進 boot.img 的 recovery_dtbo）。 |
| kernel 參數 | `fbcon=font:TER16x32 consoleblank=300 mem_sleep_default=s2idle`：大字型主控台、5 分鐘無操作熄屏、休眠用 s2idle。 |

## 2. 設定 begonia 套件庫

本專案的套件放在 GitHub Pages 上的簽章套件庫 `https://eyesblue.github.io/begonia-linux/apk`。這個套件庫**不加標籤**，用法和 postmarketOS 的 nightly 套件庫相同：`device-xiaomi-begonia`（7-r29 起）自己把套件庫網址寫在 `/usr/lib/apk/repositories.d/90-begonia.list`，公鑰放在 `/usr/lib/apk/keys/`。v0.1.0 之後的映像，以及用本專案配方自行建置的系統，都不需要另外設定。

更新全部套件（包含本專案的 kernel、裝置套件與修補過的官方套件）：

```sh
sudo apk update && sudo apk upgrade
```

`sudo begonia-upgrade`（登入時會提示）做同樣的事，另外會把 v0.1.0 的舊設定轉成新的做法。Kernel 與裝置套件更新時會重寫 `boot` 分割區，請接著電源，完成後重開機。

### v0.1.0 映像：轉換一次設定

v0.1.0 的套件庫是加了 `@begonia` 標籤的一行（`/etc/apk/repositories.d/begonia.list`），world 也可能有 `名稱@begonia`。先用舊設定把裝置套件升到 7-r29 以上，再由 `begonia-upgrade` 移除舊設定並更新全部套件：

```sh
sudo apk update && sudo apk add -u device-xiaomi-begonia@begonia && sudo begonia-upgrade
```

`-u` 不能省略：沒有 `-u` 時，apk 不會升級已經安裝的套件。完成後 `/etc/apk/repositories.d/begonia.list` 會被刪除，`grep @begonia /etc/apk/world` 沒有輸出，v0.1.0 的 PulseAudio 17.0-r99 也會升到本專案目前的版本。

### 沒有本專案裝置套件時手動設定

在手機上（主控台或 SSH）執行：

1. **連上網路**：`nmcli device wifi connect "<SSID>" --ask`，再用 `ping -c 3 eyesblue.github.io` 確認。
2. **加入簽章公鑰**：

   ```sh
   sudo wget -O /etc/apk/keys/pmos@local-6b0d38fc.rsa.pub \
     https://eyesblue.github.io/begonia-linux/apk/pmos@local-6b0d38fc.rsa.pub
   ```
3. **加入套件庫**：

   ```sh
   echo "https://eyesblue.github.io/begonia-linux/apk" | sudo tee /etc/apk/repositories.d/begonia.list
   ```
4. **更新索引**：`sudo apk update`。輸出要包含 `eyesblue.github.io/begonia-linux/apk`，而且不能出現 `UNTRUSTED signature`。

## 3. 選裝套件

### 安裝與移除

```sh
sudo apk add <套件名稱>          # 安裝
apk info -v <套件名稱>           # 查看已安裝的版本
sudo apk del <套件名稱>          # 移除
```

本專案的套件和官方套件一樣，直接用名稱安裝；需要的子套件（install_if）會自動一起裝上。

### 套件一覽

| 套件 | 作用 | 安裝指令 |
| --- | --- | --- |
| **Xfce 桌面**：`postmarketos-ui-xfce4`、`xf86-input-libinput` | 以 Xorg＋LightDM 執行的 Xfce 桌面。`device-xiaomi-begonia-x11`（Xorg 的顯示卡設定：開機畫面由 simpledrm 接手後，`mediatek-drm` 變成 card1）與 `pulseaudio-utils-x11` 會自動一起裝上。`xf86-input-libinput` 一定要裝，否則觸控在 X 裡沒有反應。安裝後切換開機目標，見下節。 | `sudo apk add postmarketos-ui-xfce4 xf86-input-libinput` |
| `device-xiaomi-begonia-xfce4` | Xfce 觸控對齊與可開關的自動轉向：觸控一直以 `xinput` 跟著畫面方向對齊；依手機方向自動轉螢幕（iio-sensor-proxy 讀加速度計、XRandR 轉畫面）**預設關閉**，用 `begonia-autorotate on`／`off`／`status` 開關（各帳號自己的 `~/.config/begonia/autorotate`，不用 sudo；從 SSH 執行 `on` 只存設定，下次登入 Xfce 才生效）。7-r35 起。**選裝**，不會自動安裝；會一併安裝 python3 與 iio-sensor-proxy（約 38 MiB）。不裝就固定直向。 | `sudo apk add device-xiaomi-begonia-xfce4` |
| `onboard` | Xfce 的螢幕鍵盤。Alpine 官方 1.4.4.6-r0 起已含 udev 事件 GIL 當掉的修正，本專案不再另外提供。 | `sudo apk add onboard` |
| 藍牙工具：`bluez`、`bluez-btmgmt` | 藍牙配對與管理（`bluetoothctl`）。`networkmanager-bluetooth`（藍牙網路）與 `pulseaudio-bluez`（藍牙耳機 A2DP）會自動一起裝上。 | `sudo apk add bluez bluez-btmgmt` |
| 感測器服務：`iio-sensor-proxy` | 加速度計、光感、距離、磁力計，提供給桌面環境使用；`monitor-sensor` 可查看讀值。 | `sudo apk add iio-sensor-proxy` |
| 中文輸入：`fcitx5`、`fcitx5-chewing`、`font-noto-cjk` | Xfce 下的注音輸入與中文字型。 | `sudo apk add fcitx5 fcitx5-chewing fcitx5-gtk font-noto-cjk` |

### 修補過的官方套件

本專案修補了四個官方套件，放在同一個套件庫，版號照 pmaports 的 fork 慣例：

| 套件 | 本專案版本（官方版本） | 修正內容 | 版號規則 |
| --- | --- | --- | --- |
| PulseAudio | 999917.0-r0（Alpine 17.0-r11） | 藍牙模組監聽 upower 的 D-Bus 訊號，登出時讓 PulseAudio 中止 | 從 Alpine fork，pkgver 加 `9999` 前綴（pmaports `temp/`、`extra-repos/systemd/` 的做法），一定比 Alpine 版新 |
| NetworkManager | 99991.58.0-r3（pmOS r2） | `nm-initrd-generator` 改用 POSIX sh 執行 | pmOS 本身已是 `9999` 前綴的 fork；本專案在 pmOS 的 pkgrel 上加一 |
| buffybox（`buffyboard`） | 3.6.0-r2（r0） | buffyboard 的 getty 與觸控喚醒修正 | pmaports 套件，pkgrel 遞增 |
| `postmarketos-ui-buffyboard` | 4-r2（r0） | systemd unit 修正、getty drop-in | pmaports 套件，pkgrel 遞增 |

- 這些版本會蓋過官方版本。官方套件更新時（新版本或重新編譯），本專案要把修補重新套上、重新編譯並發布；在那之前，手機會停在本專案的版本。這是 postmarketOS 對 fork 的做法，發布步驟見 [RELEASE.md](RELEASE.md)。
- 修正也要送上游。上游收錄並發布後，本專案就移除這個 fork。移除後請執行一次 `sudo apk upgrade -a`：`-a` 會把不在任何套件庫裡的套件換回套件庫裡的版本，否則 `9999` 前綴的舊版會一直留著。
- 調查與實測紀錄見 [docs/30](30-套件庫標籤與修正包更新-2026-12-09.md)。

### 安裝 Xfce 後切換開機目標

```sh
sudo systemctl set-default graphical.target       # 開機進 Xfce（LightDM 登入畫面）
sudo systemctl set-default multi-user.target      # 改回文字主控台
```

改完重開機生效。Xfce 下的電源鍵也是短按熄屏／亮屏、長按 4 秒關機。

### 切換面板版本

刷錯面板版本、需要換成另一個 DTB 時：

```sh
sudo apk add device-xiaomi-begonia-kernel-tianma   # 或 -kernel-csot
```

安裝時會自動移除另一個並重寫 boot 分割區，完成後重開機。

## 4. 不建議的做法

- **不要只換 kernel 映像不換模組**：Image 與模組必須來自同一次建置。
- **不要改 `deviceinfo_flash_offset_kernel`**：改過的版本開不了機，見 [移植問題：開機](porting/BOOT.md)。
- 想在手機上放自己的腳本或服務，請放在 `/usr/local` 或 `/etc`，不要改套件安裝的檔案；套件升級時會被覆蓋。
