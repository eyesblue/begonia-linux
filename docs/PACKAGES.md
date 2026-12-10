# 套件說明與選裝套件

[English](PACKAGES.en.md) · [回首頁](../README.zh-TW.md)

預製映像只提供**文字主控台（Console）**：開機後是 Linux 文字介面，搭配 buffyboard 螢幕鍵盤，可以觸控輸入。本頁說明：

1. [映像內建了哪些本專案套件](#1-映像內建的本專案套件)
2. [怎麼設定 `@begonia` 套件庫](#2-設定-begonia-套件庫)（安裝選裝套件與日後更新都需要）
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

## 2. 設定 `@begonia` 套件庫

本專案的套件（較新的 kernel、裝置套件、選裝套件）放在 GitHub Pages 上的簽章套件庫。2026-12 之後的預製映像已預先設定好；自行建置或較舊的映像，依下列步驟設定一次。

在手機上（主控台或 SSH）執行：

1. **連上網路**：`nmcli device wifi connect "<SSID>" --ask`，再用 `ping -c 3 eyesblue.github.io` 確認。
2. **加入簽章公鑰**（只需一次）：

   ```sh
   sudo wget -O /etc/apk/keys/pmos@local-6b0d38fc.rsa.pub \
     https://eyesblue.github.io/begonia-linux/apk/pmos@local-6b0d38fc.rsa.pub
   ```
3. **加入套件庫**（只需一次）：

   ```sh
   sudo mkdir -p /etc/apk/repositories.d
   echo "@begonia https://eyesblue.github.io/begonia-linux/apk" | sudo tee /etc/apk/repositories.d/begonia.list
   ```

   這是加標籤的套件庫：apk 只在套件名稱後寫 `@begonia` 時才會從這裡取用，**不會自動帶入裡面的子套件**（install_if）。要用的子套件請明確寫出，見第 3 節的 X11 與藍牙提醒。
4. **更新索引**：`sudo apk update`。輸出要包含 `eyesblue.github.io/begonia-linux/apk`，而且不能出現 `UNTRUSTED signature`。

之後更新全部套件（包含 `@begonia` 的修正包）：

```sh
sudo begonia-upgrade
```

`begonia-upgrade` 由 `device-xiaomi-begonia` 7-r27 起提供，登入時也會提示。它會把已安裝、而且 `@begonia` 套件庫有提供的套件，在 world 裡改寫成 `名稱@begonia`，再執行 `apk upgrade`。只用 `sudo apk upgrade` 的話，world 裡沒有標籤的套件（例如 v0.1.0 映像內建的 device、kernel）不會升到套件庫裡的新版，原因見 [docs/30](30-套件庫標籤與修正包更新-2026-12-09.md)。

v0.1.0 之後的映像已把這些套件預先以 `@begonia` 寫進 world，`sudo apk update && sudo apk upgrade` 也會更新；`begonia-upgrade` 可順便補上之後新裝的套件。

v0.1.0 映像還沒有這個指令，先執行一次：

```sh
sudo apk update && sudo apk add device-xiaomi-begonia@begonia && sudo begonia-upgrade
```

Kernel 與裝置套件更新時會重寫 `boot` 分割區，請接著電源，完成後重開機。

## 3. 選裝套件

### 安裝與移除

```sh
sudo apk add <套件名稱>          # 安裝
apk info -v <套件名稱>           # 查看已安裝的版本
sudo apk del <套件名稱>          # 移除
```

本專案維護的套件要在名稱後加 `@begonia`（例如 `pulseaudio@begonia`），apk 才會從本專案的套件庫取用；其他套件直接來自 Nura／Alpine 官方套件庫。

> [!IMPORTANT]
> **要使用 X11（Xfce），務必連同下列選裝套件一起安裝，否則無法正常執行**：
>
> ```sh
> sudo apk add postmarketos-ui-xfce4 xf86-input-libinput device-xiaomi-begonia-x11@begonia pulseaudio-utils-x11@begonia
> ```
>
> v0.1.0 之後的映像已預裝 `-x11` 與 `pulseaudio-utils-x11`，指令裡照寫也沒關係。想讓畫面隨手機方向旋轉，再加裝 `device-xiaomi-begonia-xfce4@begonia`（見下表）。
>
> apk 不會從加標籤的套件庫自動帶入子套件；少了 `device-xiaomi-begonia-x11@begonia`，Xorg 會因「Cannot run in framebuffer mode」起不來，畫面停在空白的 tty7，電源鍵看起來也沒反應。藍牙同理：`sudo apk add bluez networkmanager-bluetooth@begonia pulseaudio-bluez@begonia`。

### 套件一覽

| 套件 | 作用 | 安裝指令 |
| --- | --- | --- |
| **Xfce 桌面**：`postmarketos-ui-xfce4`、`xf86-input-libinput` | 以 Xorg＋LightDM 執行的 Xfce 桌面。必須連同 `device-xiaomi-begonia-x11@begonia`（DRM 節點設定，必要）、`pulseaudio-utils-x11@begonia`（X 工作階段音效整合）一起安裝，見上方提醒；自動旋轉另裝下方 `-xfce4`。`xf86-input-libinput` 一定要裝，否則觸控在 X 裡沒有反應。 | `sudo apk add postmarketos-ui-xfce4 xf86-input-libinput device-xiaomi-begonia-x11@begonia pulseaudio-utils-x11@begonia` |
| `device-xiaomi-begonia-x11@begonia` | 讓 Xorg 用正確的顯示卡：開機畫面由 simpledrm 接手後，`mediatek-drm` 變成 card1、`panfrost` 是 card0，需要指定 modesetting 與 GPU 節點。**使用 X11 必裝**，不會自動安裝；v0.1.0 之後的映像已預裝。 | 見 Xfce 列 |
| `device-xiaomi-begonia-xfce4@begonia` | Xfce 畫面與觸控跟著手機方向旋轉：透過 iio-sensor-proxy 讀加速度計，用 XRandR 轉畫面、`xinput` 重新對應觸控。**選裝**，想要畫面隨方向旋轉才裝；會一併安裝 python3 與 iio-sensor-proxy（約 38 MiB）。不裝就固定直向。 | `sudo apk add device-xiaomi-begonia-xfce4@begonia` |
| `onboard` | Xfce 的螢幕鍵盤。Alpine 官方 1.4.4.6-r0 起已含 udev 事件 GIL 當掉的修正，本專案不再另外提供。曾以 `onboard@begonia` 安裝的請執行一次右列指令改回官方版。 | `sudo apk add onboard` |
| `pulseaudio@begonia`（17.0-r99） | 音效伺服器。官方版在登出時會中止（abort），本專案版移除了造成問題的 bluetooth upower D-Bus 監聽。Xfce 的音量控制與藍牙耳機（A2DP）需要它。 | `sudo apk add pulseaudio@begonia pulseaudio-bluez@begonia` |
| 藍牙工具：`bluez`、`bluez-btmgmt` ＋ `networkmanager-bluetooth@begonia`、`pulseaudio-bluez@begonia` | 藍牙配對與管理（`bluetoothctl`）、藍牙網路與藍牙耳機；兩個 `@begonia` 子套件不會自動安裝。 | `sudo apk add bluez networkmanager-bluetooth@begonia pulseaudio-bluez@begonia` |
| 感測器服務：`iio-sensor-proxy` | 加速度計、光感、距離、磁力計，提供給桌面環境使用；`monitor-sensor` 可查看讀值。 | `sudo apk add iio-sensor-proxy` |
| 中文輸入：`fcitx5`、`fcitx5-chewing`、`font-noto-cjk` | Xfce 下的注音輸入與中文字型。 | `sudo apk add fcitx5 fcitx5-chewing fcitx5-gtk font-noto-cjk` |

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
