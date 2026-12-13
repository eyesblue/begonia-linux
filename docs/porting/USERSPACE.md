# 使用者空間：Console、UI 與服務

[回移植文件索引](README.md)

本頁涵蓋預製映像的文字主控台（`postmarketos-ui-buffyboard`）、選裝的 Xfce 桌面、本專案自己寫的使用者空間機制與清查結果、「修正要寫回 pmaports」的原則，以及與 ZenFone 5Z（Z01R）共用使用者空間的評估。
電源鍵在 kernel 端的驅動與 keyd 設定細節見 [觸控、按鍵與感測器](INPUT-SENSORS.md) 的 KEY-01～04。

目前版本：`device-xiaomi-begonia` 7-r29（`-buffyboard`、`-x11`、`-xfce4` 子套件）、buffybox 3.6.0-r2、`postmarketos-ui-buffyboard` 4-r2；onboard 已改回 Alpine 官方 1.4.4.6-r0（UI-15）。

## 現況一覽

| 功能 | 狀態 | 相關補丁／套件 | 最後驗證 |
| --- | --- | --- | --- |
| Console 螢幕鍵盤（buffyboard） | ✅ 可用 | `postmarketos-ui-buffyboard` 4-r2、buffybox 3.6.0-r2（`buffyboard-systemd` 子套件） | docs/12 執行結果；docs/26 熱插拔驗證 |
| Console 字型 16×32 | ✅ 可用 | kernel `CONFIG_FONT_TER16x32`、cmdline `fbcon=font:TER16x32` | kernel 7.1-r21、device 7-r7 |
| Console 自動熄屏 5 分鐘 | ✅ 可用 | cmdline `consoleblank=300` | docs/12 實測 |
| Console 電源鍵熄／亮屏、長按關機 | ✅ 可用 | keyd、`device-xiaomi-begonia-buffyboard` | 7.4_rc5-r0 在場 |
| 熄屏後觸碰只喚醒不打字 | ✅ 可用 | buffybox 3.6.0-r2 | docs/14 |
| 非電源鍵喚醒後重畫鍵盤（console-unblank-watch） | ✅ 可用（自寫輪詢，待上游） | `device-xiaomi-begonia-buffyboard` | device 7-r12 |
| 喚醒時鍵盤區短暫閃一下 | 🚫 不做 | — | docs/07 |
| Xfce 桌面（選裝） | ✅ 可用 | `postmarketos-ui-xfce4`、`xf86-input-libinput`、`device-xiaomi-begonia-x11`、`pulseaudio-utils-x11`（後兩者 v0.1.0 之後的映像預裝） | 7.4_rc5-r0 在場 |
| Xfce 自動旋轉＋觸控對齊 | ✅ 可用（自動轉向預設關閉，`begonia-autorotate` 開關，7-r35；選裝，不預裝） | `device-xiaomi-begonia-xfce4`（7-r19 起） | 7-r35 在場（2026-12-13） |
| Xfce 電源鍵／DPMS | ✅ 可用 | `console-power-key`（xset） | docs/07；vblank 逾時 7.3.7-r16 修 |
| Xfce 螢幕鍵盤 onboard | ✅ 可用 | Alpine 官方 `onboard` 1.4.4.6-r0（上游已修，`temp/onboard` 已移除） | UI-15 |
| 使用者自裝測試工具（RustDesk 等） | 🚫 不放進發布映像 | — | docs/29 |
| 「越來越慢」回報與 journal 大小 | ✅ 已診斷 | 見 UI-19 | docs/11、14 |
| 系統日誌大量寫入快閃記憶體 | ✅ 已修正（日誌預設只存記憶體，7-r36） | 見 UI-22 | docs/32 第 13 節 |
| 首次開機 plymouthd 結束時 SIGSEGV | 🚫 維持原狀（上游 plymouth bug，無功能影響） | 見 UI-20 | 2026-12-09 v0.1.0 實機 |
| 登入提示與套件更新 | ✅ 可用 | `begonia-upgrade`、`/etc/profile.d/begonia-update-hint.sh`（7-r27）；7-r29 起套件庫不加標籤，設定由套件提供 | UI-21 |

## 硬體與驅動

使用者空間相關的系統元件：

| 元件 | 說明 |
| --- | --- |
| framebuffer console | mediatek-drm 的 fbdev（`/dev/fb0`）＋ fbcon。熄屏時 DSI DPMS 變 Off、背光 `bl_power=4`。 |
| DRM 節點 | kernel 7.3.7-r5 起 simpledrm 先接手開機畫面，`mediatek-drm` 變 `card1`、`panfrost` 變 `card0`（見 UI-12）。 |
| 輸入裝置 | 觸控 `spi1.0`（`ID_INPUT_TOUCHSCREEN=1`）；電源鍵／音量鍵 `0001:0001` 被 keyd 獨占後由 keyd 的虛擬裝置送出。 |
| 顯示輸出名稱 | X 下為 `DSI-1`。 |
| 感測器服務 | iio-sensor-proxy（選裝；Xfce 子套件會帶入）。 |

## 問題與解法

### UI-01 Console 介面沒有螢幕鍵盤

| 項目 | 內容 |
| --- | --- |
| 症狀 | Nura 的 `console` 介面不含螢幕鍵盤，手機沒有實體鍵盤無法登入。 |
| 根因 | console UI 的設計。 |
| 解法 | 改用官方 `postmarketos-ui-buffyboard` 與 `postmarketos-ui-buffyboard-systemd`（`buffyboard.service`）；VM 的 pmbootstrap 設定改 `ui = buffyboard`。沒有新增自製服務。 |
| 補丁／套件 | pmOS 官方套件 |
| 上游查證 | pmOS 官方 UI 套件。 |
| 驗證 | 實機鍵盤顯示、觸控可打字。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/03](../03-WiFi與OTG最小整合-2026-11-30.md)「介面與連線設定」 |

### UI-02 虛擬鍵盤看不到，按到才出現（buffyboard 打包修正）

| 項目 | 內容 |
| --- | --- |
| 症狀 | tty1 一直是全螢幕 73 列，console 輸出和重繪蓋掉鍵盤，按到鍵盤區才短暫出現。 |
| 根因 | buffyboard 只在收到 `SIGUSR1` 或切 VT 時，才把 console 縮到鍵盤上方（`bb_terminal_shrink_current()`，`TIOCSWINSZ`）並重畫鍵盤。上游 buffybox 用 `getty-buffyboard.conf`（getty 的 `ExecStartPost` 送 `SIGUSR1`）觸發，但 pmaports `main/buffybox` 沒把 systemd 檔放進 buffyboard 子套件，手機上沒有這個 drop-in。另外上游 drop-in 用 `/usr/bin/kill -s SIGUSR1 buffyboard`，在 Alpine 無效（busybox kill 只收 PID，沒有 util-linux kill）。 |
| 解法 | 演進：(1) 先在 `rootfs-local/` 放 `buffyboard.service.d/resize.conf`、`getty@tty1.service.d/buffyboard.conf`；(2) `postmarketos-ui-buffyboard` 4-r1（docs/11）把上游 drop-in 裝成 `getty@tty1.service.d/buffyboard.conf`、移除 `PIDFile=`（見 UI-03）、buffyboard 啟動 2 秒後補送一次 `SIGUSR1`（getty@tty1 比 buffyboard 先啟動，getty 送的信號太早）；(3) docs/12 清查後改成修上游打包：`buffybox` 3.6.0-r1 新增 `buffyboard-systemd` 子套件（`install_if` buffyboard＋systemd）安裝上游 `getty@.service.d/buffyboard.conf`，附補丁改成 `pkill -USR1 -x buffyboard`；`postmarketos-ui-buffyboard` 4-r2 移除自己複製的那份。 |
| 補丁／套件 | buffybox 3.6.0-r1（之後 r2）、`postmarketos-ui-buffyboard` 4-r1 → 4-r2 |
| 上游查證 | buffybox 3.6.0 原始碼（`buffyboard/main.c`、`terminal.c`、`getty-buffyboard.conf`）、buffybox main（`07e04ac4`）、pmaports main（`c8038f7c43`，2026-12-01 仍未修，無相關 MR）。 |
| 驗證 | 重開機後 tty1 為 48×67（鍵盤上方），鍵盤開機即顯示；r8 上無卡住的 unit。 |
| 狀態 | 已解決（未推送上游；`kill` 問題與子套件待回報 pmaports／buffybox，需使用者同意） |
| 原始紀錄 | [docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)、[docs/11](../11-已知問題修正-2026-12-01.md) 第 4 節、[docs/12](../12-自寫機制清查-2026-12-01.md) |

### UI-03 `buffyboard.service` 卡在 activating（PIDFile）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 加上 `ExecStartPost` 後，`buffyboard.service` 一直停在 activating。 |
| 根因 | unit 設 `PIDFile=/run/buffyboard.pid`，但 buffyboard 不寫 PID 檔。 |
| 解法 | `postmarketos-ui-buffyboard` 4-r1 移除 `PIDFile`。 |
| 補丁／套件 | `postmarketos-ui-buffyboard` 4-r1（之後 4-r2） |
| 上游查證 | 上游 pmaports `main`（`c8038f7c43`）仍是舊的；docs/12 確認沒有相關 MR，保留並準備寫成上游 MR。 |
| 驗證 | r8 上 4-r1 鍵盤開機即顯示，沒有卡住的 unit。 |
| 狀態 | 已解決（待送上游 MR，需使用者同意） |
| 原始紀錄 | [docs/11](../11-已知問題修正-2026-12-01.md) 第 4 節、[docs/12](../12-自寫機制清查-2026-12-01.md)「保留」 |

### UI-04 Console 字型變回 8×16

| 項目 | 內容 |
| --- | --- |
| 症狀 | 改由套件產生 boot.img 後字型回到 8×16；`systemd-vconsole-setup` 顯示 "All allocated virtual consoles are busy" 而略過字型。 |
| 根因 | 6.16 測試時靠手動 boot.img 的 `vconsole.font=`；開機時 plymouth 佔住 tty1。 |
| 解法 | 早期：`console-local.service` 用 `setfont -C /dev/tty1`（`/etc/vconsole.conf`：`ter-v32n`）。docs/12 清查後改上游做法：kernel `CONFIG_FONTS=y`、`CONFIG_FONT_TER16x32=y`，device `kernel-cmdline.conf` 加 `fbcon=font:TER16x32`，在 plymouth 之前就生效；移除 setfont 與 `rootfs-local/etc/vconsole.conf`。 |
| 補丁／套件 | kernel 7.1-r21、device 7-r7 |
| 上游查證 | pmaports pinephonepro、beepy、dior 等裝置的做法。 |
| 驗證 | 使用者確認 16×32 可以；`/proc/cmdline` 確認，鍵盤與 tty1 48×67 正常。TER16x32 與 ter-v32n 的外觀比較結果未記錄。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)「2026-12-01 改用上游做法」、[docs/12](../12-自寫機制清查-2026-12-01.md) |

### UI-05 Console 自動熄屏

| 項目 | 內容 |
| --- | --- |
| 症狀 | 一開始以為螢幕不會自動關。 |
| 根因 | 當時誤判為 `consoleblank` 預設 0。postmarketos-base 的 `/etc/issue` 其實含 `\033[9;5]`（5 分鐘），但此機的 agetty（util-linux 2.42.4）預設不讀 `/etc/issue`（要 `--issue-file`），所以序列沒被印出、沒生效（docs/13 實測）。 |
| 解法 | 早期 `console-local` 用 `setterm --blank 1`（1 分鐘）；docs/12 清查後移除，改用核心參數 `consoleblank=300`（與上游原意 5 分鐘相同）。 |
| 補丁／套件 | device `kernel-cmdline.conf`：`consoleblank=300` |
| 上游查證 | postmarketos-base `/etc/issue`；agetty 行為實測。 |
| 驗證 | 實測 300；1 分鐘時期：DPMS Off、`bl_power=4`。 |
| 狀態 | 已解決（agetty 不印 `/etc/issue` 待回報上游） |
| 原始紀錄 | [docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)、[docs/12](../12-自寫機制清查-2026-12-01.md)「執行結果」、[docs/13](../13-硬體盤點-2026-12-01.md)「已知問題」 |

### UI-06 電源鍵熄屏與核心 console 熄屏行為

| 項目 | 內容 |
| --- | --- |
| 症狀 | Console 下電源鍵沒反應（詳見 [INPUT-SENSORS.md](INPUT-SENSORS.md) KEY-02）。 |
| 根因 | logind `HandlePowerKey=ignore`，console UI 沒人處理。 |
| 解法 | keyd 獨占按鍵，執行 `console-power-key`：DPMS On 時 `setterm --blank force`；否則 `poke` 點亮（`setterm` 返回時 fbcon 已同步重繪完畢），再立即送 `SIGUSR1` 讓 buffyboard 重畫。需要知道的核心行為：`setterm --blank`（自動熄屏）會讓 DSI DPMS 變 Off、背光 `bl_power=4`；`setterm --blank force`（電源鍵熄屏）會讓核心忽略輸入，只有自動熄屏可被觸控等輸入喚醒。 |
| 補丁／套件 | `device-xiaomi-begonia-buffyboard` |
| 上游查證 | pmaports 沒有 console UI 電源鍵處理。 |
| 驗證 | 7.1-r4 使用者確認；docs/23、docs/29 到場通過。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)「上游搜尋」「設定內容」 |

### UI-07 喚醒時鍵盤區短暫閃一下

| 項目 | 內容 |
| --- | --- |
| 症狀 | 電源鍵喚醒時短暫一閃：面板先顯示舊畫面、fbcon 重繪清掉鍵盤區、buffyboard 再畫回來。 |
| 根因 | fbcon 喚醒時會清掉 console 以外的區域。 |
| 解法 | 根除需改 kernel；使用者接受，不處理。 |
| 補丁／套件 | — |
| 上游查證 | — |
| 驗證 | — |
| 狀態 | 使用者決定不做 |
| 原始紀錄 | [docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)「設定內容」「實機結果」 |

### UI-08 觸控／藍牙滑鼠喚醒後鍵盤被蓋掉（console-unblank-watch）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 自動熄屏後，核心對任何鍵盤類事件（觸控、藍牙滑鼠 M585／M590 點擊）都會自動點亮，但只有電源鍵腳本會叫 buffyboard 重畫，鍵盤被 fbcon 蓋掉。 |
| 根因 | 核心自動 unblank 不會通知 buffyboard；buffybox 不處理 unblank。 |
| 解法 | `console-unblank-watch`（2026-12-01）：每秒讀 DSI connector 的 `dpms`，Off→On 時送 `SIGUSR1` 給 buffyboard。`dpms` 屬性不能 poll，只能輪詢。最初放 `rootfs-local/`；device 7-r12 移進 `-buffyboard` 子套件（`/usr/libexec/console-unblank-watch`、`/usr/lib/systemd/system/` 的 service，preset 啟用）。 |
| 補丁／套件 | `device-xiaomi-begonia-buffyboard`（7-r12 起） |
| 上游查證 | buffybox 3.6.0 與 main 沒有 unblank 處理。docs/12 決定保留，建議向 buffybox 提「收到 `VT_EVENT_UNBLANK` 就重畫」，上游有了再移除。 |
| 驗證 | 藍牙滑鼠點擊喚醒後 1 秒內送出 `SIGUSR1`；7-r12 安裝後服務正常啟動。 |
| 狀態 | 已解決（自寫輪詢，待回饋上游） |
| 原始紀錄 | [docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)「設定內容」、[docs/12](../12-自寫機制清查-2026-12-01.md)「保留」「寫回套件」 |

### UI-09 自動熄屏後觸碰喚醒會多打一個字

| 項目 | 內容 |
| --- | --- |
| 症狀 | 熄屏時點觸控，螢幕醒來的同時也輸入了一個字。 |
| 根因 | buffyboard 不知道 console 已熄屏，觸控照樣轉成按鍵。docs/11 時判為「要改 buffyboard 或 keyd，影響小」而暫緩。 |
| 解法 | buffybox 3.6.0-r2 補丁：用 `ioctl(TIOCLINUX, TIOCL_BLANKEDSCREEN)` 查熄屏，熄屏時改送鍵盤配置中第一個修飾鍵（Ctrl）的按下／放開，只喚醒不輸入。 |
| 補丁／套件 | buffybox 3.6.0-r2 |
| 上游查證 | 上游 buffybox 沒有相關處理（列入待回饋清單）。 |
| 驗證 | 用 `consoleblank` 計時熄屏後注入觸控：第一次點擊只喚醒、tty1 無新字；再點才輸入。 |
| 狀態 | 已解決（未推送上游） |
| 原始紀錄 | [docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)「已知限制」、[docs/11](../11-已知問題修正-2026-12-01.md)「沒有處理的」、[docs/14](../14-已知問題第二輪-2026-12-01.md)「觸碰喚醒多送一個字」 |

### UI-10 console-local／rootfs-local 與「修正要寫回 pmaports」

| 項目 | 內容 |
| --- | --- |
| 症狀 | 初期的 console 設定放在 repo `rootfs-local/`，依原路徑複製到手機，不在任何套件裡；重裝或釋出映像就會遺失。 |
| 根因 | 開發初期先求能動。 |
| 解法 | 原則（2026-12-04 起）：**手機上的修正都要進 pmaports 套件，準備連同 kernel 一起釋出**。演進：`console-local.service`（setfont、`setterm --blank 1`、背光設最大）逐項被上游做法取代（字型 UI-04、熄屏 UI-05、背光由 kernel 7.1-r27 補丁 0030 固定 `lm36274-backlight.0`），7.1-r27 後完全移除。之後以 `apk audit` 與 `/usr/local`、`/etc/systemd/system` 清點，device 7-r12 寫回：`/etc/systemd/system.conf.d/50-watchdog.conf` → `/usr/lib/systemd/system.conf.d/90-begonia-watchdog.conf`（同 device-google-gru，主套件）；`/usr/local/bin/fastboot` → `/usr/bin/reboot-bootloader`（避開 android-tools 的 `fastboot` 檔名，主套件）；`console-power-key`、keyd 設定、`console-unblank-watch` → `-buffyboard` 子套件。手動版本封存在手機 `/root/handfixes-20261204.tar` 與 Mac `local/backups/handfixes-20261204.tar`（sha256 `ae70d85c…`），repo `rootfs-local/` 對應檔已移除。 |
| 補丁／套件 | device-xiaomi-begonia 7-r12，repo `pmaports-patches/linux-7.3/0010` |
| 上游查證 | device-google-gru（watchdog drop-in）、device-oneplus-enchilada（preset 慣例）。 |
| 驗證 | 安裝後檔案皆屬套件；keyd、console-unblank-watch 啟動；`RuntimeWatchdogUSec` 30s。 |
| 狀態 | 已解決。未進套件的兩項：`/etc/fstab` 的 `/boot` fsck 欄位 2（fstab 由 pmbootstrap 安裝時產生，device 套件無法提供，需改 pmbootstrap，未做）；`rustdesk-prelogin`、`rustdesk-focus-fix`（見 UI-17，使用者自裝、不釋出）。 |
| 原始紀錄 | [docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)、[docs/12](../12-自寫機制清查-2026-12-01.md)「寫回套件」 |

### UI-11 自寫機制清查（docs/12）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 依 AGENTS.md「上游優先」原則，需逐項確認自寫的 kernel 補丁、device 套件、`rootfs-local/`、pmaports 打包修改有沒有上游可替代。 |
| 根因 | — |
| 解法 | 2026-12-01 逐項查證後的決定（下表），「可改用上游」五項同日完成（kernel 7.1-r21、device 7-r7、buffybox 3.6.0-r1、ui-buffyboard 4-r2）。 |
| 補丁／套件 | 見下表 |
| 上游查證 | torvalds master 與 linux-next（7.4-rc5）、jic23/iio.git `testing`；郵件列表經 ratatoskr.run（lore 回 403）；mt6785-mainline（tags 7.1-r0、6.16.4-r0；branches 6.16、7.1、battery-downstream；MR !1、!2）；mt6768、mt6765；pmaports issue #709（openmttools）；pmaports main、buffybox 3.6.0 與 main（`07e04ac4`）、mirror apk 內容、systemd `backlight.c`、Alpine keyd；手機唯讀狀態。**未確認**：主旨用字不同的郵件系列可能漏掉。 |
| 驗證 | 五項改用上游的項目皆實機驗證。 |
| 狀態 | 已解決（清查完成） |
| 原始紀錄 | [docs/12](../12-自寫機制清查-2026-12-01.md) |

| 項目 | 決定 | 理由／做法 |
| --- | --- | --- |
| 0008 mt6359-auxadc scale | 改用上游 | backport iio.git `3032c3811a8b`；VBAT bit15 遮罩、IBAT 有號與 scale 留成新的 0009（詳見[電池頁](POWER.md)） |
| console 字型 setfont | 改用上游 | 核心 TER16x32＋`fbcon=font:TER16x32`（UI-04） |
| console 熄屏 `setterm --blank 1` | 改用上游 | `consoleblank=300`（UI-05） |
| buffyboard getty drop-in | 改用上游 | 修 `main/buffybox` 打包拆 `buffyboard-systemd`（UI-02） |
| device 套件 OpenRC 服務 | 依慣例重構 | 移到 `$pkgname-openrc` 子套件，systemd 用 preset（device 7-r7） |
| 0002 rtc reboot-mode、0017 binding | 保留 | 上游 nvmem 只開放 alarm 高位元組，不含 LK 讀的 RTC_PDN1；syscon-reboot-mode 不會觸發 RTC 寫入提交（詳見[開機頁](BOOT.md)） |
| 0003 vmodem always-on | 保留 | 板級 DT，與 `mt6358.dtsi` 做法一致；有 modem 驅動或 MD 電源域 supply 後再移除 |
| 0009／0012、0010、0011／0016 | 保留 | 上游無相同補丁；0011 用 notifier 而非 `power-supplies` 連結的偏離已記在 commit message（詳見[充電頁](POWER.md)） |
| Wi-Fi／藍牙／WMT（0004～0007、0013～0015、0019～0022） | 保留 | 主線沒有這一代 CONNSYS；MR !2 是唯一來源；btmtkuart 會和 vendor WMT 衝突 |
| 0021 | 保留 | 本身就是主線旗標 `MTK_SCPD_KEEP_DEFAULT_OFF` |
| NM unmanaged p2p0/ap0、modules-load.conf、bootmac | 保留 | 已是 pmOS 既有做法 |
| buffyboard.service 去 PIDFile、啟動後送 SIGUSR1 | 保留 | pmaports main 仍未修，改寫成上游 MR（UI-03） |
| `console-power-key`（keyd） | 保留 | pmOS 沒有 console UI 電源鍵處理；keyd 是 Alpine 套件且 `90-base.preset` 已預設啟用 |
| `console-unblank-watch` | 保留 | buffybox 不處理 unblank；上游有了再移除（UI-08） |
| 背光 ID_PATH | 更正記錄 | 背光名稱固定，會變的是 udev `ID_PATH`；根本修法在核心（之後由 0030 完成，詳見[顯示頁](DISPLAY.md)） |

### UI-12 Xfce 選裝：DRM 卡號互換與「有人從 ssh 裝了 Xfce」事件

| 項目 | 內容 |
| --- | --- |
| 症狀 | 2026-12-03 11:19～11:24 UTC 有人從 ssh 裝了 Xfce／lightdm／RustDesk、停掉 buffyboard、設 `graphical.target`；lightdm 起不來，螢幕停在空白 tty7、觸控無反應。Xorg 記錄 `no screens found`。 |
| 根因 | kernel 7.3.7-r5 起 simpledrm 先註冊佔 minor 0，`mediatek-drm` 變 `card1`；simpledrm 移除後 panfrost（約 6.7 s）拿到 `card0`。Xorg 把 `card0`（panfrost，沒有輸出）當主要裝置。 |
| 解法 | 當下 `chvt 1`＋啟動 buffyboard 恢復 console。使用者選擇改用 Xfce，device 7-r11 新增 `-x11` 子套件（`install_if` xorg-server），內容與 `soc-mediatek-mt8183` 的 `11-modesetting.conf`、`13-panfrost-swapped-dri-nodes.conf`（`kmsdev` `/dev/dri/card1`、`PrimaryGPU`、`AutoAddGPU off`）相同。注意 `card1` 是寫死的，前提是 simpledrm 先註冊。另外 X 裡觸控需要 `xf86-input-libinput`，否則沒反應（[PACKAGES.md](../PACKAGES.md)）。 |
| 補丁／套件 | device 7-r11 `-x11`，VM pmaports `101bf58720`，匯出 `pmaports-patches/linux-7.3/0006-…` |
| 上游查證 | pmaports `soc-mediatek-mt8183` 的 xorg.conf.d。 |
| 驗證 | 重開後 lightdm 自動啟動，Xorg `using drv /dev/dri/card1`、glamor 用 Mali-G76；使用者確認登入畫面與觸控可用。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/20](../20-開機黑屏-2026-12-03.md) 第十節 |

### UI-13 Xfce 下的電源鍵與 DPMS 熄屏

| 項目 | 內容 |
| --- | --- |
| 症狀 | 手機改成 Xfce＋lightdm（`graphical.target`）後，docs/07 為 console 設計的電源鍵／熄屏設定不適用：熄屏後按電源鍵要按很多次才亮；每次 X DPMS 切換都有一次 `vblank wait timed out`（`drm_atomic_connector_commit_dpms`）。 |
| 根因 | keyd 只執行 `console-power-key`，它只對 tty1 動作；X 的熄屏是 xfce4-power-manager 的 DPMS（電池 2 分鐘、接電 5 分鐘），不是系統休眠。vblank 逾時是顯示驅動問題。 |
| 解法 | `console-power-key` 作用中 VT 不是 tty1 時，以該 VT 的 Xorg `:N` 與 `-auth` 執行 `xset dpms force off／on`（2026-12-04，詳見 INPUT-SENSORS KEY-04）。vblank 逾時由 kernel 7.3.7-r16（0183／0195／0196）修正（詳見[顯示頁](DISPLAY.md)）。 |
| 補丁／套件 | `device-xiaomi-begonia-buffyboard` 的 `console-power-key`；kernel 7.3.7-r16 |
| 上游查證 | 見[顯示頁](DISPLAY.md)。 |
| 驗證 | `card1-DSI-1/dpms` Off→On→Off→On 正常；2026-12-06 r20 開機 6 小時 dmesg 沒有 vblank 逾時；docs/29 10 輪重開 vblank 逾時 0。 |
| 狀態 | 已解決；Xfce 熄屏時背光是否關閉，文件沒有明確結論（未確認） |
| 原始紀錄 | [docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)「XFCE 下電源鍵」、[docs/20](../20-開機黑屏-2026-12-03.md) 第十節、[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) 第一節 |

### UI-14 Xfce 自動旋轉與觸控對齊

| 項目 | 內容 |
| --- | --- |
| 症狀 | Xfce 本身沒有自動旋轉；手動旋轉後觸控不對齊。 |
| 根因 | Xfce 沒有這個功能（docs/22 註明只搜尋了 Alpine 的 rot8／autorotate／screenrotator 等名稱，未完整確認）。 |
| 解法 | device 7-r19 新增 `device-xiaomi-begonia-xfce4` 子套件（`install_if="device-xiaomi-begonia postmarketos-ui-xfce4"`，相依 iio-sensor-proxy、python3、xev、xinput、xrandr）。`/usr/libexec/begonia-x11-autorotate DSI-1 spi1.0` 由 `/etc/xdg/autostart/` 啟動：`monitor-sensor --accel` 方向改變 → `xrandr --output DSI-1 --rotate …`；`xev -root -event randr` 收到 RRScreenChangeNotify → `xinput map-to-output spi1.0 DSI-1`，所以 Xfce「顯示」設定手動旋轉時觸控也會對齊。合併 Z01R 的 `z01r-xfce-autorotate.py` 與 `z01r-xfce-touch-rotation.py`，軸向交給 kernel mount-matrix。 |
| 補丁／套件 | device 7-r19，pmaports `1e75695a41`，匯出 `pmaports-patches/linux-7.3/0022-…` |
| 上游查證 | Z01R 套件（實機套件清單、`@z01r` apk 庫、GitHub `eyesblue/z01r-linux` 分支 `z01r/pmaports-r27`）、Alpine rot8（不採用，見下）、iio-sensor-proxy。 |
| 驗證 | 使用者在場：四方向畫面跟轉、點擊正確；Xfce 設定手動旋轉後觸控正確；ssh 以 xrandr 轉 inverted／right／normal，觸控矩陣 1.5 秒內更新。docs/29 在 7.4 上再測通過。7-r35 開關版 2026-12-13 維護者實機測試自動轉向正常。 |
| 狀態 | 已解決。7-r35（2026-12-13）起比照 Z01R board-profile 1-r5 加開關：拆成 `begonia-x11-touch-rotation`（一直執行，只跟著 Xfce 畫面方向對齊觸控）與 `begonia-x11-autorotate`（沒有 `~/.config/begonia/autorotate` 就直接結束）；`/usr/bin/begonia-autorotate on\|off\|status` 不用 sudo，`on` 立即啟動並保留到下次登入，`off` 停止並維持目前方向。從 SSH 執行 `on` 只存設定（iio-sensor-proxy 的 polkit `claim-sensor` 只允許作用中的本機工作階段）。 |
| 原始紀錄 | [docs/22](../22-與Z01R共用使用者空間評估-2026-12-04.md)、[docs/26](../26-Z01R修正比對-2026-12-06.md) 第二節、[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### UI-15 onboard 螢幕鍵盤 SIGSEGV

| 項目 | 內容 |
| --- | --- |
| 症狀 | Xfce 下的 onboard 在藍牙輸入裝置連線（udev 事件）時 SIGSEGV；core dump 在 `osk` C 擴充的 `on_udev_event()` 呼叫 `Py_BuildValue`。 |
| 根因 | GLib 主迴圈呼叫 callback 時沒有持有 GIL（PyGObject 在 `Gtk.main()` 釋放），Python 3.14 必定崩潰。docs/23 時判為應用程式本身的錯誤、未處理。 |
| 解法 | pmaports `temp/onboard`（pkgrel 99）原樣帶入上游 commit `41c4def990`（2026-11-17，「osk_udev: hold the GIL in the udev monitor callback」，尚未發行）。使用者以 `onboard@begonia` 安裝。2026-12-09：上游 v1.4.4-6 已含 `41c4def990`，Alpine community 1.4.4.6-r0 無額外補丁、版本高於本專案，pmaports 移除 `temp/onboard`（`6bfc00da38`，開發分支 `5e988a64b2`），改用官方套件。 |
| 補丁／套件 | `temp/onboard` 1.4.4.5-r99（已移除）→ Alpine `onboard` 1.4.4.6-r0 |
| 上游查證 | onboard-osk/onboard v1.4.4-6 包含 `41c4def990`（GitHub compare：tag 領先該 commit 2 個、落後 0 個）；Alpine aports `community/onboard` 1.4.4.6-r0 直接用該 tag 建置。 |
| 驗證 | onboard 開在 X 畫面上，`udevadm trigger --subsystem-match=input` 三輪無崩潰。沒有用舊版對照確認這個觸發方式會重現崩潰。2026-12-09 以 Alpine 1.4.4.6-r0（`osk` 擴充含 `PyGILState_Ensure`）在 lightdm 畫面重跑同樣三輪，無崩潰。 |
| 狀態 | 已解決，上游修正已發行（重現方式未對照確認） |
| 原始紀錄 | [docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) 第九節、[docs/24](../24-周邊收尾-2026-12-05.md) 第九節 |

### UI-16 buffybox 熱插拔補丁（Z01R）begonia 不需要

| 項目 | 內容 |
| --- | --- |
| 症狀 | Z01R 有「熱插拔輸入裝置接不到 buffyboard」的問題，用 `main/buffybox/0001-enable-udev-input-monitor.patch` 修；docs/22 時 begonia 是否受影響未確認。 |
| 根因 | 上游 buffybox 3.6.0 與 master（`shared/indev.c` 最後提交 2026-06-30）確實沒有呼叫 `udev_monitor_enable_receiving()`，也沒有相關 MR；但 systemd 的 libudev 中這個函式是 `udev_monitor_filter_update()` 的已棄用別名，socket 建立時就綁定，只有 eudev（OpenRC）才需要。 |
| 解法 | 撤回試做的 buffyboard 3.6.0-r3，手機維持 r2，pmaports 不變。 |
| 補丁／套件 | 無（維持 buffybox 3.6.0-r2） |
| 上游查證 | buffybox 3.6.0、master、MR 清單；systemd libudev。 |
| 驗證 | 切到主控台 VT、重啟 keyd 重建虛擬鍵盤／滑鼠：未修的 r2 與加補丁的 r3，buffyboard 都改開新節點（fd 的 inode 等於新節點）。先前用「重載震動模組」測是錯的（震動裝置不走 udev 熱插拔）。 |
| 狀態 | 已解決（確認不需要） |
| 原始紀錄 | [docs/22](../22-與Z01R共用使用者空間評估-2026-12-04.md)「可共用的項目」3、[docs/26](../26-Z01R修正比對-2026-12-06.md) 第三節 |

### UI-17 事件量檢查：使用者自裝工具不屬於 pmaports

| 項目 | 內容 |
| --- | --- |
| 症狀 | 發布前事件量檢查（kernel 7.4_rc5-r1、device 7-r25，停在 lightdm greeter）看到大量程序、D-Bus 連線與 sshd log。 |
| 根因 | 大部分負載來自 `/usr/local` 的使用者自裝工具：`rustdesk-focus-fix` 在 greeter 時每秒 2 次 `loginctl`＋`xdotool`，每 10 秒約 490 個程序、system bus 每秒約 4 個新連線；RustDesk 經 flatpak（xdg-dbus-proxy、flatpak-session-helper）約 3% CPU；`nura-console`（ZenFone 專案的面板）每約 6 秒探測本機 sshd，3 小時 1,747 行 `Connection closed by 127.0.0.1 [preauth]`；ttyd 的 libwebsockets 約每秒 1 行。 |
| 解法 | 這些是使用者為測試自行安裝的工具（RustDesk 是使用者的遠端測試工具），不寫回 pmaports、不放進發布映像，不處理。docs/12 時 `rustdesk-prelogin`、`rustdesk-focus-fix` 是否釋出還待使用者決定；之後確定不釋出。 |
| 補丁／套件 | 無 |
| 上游查證 | — |
| 驗證 | 基準值（同次取樣）：arch_timer 約 650～850/s（8 核）、context switch 約 5,500/s、30 秒 udev kernel 事件 1 個；kernel 3 小時紀錄無重複錯誤。 |
| 狀態 | 已解決（不屬發布範圍） |
| 原始紀錄 | [docs/12](../12-自寫機制清查-2026-12-01.md)「寫回套件」、[docs/29](../29-Linux7.4上機測試-2026-12-07.md)「發布前事件量檢查」 |

### UI-18 與 Z01R 共用使用者空間的評估與結論

| 項目 | 內容 |
| --- | --- |
| 症狀 | 使用者的另一個移植 Z01R（ZenFone 5Z，SDM845）也有 Xfce 旋轉、電源鍵、buffybox 修正等使用者空間套件，評估能否共用、begonia 缺什麼。 |
| 根因 | 兩台各自開發。 |
| 解法 | docs/22（2026-12-04）評估：Xfce 自動旋轉建議第一個做；電源鍵兩台各寫一套（begonia keyd＋shell，Z01R Python evdev 寫死 `pm8941_pwrkey`），可通用化；buffybox udev 補丁待確認。docs/26（2026-12-06）逐項結論：見下表。 |
| 補丁／套件 | device 7-r19（`-xfce4` 子套件、`/usr/lib/sysctl.d/90-begonia-recovery.conf`） |
| 上游查證 | eyesblue/z01r-linux（`f075c9f6`、分支 `z01r/pmaports-r27`）、Alpine iio-sensor-proxy、rot8。 |
| 驗證 | 自動旋轉在場通過；sysctl 重開後確認兩個值生效。 |
| 狀態 | 已解決（共用的「通用化套件」沒有做成跨裝置套件，begonia 以自己的子套件實作） |
| 原始紀錄 | [docs/22](../22-與Z01R共用使用者空間評估-2026-12-04.md)、[docs/26](../26-Z01R修正比對-2026-12-06.md) |

| Z01R 項目 | begonia 處置 | 理由 |
| --- | --- | --- |
| Xfce 自動旋轉＋觸控對齊 | 新增 `-xfce4` 子套件（UI-14） | Xfce 沒有此功能 |
| 伺服器復原 sysctl（`kernel.panic = 10`、`kernel.panic_on_oops = 1`） | 新增 `90-begonia-recovery.conf` | 無人看管時 oops 後 systemd 仍可能繼續餵看門狗；直接 panic 重開較可靠，oops 內容留在 ramoops |
| buffybox udev input monitor 補丁 | 不帶入（UI-16） | systemd libudev 不需要 |
| 硬體看門狗服務 | 不需要 | 已有 systemd RuntimeWatchdog 30 s（mtk_wdt） |
| zram | 不需要 | 已有 zram0 8 GiB |
| 電源鍵腳本 | 不需要 | 已用 keyd（短按切螢幕、長按 4 秒關機） |
| swclock／RTC 先載入 | 不需要 | MT6359 RTC 可讀寫，與 NTP 一致 |
| CPU 溫度門檻 udev 規則 | 不需要 | DT 已有溫度區與降頻 |
| 出廠 Wi-Fi MAC／藍牙位址 | 維持 bootmac | docs/10 使用者決定 |
| `fbdev_force_refresh` | 不共用 | Z01R 需要，MediaTek DRM 不需要（見下方「試過但不採用」） |
| SSC 感測器、msm-firmware-loader、ath10k、modem、USB gadget、qbootctl、mkinitfs 分支、TFA 保護 | 不適用 | 高通 SDM845 專屬 |
| 「關機不正確導致 USB 插入 udev 風暴」報告 | 不適用 | 四項都是高通專屬（q6v5 remoteproc、rmtfs、MSS）；begonia 實測插拔擴充座拔出 33、插回 58 個 kernel uevent 後停止，無風暴（詳見 USB 頁） |

### UI-19 使用者回報「越來越慢、按了沒反應」；journal 累積 729 MB

| 項目 | 內容 |
| --- | --- |
| 症狀 | 7.1 時期使用者覺得系統越來越慢、按了沒反應。同時發現 journal 已累積 729 MB（115 次開機，含舊映像）。 |
| 根因 | 在手機上每分鐘取樣（`/root/sampler.sh`，輸出 `/var/log/res-sampler.log`），8 分鐘內負載 0，記憶體、SUnreclaim、程序數、核心日誌量都持平，不是資源耗盡。兩次「變慢」分別是 `rmmod wlan_gen4m` 的 oops（持有 rtnl 鎖，網路相關操作全部卡住）與一次開機時顯示驅動 oops。 |
| 解法 | 兩個 oops 分別處理（Wi-Fi 模組卸載見 [CONNECTIVITY.md](CONNECTIVITY.md)，顯示見 [DISPLAY.md](DISPLAY.md)）。journal：pmOS 預設上限 1 GB，docs/14 判斷不需另外設定。 |
| 補丁／套件 | 無（取樣腳本是一次性診斷工具，未進套件）。 |
| 上游查證 | systemd-journald 預設 `SystemMaxUse` 規則；pmOS 未另設。 |
| 驗證 | 取樣紀錄持平；之後的版本未再回報同樣症狀。 |
| 狀態 | ✅ 診斷完成。「開機約 4 小時後 SSH 連不進去」當時未查出原因，見 [NOT-SUPPORTED.md](NOT-SUPPORTED.md) 未解決清單與 [BOOT.md](BOOT.md) 的自行重置項目。journal 後續是否清理未記載。 |
| 原始紀錄 | [docs/11](../11-已知問題修正-2026-12-01.md)「資源使用觀察」；[docs/14](../14-已知問題第二輪-2026-12-01.md) |

### UI-20 首次開機時 plymouthd 在結束時 SIGSEGV（上游 plymouth bug，維持原狀）

| 項目 | 內容 |
| --- | --- |
| 症狀 | v0.1.0 刷完後第一次開機，journal 出現 `Process 257 (plymouthd) of user 0 terminated abnormally with signal 11/SEGV`，接著 `plymouth[877]: error: unexpectedly disconnected from boot status daemon`，時間點是 `plymouth-quit.service`（約開機 9 秒）。之後開機畫面照常結束，Wi-Fi、登入都正常，只留下一筆 coredump 紀錄。 |
| 觸發條件 | 只在 systemd 判定為首次開機（`Detected first boot`）時出現。一般開機連續重開 10 次都沒有當機；把 `/etc/machine-id` 改成 `uninitialized` 模擬首次開機，第一次重開就重現。當機的是 pmOS initramfs 啟動的 `plymouthd --mode=boot --attach-to-session`（一般開機 boot_mode 0，device 套件的 `initfs-hook.sh` 一開頭就結束，沒有碰 plymouth）。 |
| 根因 | 重現時用 `prlimit --core=unlimited` 打開該行程的 core dump，backtrace：`ply_event_loop_stop_watching_fd`（libply）← drm renderer `close_input_source` ← `ply_renderer_close_input_source` ← `ply_keyboard_stop_watching_for_input` ← `ply_device_manager_deactivate_keyboards` ← 結束處理。對照原始碼：drm renderer 的 `on_input_source_disconnected` 在終端機斷線時只呼叫 `open_input_source` 重新開啟，沒有清掉舊的 `terminal_input_watch`；event loop 在呼叫完斷線處理後就釋放該來源的 watch 與 destination，renderer 留下的是失效指標，結束時 `close_input_source` 再拿它呼叫 `ply_event_loop_stop_watching_fd` 而當掉。首次開機時 tty 比較可能被掛斷（hangup），所以只在那次觸發。沒有除錯符號，這條路徑是依 backtrace 與原始碼推論，未逐行證實。 |
| 解法 | 依「上游維持這樣就維持」原則不修補。 |
| 補丁／套件 | —（plymouth 26.134.222-r1，來自 Alpine／pmOS，未改） |
| 上游查證 | plymouth 上游（gitlab.freedesktop.org/plymouth/plymouth）：26.134.222 之後的 event loop 修正（`11a90cd` 忽略已停止來源的事件、`4378f80`／`d742858`／`7d61e50` watch 釋放）與 drm 修正（`ce2b6db` 等）都沒有改 `on_input_source_disconnected`；main 分支的 drm 與 frame-buffer renderer 斷線處理和 26.134 相同，仍未修。Fedora Bug 2383662 是同一條路徑（`on_quit` → `deactivate_keyboards` → drm `close_input_source`，那邊是 SIGABRT）；Bug 2370979、2368186 是 drm 輸入來源開關的其他當機。pmOS 問題追蹤沒有找到對應 issue。 |
| 驗證 | 2026-12-09：一般開機 12 次 0 次當機；模擬首次開機 1 次即當機並取得 core。測試用的 drop-in（`plymouth-quit.service.d/zz-begonia-gdb.conf`）與 gdb 已移除。 |
| 狀態 | 🚫 維持原狀（上游 bug）。可考慮回報上游，需使用者同意。 |
| 原始紀錄 | 本頁（2026-12-09 調查，未另立 docs 編號） |

### UI-21 登入提示與 `begonia-upgrade`（`@begonia` 套件不會隨 `apk upgrade` 更新）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 套件庫以 `@begonia` 標籤設定。apk 只替 world 裡帶 `@begonia` 的條目從這個庫選版本，依賴不會沿用標籤；v0.1.0 映像的 world 沒有標籤，`sudo apk upgrade` 不會更新 device、kernel、韌體、NetworkManager、PulseAudio（實測見 docs/30）。使用者登入後也沒有任何設定網路的提示。 |
| 解法 | device 套件新增 `/usr/bin/begonia-upgrade`：取出 `/etc/apk` 裡 `@begonia` 的網址，`apk update` 後用 `apk query --from none --repository <URL> --summarize name '*'` 列出庫裡的套件，已安裝的以 `名稱@begonia` 加進 world，再 `apk upgrade`；不是 root 時自動經 sudo 重新執行。`/etc/profile.d/begonia-update-hint.sh` 在登入時印兩行英文提示（`sudo nmtui` 設定 Wi-Fi、`sudo begonia-upgrade` 更新）；用英文是因為 VT 主控台顯示不了中文。 |
| 只印一次 | `/etc/environment` 設了 `ENV=/etc/profile`，ash 登入時會讀兩次 `/etc/profile`，每個互動 ash（例如 Xfce 終端機）也會讀。所以只在互動的登入 shell（`$0` 以 `-` 開頭）印，並用不匯出的 `_begonia_hint` 變數避免重複。 |
| 補丁／套件 | `device-xiaomi-begonia` 7-r27；pmaports begonia-release `bef61147ea`、begonia-7.4 `782deac309`；repo `pmaports-patches/linux-7.4/0031` |
| 上游查證 | `/etc/motd` 屬於 `postmarketos-baselayout`（套件不能覆寫）；PAM 沒有 `pam_motd`，沒有 motd.d；systemd `shell.welcome` 要逐一設定登入服務的 credential；apk-tools 沒有讓依賴沿用標籤的選項；pmOS／Nura 沒有對應的提示或更新工具。 |
| 驗證 | 2026-12-10 手機（v0.1.0 安裝後的 world）：`begonia-upgrade` 結束碼 0，46 個套件改成 `@begonia`，`apk upgrade` 正常完成。SSH 登入印出兩行一次；登入後再開 `ash -i` 不印。 |
| 7-r28 修改 | 修補過的官方套件移出 `@begonia` 套件庫，改以單獨檔案發布（`apk/patches/aarch64/`，原因與實測見 [docs/30](../30-套件庫標籤與修正包更新-2026-12-09.md) 最後一節）。`begonia-upgrade` 改成只替本專案套件（device、kernel、韌體）加標籤，其他條目的 `@begonia` 移除；v0.1.0 的 PulseAudio 17.0-r99 以 `apk add "名稱<17.0-r99"` 換回官方版（不能用 `apk upgrade --available`，它會把所有不在套件庫的修補套件一起降回），原本有 `pulseaudio-bluez` 的改裝 r12 修補檔（`wget` 自 Pages）。 |
| 7-r29 修改（2026-12-11） | 使用者決定照 pmOS 慣例：套件庫不加標籤，網址寫在 `/usr/lib/apk/repositories.d/90-begonia.list`、公鑰放 `/usr/lib/apk/keys/`，都由 device 套件提供（同 `postmarketos-repo-nightly`）；修補套件回到同一個索引，PulseAudio 用 `9999` 前綴版號。`begonia-upgrade` 改為：刪掉 `/etc/apk/repositories.d/begonia.list` 的 `@begonia` 行、拿掉 world 的 `@begonia`，再 `apk upgrade -U`。`-xfce4` 拿掉 install_if，自動旋轉維持選裝。7-r28 的單獨檔案做法不採用。 |
| 7-r29 驗證 | 2026-12-11 手機：重現 v0.1.0（`@begonia` 單行、world 無標籤、PulseAudio 17.0-r99），執行 `apk add -u device-xiaomi-begonia@begonia` 與 `begonia-upgrade` 後：舊設定檔刪除、world 無 `@begonia`、PulseAudio 全部升到 999917.0-r0（含 `pulseaudio-bluez`、`pulseaudio-utils-x11`）、`networkmanager-bluetooth` 自動換成 r3，`apk upgrade -s` 無變動。沒有 `-u` 時 `apk add` 不升級已安裝的套件。 |
| 7-r28 驗證 | 2026-12-10 手機：裝回 v0.1.0 的 r99／r3／r2 建置、world 拿掉標籤後執行，PulseAudio 換回官方 r11、`pulseaudio-bluez` 為 r12、其他修補套件保留，world 只有 device、kernel、韌體帶 `@begonia`；之後 `apk upgrade -s` 與重跑都沒有變動。 |
| 狀態 | ✅ 可用 |

### UI-22 系統日誌每寫一行就寫入 10～21 MB 快閃記憶體（日誌改存記憶體）

| 項目 | 內容 |
| --- | --- |
| 症狀 | ZenFone 5Z（Z01R）2026-12-13 發現待機一天寫入約 5.5 GB，主因是 systemd-journald。begonia 量測：根分割區（`loop0p2`）每 40 秒，待機 0.2～1.2 MB，`logger` 寫 1 行後 10～21 MB。 |
| 根因 | kernel THP 為 `always`（主線 `mm/Kconfig` 預設）。7.4 的 ext4 支援 large folio，journald 用 mmap 開的日誌檔被放進 2 MB 大頁（`/proc/<journald>/smaps` 中 `system.journal`、`user-10000.journal` 的 `FilePmdMapped` 為 2～6 MB；`/proc/meminfo` 的 `FileHugePages` 約 400 MB）。寫一行會改到檔頭、資料、雜湊表、entry array 等幾個不同的大頁，寫回時整頁寫出。 |
| 解法 | THP 維持主線預設，不改 kernel。日誌改成只存記憶體，和 postmarketOS OpenRC 版（busybox `syslogd -C`）、Android logcat 相同：`/usr/lib/systemd/journald.conf.d/90-begonia-volatile-journal.conf`（`Storage=volatile`、`RuntimeMaxUse=32M`）。除錯時用 `sudo begonia-persistent-log on` 寫 `/etc/systemd/journald.conf.d/95-begonia-persistent-log.conf`（`Storage=persistent`，排在 90 之後所以會覆蓋）、重啟 journald 並 `journalctl --flush`；`off` 刪掉該檔並重啟；`status` 列出 `/run/log/journal`、`/var/log/journal` 的大小。 |
| 連帶影響 | 預設模式下 `journalctl --list-boots`、`journalctl -b -1` 只看得到以前存在磁碟的舊開機紀錄，重開機後不會多一筆。查開機黑屏、當機前，要先 `sudo begonia-persistent-log on` 再重現（見 [BOOT.md](BOOT.md) BOOT-06、[BUILD-ENV.md](BUILD-ENV.md) ENV-27）。判斷是否重開機請比對 `/proc/sys/kernel/random/boot_id`。 |
| 補丁／套件 | `device-xiaomi-begonia` 7-r36；pmaports `93b7b3ac4f` |
| 上游查證 | pmaports `postmarketos-base-systemd` 只設 `SystemMaxUse=1G`（`10-postmarketos.conf`）；pmaports 沒有裝置改 journald 儲存位置；THP 預設來自主線（pmaports 中開 THP 的 kernel 幾乎都是 `always`）。做法照搬同一維護者的 `device-asus-z01r` 14-r53（已在 Z01R 實測）。 |
| 驗證 | 2026-12-13 手機：寫 5 行日誌，40 秒寫入 0.15～0.86 MB，與待機（0.23～1.3 MB）相同；`journalctl` 可讀記憶體中的日誌與 `/var/log/journal` 的舊日誌；`on` 後新日誌寫到 `/var/log/journal`，`off` 後回記憶體；參數錯誤結束碼 2，非 root 執行 `on` 結束碼 1。 |
| 狀態 | ✅ 已修正 |

## 試過但不採用的做法

- **buffyboard `fbdev_force_refresh=true`**（pmOS 給 unl0kr／f0rmz 的 quirk）：每次刷新都呼叫 `FBIOPUT_VSCREENINFO`，fbcon 整個重繪並把 tty1 恢復全螢幕，鍵盤只剩按下的那一鍵短暫出現，反而更糟。MediaTek DRM 的 fbdev 不需要這個 quirk（[docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)）。
- **busybox acpid 處理電源鍵**：只能旁聽，不獨占輸入裝置，核心會先自動 unblank；改用 keyd（[docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)）。
- **`setfont` 與 `setterm --blank 1`（console-local）**：被核心內建字型與 `consoleblank=300` 取代（UI-04、UI-05）。
- **Alpine `rot8` 1.0.1**：直接讀 IIO sysfs、不吃 DT mount-matrix、要寫死 `iio:deviceN`（begonia 有多個 IIO 裝置、編號不固定），每 500 ms 輪詢讓 bmi160 runtime PM 一直醒著；改用 iio-sensor-proxy（[docs/26](../26-Z01R修正比對-2026-12-06.md)）。
- **Z01R 的 buffybox `0001-enable-udev-input-monitor.patch`（buffyboard 3.6.0-r3）**：實測不需要，已撤回（UI-16）。
- **用 `TIOCL_BLANKSCREEN` 測熄屏喚醒**：它會設 `ignore_poke`，任何按鍵都喚不醒；要用 `consoleblank` 計時熄屏來測（[docs/14](../14-已知問題第二輪-2026-12-01.md)）。

## 未解決與待確認

- `console-unblank-watch` 是每秒輪詢的自寫機制；應向 buffybox 提「收到 `VT_EVENT_UNBLANK` 就重畫」，上游有了再移除（UI-08）。
- 待回饋上游（對外動作需使用者同意，都還沒推送）：pmaports `postmarketos-ui-buffyboard` 的 unit 修正（PIDFile、2 秒後 SIGUSR1）、`main/buffybox` 拆 `buffyboard-systemd` 子套件；buffybox 的 getty drop-in `kill` 在 busybox 無效、熄屏觸控只喚醒、unblank 時重畫；agetty 不印 `/etc/issue` 的熄屏序列；console UI 電源鍵／熄屏處理可提給 `postmarketos-ui-buffyboard`（[docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)、[docs/12](../12-自寫機制清查-2026-12-01.md)、[docs/16](../16-交接-2026-12-02.md)）。
- `/etc/fstab` 的 `/boot` fsck 欄位要改 pmbootstrap 才能進安裝流程（UI-10）。
- Xfce 熄屏時背光是否關閉，文件沒有明確結論（UI-13）。
- onboard 修正沒有用舊版對照確認重現方式（UI-15；已改回官方套件）。
- 首次開機 plymouthd 結束時 SIGSEGV 是上游 plymouth drm renderer 的 bug，是否回報上游待使用者決定（UI-20）。
- `-x11` 子套件寫死 `card1`，前提是 simpledrm 先註冊；若之後拿掉 simpledrm 或 DRM 註冊順序改變，Xorg 會再次 `no screens found`（UI-12）。

## 接手提示

- **lightdm 起不來、螢幕空白**：從 ssh `chvt 1` 並啟動 buffyboard 先恢復 console；檢查 Xorg log 用的是哪個 `/dev/dri/cardN`。
- **改 console 行為前先讀 UI-06 的核心行為**：電源鍵用 `setterm --blank force`（核心忽略輸入），自動熄屏用 `consoleblank`（輸入可喚醒）；buffyboard 只有在收到 `SIGUSR1` 時才重畫。
- **測熄屏喚醒**：用 `consoleblank` 計時熄屏，不要用 `TIOCL_BLANKSCREEN`；測輸入熱插拔用「重啟 keyd」，不要用重載震動模組。
- **ssh 下的限制**：`monitor-sensor` 會被 polkit 拒絕、ssh 沒有 seat session；要測桌面行為請使用者在場或用本機工作階段。
- **手機上的修正都要寫回 pmaports**：做完先用 `apk audit` 與 `/usr/local`、`/etc/systemd/system` 清點，搬進 device 套件或子套件；使用者自裝的測試工具（RustDesk、`rustdesk-focus-fix`、`nura-console`、ttyd）不要寫回，也不要因為它們的負載去改套件。
- **選裝 Xfce**：`sudo apk add postmarketos-ui-xfce4 xf86-input-libinput`，`-x11`、`-xfce4` 子套件會自動帶入；`systemctl set-default graphical.target`／`multi-user.target` 切換（[PACKAGES.md](../PACKAGES.md)）。
- 建議下一步：把 buffyboard／buffybox 修正整理成上游 MR（需使用者同意）；若 buffybox 上游加入 unblank 重畫，移除 `console-unblank-watch`。
