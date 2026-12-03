# Linux 7.3 rebase（2026-12-03）

## 一、決定與範圍

- 使用者決定：kernel 由我們自己維護，rebase 到主線 **7.3 穩定版**（不選 7.4）。
- mt6785-mainline 上游只有 `7.1`／`7.1-r0`，沒有 7.2 以後的分支，所以由我們自己往前搬。
- 基底：`v7.3.7`（stable，`git fetch --shallow-exclude=v7.1`）。

## 二、VM 上的分支與工作樹

- repo：VM `~/nura/eval/k.git`（bare），remotes：`kalpak`（main、kit）、`stable`、`mm`、`mino`。
- `begonia-7.3`：v7.3.7 之上 176 個提交（HEAD `9a9653a17d`），工作樹 `~/nura/eval/wt-73`。
  - `begonia-7.3-prerebase`（`c8864a79cb`）：rebase 剛完成時的備份，內容與當時的 `begonia-7.3` 相同。
  - `eval-kalpak-cmp`（`3c9e40fd0e`）：比對 kalpak 用的 dts，可刪。
- 另一個工作樹 `~/nura/eval/wt-71` 仍是 `begonia-7.1-battery-v2`（同時最多兩個 kernel 工作樹）。
- 建置輸出：`~/nura/eval/out73`；config 另存在 `~/nura/eval/config-7.3.7-begonia`。
- 建置指令：`make -C wt-73 O=../out73 ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu- LLVM=1 -j8 Image.gz modules dtbs`。

## 三、rebase 時的 7.3 API 調整

- `MMSYS_ROUTE(from, fsid, to, tsid, …)` 新簽名：`drivers/soc/mediatek/mt6785-mmsys.h` 全部改寫。
- `strncpy` 移除（079a028d63）：原廠 WMT／BTIF／gen4m 改用 `memcpy_and_pad(dst, n, src, strnlen(src, n), 0)`。
- `alarm_start_relative` → `alarm_start_timer(alarm, expires, true)`。
- cfg80211（914781c72813）：`remain_on_channel`／`mgmt_tx` 的 cookie 改成以值傳入、由 cfg80211 事先指定；
  `remain_on_channel` 多了 `const u8 *rx_addr`。gen4m 以 `CFG80211_VERSION_CODE` 條件編譯兩種簽名。
- mt6359（c991e458a4）：`ldo_vcn33_[12]_wifi`／`_bt` 合併成 `ldo_vcn33_[12]`（沒有電壓範圍），
  begonia 自己補 2.8～3.5 V。
- mt6359 RTC compatible 改成 `"mediatek,mt6359-rtc", "mediatek,mt6358-rtc"`。
- nt36672a 面板驅動上游改寫成 `mipi_dsi_multi_context` 函式（a89d9a327d），begonia 的初始化序列改寫成函式。
- 其餘衝突：audsys／lvts binding、drivers/misc Kconfig、novatek-nvt-ts-core（用我們的版本）。

## 四、kexec 比較測試（放棄）

- `systemctl kexec` 會退回完整重開；`kexec -e` 直接卡死。
- 原因（kalpak `5d2bef3488`）：MT6785 的 ATF 在 CPU_OFF 之後要呼叫 SIP 0x212，否則 CPU_ON／kexec 會卡住。
- 已移除手機上的 kexec 服務、腳本與 `/var/lib/kexec-cmp`。

## 五、kalpak（rosemary，同 SoC）的參考發現

- `5d2bef3488`：見上（SIP 0x212）。
- `365ad2b4ed`：移除 watchdog 的 bark 中斷（GIC_SPI 72）。有這個中斷時 mtk_wdt 用雙段模式，實際逾時是 15 秒而不是 30 秒。
  我們的 DT 仍有 `interrupts = <0 0x48 8>`，**與自行重置的關係尚未確認**，待評估。
- `16116edfbc`：LK 檢查到 reserved-memory 與它自己的 mblock 重疊時會卡死（`reserved_memory_conflict_check` 的 while(1)）；
  同一提交也把 UFS 設成每方向 1 條 lane。

## 六、7.3 開機除錯經過

最初所有 7.3 開機都是黑屏、沒有網路。過程中幾個錯誤判斷與教訓：

- **pstore 的陷阱**：LK 的 kedump 會把 pstore 備份到 expdb 分割區，判定上次異常（例如長按造成的 full pmic reset）時再寫回
  ramoops 區域。所以長按重開後讀到的 console-ramoops 可能是**很久以前**的 log（實際遇到：一直讀到同一份 build #8 的 log）。
  另外 r48 的 `systemd-pstore.service` 會把 `/sys/fs/pstore` 搬到 `/var/lib/systemd/pstore`，看 `/sys/fs/pstore` 會以為是空的。
- **最有用的資料來源是 journal**：rootfs 的 journal 是持久的，7.3 只要跑到 systemd，刷回 r48 後
  `journalctl --list-boots`／`journalctl -b -N` 就能看到完整紀錄。
- LK 在跳進 kernel 前會關背光（`leds_deinit: LEDS off`），背光要等 kernel 的 lm36274 驅動。
- LK 交棒時看門狗是關的；我寫的早期開看門狗除錯補丁沒有效果，已移除。
- 早期判斷「卡在 early_initcall 之前」是錯的。
- 改 Image 但沿用舊模組會造成 `failed to validate module … BTF: -22`，大部分模組載入失敗。
  **Image 與模組必須一起建置與安裝**（不能用 `KERNELRELEASE=` 硬套舊版本字串）。

## 七、7.3 的三個修正（皆已提交到 `begonia-7.3`）

1. `bd70f42dc1` **UFS 每方向 1 條 lane**（`lanes-per-direction = <1>`）
   - 上游 e72323f3b0（7.2）「scsi: ufs: core: Configure only active lanes during link」：lane 數與 DT 不符就讓 link startup 失敗。
   - DT 沒寫時預設 2；begonia 實際只連 1 條（7.1 `power_info`：HS-G3、1 lane）。
   - 症狀：`Tx lane mismatch [config,reported] [2,1]`、`link startup failed -67`，rootfs 找不到，initramfs 進 debug shell。
   - kalpak rosemary 同樣做法（16116edfbc）。
2. `479ca141ad` **nt36672a 設定 `prepare_prev_first`**
   - 上游 3e191eddbd（7.2，已回補 stable 7.1.x）「drm/mediatek: mtk_dsi: Enable HS clock only at pre-enable」。
   - begonia 沒有 `MIPI_DSI_MODE_LPM`，DCS 用 HS 送；面板 prepare 比 DSI pre_enable 早，HS clock 還沒開。
   - 症狀：`Wait DSI IRQ(0x00000002) Timeout`、`sending dcs data ff 25 failed: -62`，面板不亮、畫面無文字。
   - 上游同類修正：0a08168d2d「drm/panel: ebbg-ft8719: Set prepare_prev_first」。
   - **注意**：7.1-r48 若升到含 3e191eddbd 的 7.1.x stable，也需要這個修正。
3. `9a9653a17d` **i2c5 pin 群組少一個右括號（7.1 也有）**
   - cad1f37033（加入 TFA9874）時 `i2c5-pins` 少了 `};`，`i2c6-pins` 變成它的子節點。
   - pinctrl-paris 拒絕（`missing pins property in node i2c6-pins`），i2c5（`11016000`）沒有 probe，
     上面的 MT6360 全部不見：充電器、電量計輸入、TCPC、SD 卡的 LDO。
   - 7.1 的 dmesg 一直有 `fuel-gauge: deferred probe pending: wait for supplier …/pmic@34/charger`，就是這個原因。
   - **7.1 分支也要回補**。

## 八、7.3（`7.3.7-00175-g479ca141ad03` + dtb `9a9653a17d`）實機驗證

測試映像 `boot73-r3.img`（VM `~/nura/eval`），cmdline 為 r48 的去掉 `quiet splash` 與 `irqchip.gicv3_pseudo_nmi=1`。
rootfs 沿用（只新增 `/lib/modules/7.3.7-00175-g479ca141ad03`，7.1 的模組保留）。

| 項目 | 結果 |
|---|---|
| 開機到 Wi-Fi ssh | 約 20 秒 |
| 畫面（CSOT 面板）、背光、fbcon 文字 | 正常（使用者確認） |
| UFS rootfs | 正常 |
| Wi-Fi | 正常（wlan0 取得固定 IP） |
| 藍牙 | hci0 Powered |
| NFC | nfc0 存在 |
| 電池／充電 | 電量計 100% Full 4.305 V；mt6360 充電器 online；TCPM PD 5 V 2 A |
| 感測器 | stk3310（光／接近）、磁力計、bmi120（加速度約 1 g）有讀值 |
| 輸入 | 音量鍵、電源鍵、觸控 spi1.0、震動、耳機偵測裝置存在（觸控未實際操作） |
| 音訊 | 音效卡 mt6785-mt6359；sudo 下 aplay／arecord 正常。PipeWire 沒有 sink：begonia 尚無 UCM（docs/16 既有待辦），非 7.3 問題 |
| SD 卡控制器 | 有 probe（沒插卡，有 cmd8/55 逾時訊息） |
| 重開進 fastboot | 7 秒進 fastboot，`fastboot reboot` 22 秒回 7.3 |
| kernel 錯誤訊息 | 比 7.1 少；新增的只有 `arch_timer: VHE-capable CPU without EL2 virtual timer interrupt`（無害） |
| 自行重置 | **仍存在**，10 輪閒置中 4 輪重置（見下） |

### 閒置重置測試（10 輪）

- 方法：每輪開機後 ssh 登入一次再登出，之後只用 ping 監看，ping 斷 20 秒判定重置；腳本 `idle73.sh`（scratchpad）。
- **缺陷**：ping 成功時每次迴圈不到 1 秒，「正常」的輪次實際只監看到開機後約 93 秒（原定 150 秒），重置率可能低估。
- 結果：第 1、5、7、8 輪重置，**4/10**。
- journal（持久）顯示三次重置的最後一筆都在開機 31.6～32.0 秒。另有一次在驗證初期（開機約 80 秒）。
  **這個時間點是假象**，見第九節後的「套件版閒置測試」：journal 最後約 35 秒的內容在重置時來不及寫回磁碟。
- 解讀：與 7.1 的 connsys 閒置重置（docs/17：不載入 connsys 則 20/20 不重置）是同一現象，不是 7.3 新增的問題。原因仍未確認。
- console-ramoops 在這台不可靠（LK expdb 還原，見第六節），本次沒有取得重置當下的 kernel log。

## 九、pmaports 套件 `linux-postmarketos-mediatek-mt6785` 7.3.7-r0

- VM pmaports 新分支 `begonia-7.3`（從 `begonia-7.1` 的 r43 提交 `2312ad87da` 開出），提交 `f3dd0c1df2`；
  匯出到本 repo `pmaports-patches/linux-7.3/0001-…`（`git format-patch -M begonia-7.1..begonia-7.3`）。
- r44～r48 的除錯修改（9996～9998 補丁、pkgrel 48、除錯 config）沒有放進去：已 `git stash`（`begonia-7.1` 上），
  另備份在 VM `~/nura/eval/pmaports-r48-debug-backup/`。
- 原始碼：`cdn.kernel.org` 的 `linux-7.3.7.tar.xz`（sha256 與 kernel.org `sha256sums.asc` 相符，內容與 git `v7.3.7` 完全相同）。
- 補丁：`git format-patch v7.3.7..begonia-7.3`，共 175 個（0001～0115 mt6785-mainline、0116 meow、0117～0175 begonia）。
  「VENDOR IMPORT (not exported)」不匯出，`drivers/misc/mediatek` 仍由 minorum/linux `3a1ea769` 原始碼包在 `prepare()` 複製；
  已比對該原始碼包與 vendor import 提交的內容完全相同，且 0001～0115 沒有碰 `drivers/misc/mediatek`。
- config：用已提交的 7.1-r43 config 在 7.3.7 上 `olddefconfig`。與實測用的 `config-7.3.7-begonia` 只差除錯選項
  （`ARM64_PSEUDO_NMI`、soft／hard lockup、hung task）。
- 建置約 47 分鐘。產物與 out73 比對：模組 1207 個相同、csot／tianma 兩個 dtb 反組譯後相同；kernel.release 為 `7.3.7`。
  （套件只有 `-csot`、`-tianma` 兩個 dtb，沒有 `mt6785-xiaomi-begonia.dtb`；第一次比對誤用這個檔名，兩邊都是空的，事後重新比對。）
- 實機：`apk add` 後自動刷 boot，正式 cmdline（含 `quiet splash`）開機約 18 秒可 ssh；沒有失敗服務、沒有延遲 probe、
  沒有 UFS／面板／模組錯誤；Wi-Fi、藍牙、NFC、電量計／充電、TCPM、感測器、音效卡、背光正常；第一次開機連續 180 秒未重置。
  手動安裝的 `/usr/lib/modules/7.3.7-00175-g479ca141ad03` 已刪除（不屬於任何套件）；7.1 模組隨套件升級移除。
- 回到 7.1：`local/backups/boot-r48-20261203.img`，或重裝 7.1 套件。

### 套件版閒置測試（10 輪）

- 腳本 `idle73pkg.sh`（修正版）：每輪都先重開；開機後 ssh 一次再登出，之後只 ping（約每 2 秒），
  連續 20 秒不通判定重置；監看以實際經過時間計，每輪滿 150 秒。
- 結果：第 1、3、4、6、7、9、10 輪重置，**7/10**（boot73-r3 是 4/10；兩者都只有 10 輪，差異不顯著）。
- 偵測到重置時已監看 64～94 秒，扣掉 20 秒判定時間、加上登入時的開機時間（約 18 秒），
  **最後一次回 ping 約在開機 62～92 秒**（多數約 68 秒），與 7.1 的 60～110 秒一致。
- journal 的最後一筆仍多在 27～33 秒（只有一輪到 67.7 秒），比最後回 ping 早約 25～36 秒。
  原因：`vm.dirty_expire_centisecs = 3000`、`dirty_writeback_centisecs = 500`，重置時還沒寫回的 journal 頁面直接遺失。
  所以**不能用 journal 最後一筆判斷重置時間**；先前「ssh 登出 6 秒後卡住」的推論不成立。
### 自行重置的原因：看門狗 bark 中斷（已驗證）

**抓重置前的 log**
- 套件沒開 netconsole，改用手機上的除錯服務 `debug-logstream-kmsg`／`debug-logstream-journal`：
  `cat /dev/kmsg`、`journalctl -f` 經 busybox `nc -u` 送到 Mac（`udprecv.py`，只收手機 IP；6667 埠有區網雜訊，改用 51666／51667）。
  服務要加 `StartLimitIntervalSec=0`，否則網路未就緒時連續失敗會被 systemd 停掉。
- 另設 `/etc/sysctl.d/99-debug-writeback.conf`（dirty_expire／writeback 1 秒）。
- 結果（10 輪，8/10 重置）：重置前 kernel 沒有任何錯誤或 panic；6 次的最後心跳在開機 62.1～62.6 秒，
  也就是都在 62.6～67.4 秒之間重置，時間非常固定。
- 再開 gen4m dynamic debug（`options wlan_gen4m dyndbg=+p`）跑 10 輪（6/10）：重置前都是例行統計與 ARP，
  最後訊息在 65.7、90.1（三次）、134.6、157.9 秒，沒有指出 Wi-Fi 的問題。

**原因**
- kalpak `365ad2b4ed` 的說明：MT6785 TOPRGU 的 bark 中斷（GIC_SPI 72）由安全韌體處理，一觸發就重置 SoC，Linux 收不到。
  DT 有這個中斷時，mtk_wdt 進雙段模式，計數器設成 `timeout - pretimeout`。systemd `RuntimeWatchdogSec=30s` 時只有 15 秒，
  而 systemd 每 15 秒餵一次，沒有餘裕，餵晚一點就重置。他們實測最後一次餵狗後 15.00 秒重置。
- 7.3 的 `drivers/watchdog/mtk_wdt.c` 確認相同：有 irq 就設 `pretimeout = WDT_MAX_TIMEOUT / 2`，`set_timeout` 寫入
  `timeout - pretimeout`，中斷處理只呼叫 `watchdog_notify_pretimeout`。我們的 `mt6785.dtsi` 有 `interrupts = <GIC_SPI 72 IRQ_TYPE_LEVEL_LOW>`。
- 能解釋先前所有觀察：重置前沒有 log、集中在開機後一兩分鐘（之後可以連續跑 35 分鐘以上）、時間點固定。
  7.1 時「不載入 Wi-Fi 就 20/20 不重置」，推測是沒有網路就沒有 NTP 校時，計時不會偏移（kalpak 也提到 NTP slew）。已驗證，見下方「觸發條件：NTP 校時」。
- docs/17 對 gen4m／FW own／STP PSM 的推測都不是原因。

**驗證**
- 套件 7.3.7-r0 的 dtb 用 `fdtput -d … /soc/watchdog@10007000 interrupts` 移除中斷（只差這一行），
  放到 `/boot/dtbs/mediatek/mt6785-xiaomi-begonia-csot.dtb` 後 `mkinitfs` 重新部署（原檔備份在手機 `/var/lib/debug-csot-orig.dtb`；
  刷寫前 boot 分割區備份在 `local/backups/boot-7.3.7-r0-20261203.img`）。
- 同條件 10 輪：**0/10 重置**（同條件改前 8/10、7/10）。`/proc/interrupts` 已沒有 `wdt_bark`。
- 移除中斷後看門狗仍有效（7.3.7-r1，2026-12-03 驗證）：
  - 方法：`busctl set-property … RuntimeWatchdogUSec t 0` 讓 systemd 正常放開 `/dev/watchdog0`；測試程式開啟裝置、
    `WDIOC_SETTIMEOUT` 30（讀回 30）、餵一次後不再餵，每秒送 UDP 給 Mac；Mac 同時以 0.2 秒間隔 ping。
  - 結果 3 輪：最後一次餵狗後 UDP 最後一筆在 +30.0、+29.0、+30.0 秒，ping 最後回應在 +29.8、+30.0、+29.9 秒，
    即約 30 秒重置，與設定的逾時一致（kalpak 也量到約 30 秒）。
  - 執行期改的 systemd 設定開機後恢復（`RuntimeWatchdogUSec=30s`），沒有失敗服務。

**觸發條件：NTP 校時（2026-12-03 驗證）**
- 方法：手機暫時換回 r0 帶 bark 中斷的 csot dtb（`/proc/interrupts` 確認有 `wdt_bark`），`mkinitfs` 刷 boot；
  Wi-Fi 照常連線，只切換 `systemd-timesyncd`。同樣每輪重開、ssh 登入一次後只 ping 監看 150 秒。
- 結果：

| 條件（bark 中斷在，Wi-Fi 連線） | 重置 |
|---|---|
| 關校時（`timedatectl set-ntp false`、停用 timesyncd） | **0/10** |
| 開校時（對照） | **6/10**（5 次在監看 64～72 秒；1 次在監看結束時 ssh 讀不到，視為重置） |

- 開校時的首次校時在開機約 26～43 秒，timesyncd 最短輪詢 32 秒，第二次校正約在 58～75 秒，與重置集中在
  62～67 秒相符。推測是校時調整時鐘頻率，使 systemd 每 15 秒的餵狗略晚於 15 秒的硬體逾時；確切機制未深究
  （根本原因已由移除 bark 中斷解決）。
- docs/17「不載入 Wi-Fi 就不重置」由此得到解釋：沒有網路就沒有校時。
- 測試後還原：裝回 r1 的 csot dtb（sha256 `91d2152b…`）、重新啟用 timesyncd、`mkinitfs` 刷 boot；重開後沒有
  `wdt_bark`，時鐘已同步，沒有失敗服務。

**正式修正：7.3.7-r1**
- kernel 樹 `begonia-7.3` 提交 `ea56d35654`「arm64: dts: mediatek: mt6785: drop the watchdog bark interrupt」：
  `mt6785.dtsi` 的 watchdog 節點拿掉 `interrupts`，加註解說明。
  - 上游查證：上游 15 個 MediaTek SoC dtsi 中有 9 個（mt8183、mt8192、mt8195 等）的 watchdog 沒有 interrupts；
    `mediatek,mtk-wdt.yaml` 的 required 只有 `compatible`、`reg`。
  - kalpak 365ad2b4ed 標註 LLM 輔助、未經審查，沒有直接套用，自行寫最小修改。
- pmaports：補丁 `0176-arm64-dts-mediatek-mt6785-drop-the-watchdog-bark-int.patch`，pkgrel 1。建置約 5 分鐘（有快取）。
- r1 的 csot dtb 反組譯後與手改測試用的 dtb 完全相同；csot、tianma 都沒有 watchdog interrupts。
- 實機：`apk add` 升級 r0→r1（自動刷 boot，取代手改的 dtb）；同條件 10 輪閒置 **0/10 重置**，沒有失敗服務，沒有 `wdt_bark`。
- pmaports 提交 `7a1e8a8983`，匯出為 `pmaports-patches/linux-7.3/0002-…`。

### 清除手機除錯設定（2026-12-03）

- 先備份：r1 的 boot 分割區 `local/backups/boot-7.3.7-r1-20261203.img`
  （sha256 `808bc7c6…97454`，開頭為 `ANDROID!`）；除錯檔案與 `/var/lib/debug-cycle` 紀錄封存在
  `local/debug-archive/phone-debug-20261203.tar.gz`。
- 停用並刪除：服務 `debug-kmsg-heartbeat`、`debug-logstream-journal`、`debug-logstream-kmsg`、
  `debug-systracker`、`debug-busy`、`debug-noconn-cycle`；sysctl `90-debug-printk`、`91-debug-lockup`、
  `99-debug-writeback`；`/etc/kernel-cmdline.d/90-debug-pseudo-nmi.conf`；`/usr/local/bin/debug-*`；
  `/var/lib/debug-cycle`、`/var/lib/debug-csot-orig.dtb`。之後 `mkinitfs` 重建並刷 boot。
- 保留：`/etc/systemd/system.conf.d/50-watchdog.conf`（docs/14 的正式設定，不是除錯用）、
  `console-power-key`、`console-unblank-watch`。
- Mac 上的 UDP 接收器已停止。
- 重開後：cmdline 沒有 `pseudo_nmi`，沒有 `debug*` unit，沒有失敗服務；printk 回到 `4 4 1 7`，
  writeback 回到 3000／500；Wi-Fi 已連線；開機 200 秒以上沒有自行重置。

## 十、待辦

- 7.1 分支不再維護（2026-12-03 決定），看門狗與 i2c5 修正都不回補。
