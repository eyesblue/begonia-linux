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
- journal（持久）顯示三次重置的最後一筆都在開機 **31.6～32.0 秒**，都在 ssh 登出、user session 收尾（約 25.9 秒）之後約 6 秒，
  之後沒有任何 kernel 訊息。另有一次在驗證初期（開機約 80 秒）。
- 解讀：與 7.1 的 connsys 閒置重置（docs/17：不載入 connsys 則 20/20 不重置）是同一現象，不是 7.3 新增的問題。
  7.3 開機較快（約 20 秒可 ssh），所以落點比 7.1 的 60～110 秒早。原因仍未確認。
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
- 建置約 47 分鐘。產物與 out73 比對：模組 1207 個相同、begonia dtb 反組譯後相同；kernel.release 為 `7.3.7`。
- 實機：`apk add` 後自動刷 boot，正式 cmdline（含 `quiet splash`）開機約 18 秒可 ssh；沒有失敗服務、沒有延遲 probe、
  沒有 UFS／面板／模組錯誤；Wi-Fi、藍牙、NFC、電量計／充電、TCPM、感測器、音效卡、背光正常；第一次開機連續 180 秒未重置。
  手動安裝的 `/usr/lib/modules/7.3.7-00175-g479ca141ad03` 已刪除（不屬於任何套件）；7.1 模組隨套件升級移除。
- 回到 7.1：`local/backups/boot-r48-20261203.img`，或重裝 7.1 套件。

## 十、待辦

- 自行重置：在 7.3 上延續 docs/17 的 connsys 調查；評估 watchdog bark 中斷（kalpak 365ad2b4ed）。套件版也要跑 10 輪閒置測試。
- 7.1 分支回補 i2c5 括號修正（影響 7.1 的充電器與 SD 卡）。
- 決定 pseudo-NMI 除錯參數去留（手機的 `/etc/kernel-cmdline.d/90-debug-pseudo-nmi.conf`；7.3-r0 沒開 `ARM64_PSEUDO_NMI`，參數無作用）。
- 清掉手機上的除錯設定（debug-kmsg-heartbeat、debug-systracker、除錯 sysctl）。
