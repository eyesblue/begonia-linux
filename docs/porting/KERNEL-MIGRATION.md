# Kernel 版本與遷移

[回移植文件索引](README.md)

本頁記錄 kernel 從 6.16 → 7.1 → 7.3 → 7.4-rc5 每次換版的決定、衝突與處理方式，以及補丁來源與編號規則。各補丁的功能內容在各子系統頁；版本逐一列表見 [HISTORY](HISTORY.md)；建置環境的坑見 [BUILD-ENV](BUILD-ENV.md)。

## 現況一覽

| 功能 | 狀態 | 相關補丁／套件 | 最後驗證 |
| --- | --- | --- | --- |
| Linux 7.4-rc5（目前發布版） | ✅ 可用 | `linux-postmarketos-mediatek-mt6785` 7.4_rc5-r2（實機）；r3 只改 config，2026-12-08 建置中 | 2026-12-08（r2 在場測試、10 輪重開閒置） |
| Linux 7.3.7（前一版，可回退） | ⚠️ 部分（停在 7.3.7-r21，0220～0222 未打包） | 7.3.7-r21 | 2026-12-07 |
| Linux 7.1 | 🚫 不再維護（2026-12-03 起） | 7.1-r43（最後正式）、r44～r48 除錯版 | 2026-12-03 |
| Linux 6.16.4 | 🚫 已取代 | 6.16.4-r3 | 2026-11-30 |
| `pmbootstrap kconfig check` | ✅ 通過 | 7.4_rc5-r3 | 2026-12-08 19:06 |
| Rust binder（Waydroid 用） | ✅ 7.4_rc5-r7 起（r6 以前 mmap 一律 EINVAL，見 KMIG-19） | 7.4 `ANDROID_BINDER_IPC_RUST=y`＋補丁 0232 | 2026-12-12 |
| 7.4 正式版（7.4.0） | ✅ 7.4-r1（實機回歸通過，未發布；docs/37） | rebase `begonia-7.4.0`，256 補丁 | 2026-12-22 |

## 硬體與驅動

（本頁不涉及特定硬體。）

**kernel 樹與分支**（VM `~/nura/eval/`）

| 分支 | 基底 | 內容 | 工作樹 |
| --- | --- | --- | --- |
| （6.16） | minorum/linux `3a1ea769`（MR !2，基於 6.16 `203a993f`） | Nura 6.16＋內建 Wi-Fi | `~/nura/src/linux-3a1ea769` |
| `eval-7.4-mt6785` | v7.4-rc5 | 2026-11-30 的第一次 7.4 試移植（評估用） | `wt-74`（後來重用） |
| `begonia-7.1-battery-v2` | mt6785-mainline tag `7.1-r0`（`811c3c80`）；匯出基底 `ec450b64ec` | 7.1 系列 | `wt-71`（2026-12-06 已移除，分支保留） |
| `begonia-7.3` | v7.3.7（`git fetch --shallow-exclude=v7.1`） | 7.3 系列；rebase 前備份 `begonia-7.3-prerebase`（`c8864a79cb`） | `wt-73` |
| `begonia-7.4` | v7.4-rc5 | 7.4 系列，HEAD 有 223 個提交（含 1 個不匯出的 VENDOR IMPORT） | `wt-74` |

**補丁來源**（以 `begonia-7.4` 的 223 個提交統計）

| 來源 | 數量 | 內容 |
| --- | --- | --- |
| Dinolek（mt6785-mainline/linux，pmaports MR !8852） | 114 | MT6785 SoC 支援：時脈、腳位、dtsi、顯示、UFS、面板、觸控、begonia DT 等（7.1 tag `7.1-r0` 的 115 補丁之主體） |
| Aelin Reidel | 1 | 第 116 個「meow」：`tools/bpf/resolve_btfids/main.c` 修正（cherry-pick `a1c0cc1edae3`），隨 mt6785-mainline 系列帶入 |
| Jiaqin Wang | 1 | `usb: mtu3: Change sta1 clock check condition`（在 mt6785-mainline 系列中） |
| Roman Vivchar | 2 | `iio: adc: mt6359-auxadc: fix scale calculation`（上游 iio.git `3032c3811a8b`，7.1-r21 起 backport）、`thermal: mediatek: add PMIC thermal support`（郵件列表，7.3 系列 0211） |
| Valentin Haudiquet | 1 | `memory: mtk-smi: fail larb runtime resume until component bind`（linux-next `dfadc8ba7d2d` backport，7.1-r11） |
| minorum/linux `3a1ea769`（mt6785-mainline MR !2） | 1 個 VENDOR IMPORT 提交 | 原廠 `drivers/misc/mediatek`（WMT、BTIF、gen4m Wi-Fi，約 50 萬行前移植）；不匯出成補丁，由 APKBUILD 下載原始碼包在 `prepare()` 複製 |
| begonia-dev（本專案） | 103＋VENDOR IMPORT | 板級支援、Wi-Fi／藍牙移植、各子系統修正 |
| kalpak（kalpakprod/mt6785-linux，rosemary，同 SoC） | 0（只參考） | 比對做法；看門狗修正、UFS lane 等都是自行寫最小修改，沒有直接套用（kalpak 版本標註 LLM 輔助、未經審查） |

## 問題與解法

### KMIG-01 主線完全沒有 MT6785 支援；起點是 6.16

| 項目 | 內容 |
| --- | --- |
| 症狀 | v7.1 與 v7.4-rc5 都沒有任何提到 mt6785 的檔案；時脈、腳位、dtsi、顯示、UFS 全在 fork。 |
| 根因 | MT6785 支援只在 `mt6785-mainline/linux`（7.1 分支 `811c3c80`：v7.1 之上 115 補丁、117 檔、約 +12.2k 行）；mt6785-mainline 的分支只有 `6.16`、`7.1`、`battery-downstream`。 |
| 解法 | 專案起點是 Nura 原版 `linux-postmarketos-mediatek-mt6785` 6.16.4（mt6785-mainline 6.16 分支）；6.16.4-r2 改用 minorum/linux `3a1ea769`（MR !2）以取得內建 Wi-Fi；6.16.4-r3 加 reboot-mode。「換 kernel 版本」等於把 fork 補丁 rebase 到新版，再加 Wi-Fi 前移植與本專案補丁。 |
| 補丁／套件 | `pmaports-patches/0001`～`0003`（6.16） |
| 上游查證 | v7.1、v7.4-rc5（`fe6ff8d5d`）、mt6785-mainline/linux |
| 驗證 | — |
| 狀態 | 事實（主線至 v7.4-rc5 仍無 MT6785） |
| 原始紀錄 | [docs/03](../03-WiFi與OTG最小整合-2026-11-30.md)；[docs/05](../05-Linux7.4移植評估-2026-11-30.md)「現況」 |

### KMIG-02 第一次 7.4-rc5 試移植（2026-11-30）：11 個衝突、80 個編譯錯誤

| 項目 | 內容 |
| --- | --- |
| 症狀 | fork 的 115 補丁有 104 個直接套上、11 個 cherry-pick 衝突；`make LLVM=1 -k Image.gz modules dtbs` 80 個錯誤，沒產生 Image。 |
| 根因 | 上游在 7.1→7.4 改了同一檔案：面板 `panel-novatek-nt36672a`（2 個，上游把指令表重構成 `mipi_dsi_multi_context`，約 520 行）、觸控 `novatek-nvt-ts`（5 個連鎖）、背光 `lm36274`（2 個）、DT binding clock（含 `mediatek,mt6785-clk.h`）與 lvts-thermal。編譯錯誤來自衝突補丁被跳過的連帶（時脈 12 檔、DTS、lvts 找不到 `MT6785_*`）、`mt6785-mmsys.h` 的 `MMSYS_ROUTE` 參數改變（19 個）、Wi-Fi／BTIF 37 個以上。 |
| 解法 | 只做評估（worktree `~/nura/eval/wt-74`、分支 `eval-7.4-mt6785`，錯誤紀錄 `~/nura/eval/build74.log`），未實作；結論見 KMIG-05。 |
| 補丁／套件 | 無 |
| 上游查證 | v7.4-rc5、mt6785-mainline 7.1 |
| 驗證 | 評估結果 |
| 狀態 | 評估完成；後由 7.3 rebase（KMIG-07）與 7.4 遷移（KMIG-14～）取代 |
| 原始紀錄 | [docs/05](../05-Linux7.4移植評估-2026-11-30.md)「結果 1」「結果 2」 |

### KMIG-03 原廠 Wi-Fi 驅動的 kernel API 變化

| 項目 | 內容 |
| --- | --- |
| 症狀 | 6.16 的 WMT／gen4m 前移植在新 kernel 編不過；7.1 上設定 tx power 遇到 NULL wdev 會 oops。 |
| 根因 | cfg80211 `ops` 多數回呼第二參數 `net_device` → `wireless_dev`；`add/del/get/set_key` 的 `bool pairwise` → `enum nl80211_key_type`（7.4）；`set_wiphy_params`、`set/get_tx_power` 多 radio 索引；`mgmt_tx`、`remain_on_channel` cookie 參數改變（7.3）；移除 `linux/of_gpio.h`、`alarm_start_relative()`、`strncpy()`、`ndo_do_ioctl`。 |
| 解法 | 7.1：補丁 0006（cfg80211／GPIO／syscore API 移植，擋下 NULL wdev 的 tx power 設定），0004 Kconfig／Makefile 接線與 DT，0005 clang `(void)` 原型，0007 只建一個 station 介面。7.3：見 KMIG-08。7.4：見 KMIG-17。 |
| 補丁／套件 | 7.1 系列 0004～0007 |
| 上游查證 | 主線與 linux-next 沒有 MT6785 conn/Wi-Fi；MR !2 是唯一人工移植版本；mt76 是否支援此 SoC 未確認 |
| 驗證 | 7.1 實機連線約 130 Mbit/s |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/05](../05-Linux7.4移植評估-2026-11-30.md)「結果 2. 編譯」；[docs/06](../06-Linux7.1移植與Wi-Fi-2026-12-01.md)「套件內容」 |

### KMIG-04 7.x config 遷移：選項型別改變

| 項目 | 內容 |
| --- | --- |
| 症狀 | 7.x 部分選項型別改變，例如 IPv6 不能再 `=m`。 |
| 根因 | 上游 Kconfig 改變。 |
| 解法 | 以舊 config 在正確的工具鏈下 `olddefconfig`（7.3 用 7.1-r43 config；7.4 用 7.3 config），再逐項檢查消失的選項（KMIG-20）。不要在 VM 的 Ubuntu clang 下跑 olddefconfig 後直接提交（[BUILD-ENV](BUILD-ENV.md) ENV-12）。 |
| 補丁／套件 | — |
| 上游查證 | — |
| 驗證 | — |
| 狀態 | 評估完成，之後每次換版照此處理 |
| 原始紀錄 | [docs/05](../05-Linux7.4移植評估-2026-11-30.md)「工作量估計與建議」 |

### KMIG-05 決定：不自行 rebase 7.4，改用 Dinolek 的 7.1（MR !8852）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 設計決定。 |
| 根因 | 2026-11-30 評估認為自行 rebase 115 補丁維護成本高（AGENTS.md 上游優先第 6、7 條），建議等 fork 作者出新分支。 |
| 解法 | 改用 Dinolek 的 Linux 7.1（nura/pmaports!8852）：mt6785-mainline/linux tag `7.1-r0`（`811c3c80`），補丁系列 `pmaports-patches/linux-7.1/`（基準 pmaports `499ee5fd9c`）。保留 6.16 已可用的內建 Wi-Fi、OTG、reboot-mode。kernel 子套件改用 `$pkgname-kernel-any`＋`provider_priority`（同 `device-lenovo-21bx`）：從 device 6-r3 升級會自動帶入 `-kernel-csot`，Tianma 面板要改裝 `device-xiaomi-begonia-kernel-tianma`。韌體改用 firmware MR !1（`33aa9fe1`，Dinolek `ea59e1c1` 的超集，多 7 個 connectivity blob）。 |
| 補丁／套件 | kernel 7.1-r0 起；device 7-r2 起 |
| 上游查證 | mt6785-mainline/linux、Dinolek MR !8852、pmaports `device-lenovo-21bx` |
| 驗證 | 7.1-r2 連續 5 小時 49 分無重置（加 vmodem always-on 後）；r3／r4 Wi-Fi、OTG、fastboot 正常。 |
| 狀態 | 已解決；後由 7.3（KMIG-07）取代 |
| 原始紀錄 | [docs/05](../05-Linux7.4移植評估-2026-11-30.md)；[docs/06](../06-Linux7.1移植與Wi-Fi-2026-12-01.md)「上游來源與選擇」「升級注意」 |

### KMIG-06 補丁編號規則與 7.1-r21 的重排

| 項目 | 內容 |
| --- | --- |
| 症狀 | 不同文件提到的「0008」「0010」指的不是同一個補丁。 |
| 根因 | 有三套編號：(a) kernel 補丁（APKBUILD 裡的 `NNNN-*.patch`），每個 kernel 系列各自編號；(b) repo `pmaports-patches/` 的 pmaports 提交匯出編號；(c) 7.1-r21 重排。 |
| 解法（對照規則） | **7.1 系列 kernel 補丁**：0001 起為 begonia 自有（`git format-patch --start-number 8 … ec450b64ec..HEAD` 產生 0008 起的新補丁）；7.1-r21 起原本的 0008（AUXADC scale）改為 backport 上游 `3032c3811a8b`，原 0008 中本專案自有的部分縮成「新的 0009」，之後的編號跟著變。**7.3 系列**：`git format-patch v7.3.7..begonia-7.3` 共 175 個：0001～0115 mt6785-mainline、0116 meow、0117～0175 begonia（含 7.1 時代的補丁重新編號），之後新增 0176～0218。**7.4 系列**：0001～0218 檔名與 7.3 相同，0219 gen4m 7.4 修正，r1 加 0220、0221，r2 加 0222，共 222 個。**repo 匯出**：`pmaports-patches/`（6.16：0001～0003）、`linux-7.1/`（0001～0031）、`linux-7.3/`（0001～0023）、`linux-7.4/`（0024～0027，接續 7.3 編號）。`linux-7.3/0010` 是 device 7-r12 的提交，與 7.1 kernel 補丁 0010 無關。 |
| 補丁／套件 | — |
| 上游查證 | — |
| 驗證 | — |
| 狀態 | 規則記錄。提到補丁編號時要註明是哪個 kernel 系列 |
| 原始紀錄 | [docs/12](../12-自寫機制清查-2026-12-01.md)；[docs/16](../16-交接-2026-12-02.md)「kernel 樹與分支」；[docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第九節；[docs/29](../29-Linux7.4上機測試-2026-12-07.md) 第一節 |

### KMIG-07 決定 rebase 到主線 7.3 穩定版並自行維護 kernel

| 項目 | 內容 |
| --- | --- |
| 症狀 | mt6785-mainline 上游只有 `7.1`／`7.1-r0`，沒有 7.2 以後的版本。 |
| 根因 | 上游 mt6785-mainline 停在 7.1。 |
| 解法 | 使用者決定 kernel 由本專案自己維護，rebase 到 **7.3 穩定版**（當時不選 7.4 rc）。基底 `v7.3.7`；分支 `begonia-7.3`（rebase 完成時 v7.3.7 之上 176 個提交，HEAD `9a9653a17d`）；建置輸出 `~/nura/eval/out73`，指令 `make -C wt-73 O=../out73 ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu- LLVM=1 -j8 Image.gz modules dtbs`。參考 remotes：`kalpak`（main、kit）、`stable`、`mm`、`mino`。 |
| 補丁／套件 | kernel 7.3.7-r0 起 |
| 上游查證 | mt6785-mainline（只有 7.1）；kalpak（rosemary） |
| 驗證 | 見 KMIG-12 |
| 狀態 | 已解決（設計決定） |
| 原始紀錄 | [docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第一、二節 |

### KMIG-08 7.1 → 7.3 rebase 的衝突

| 項目 | 內容 |
| --- | --- |
| 症狀 | rebase 到 v7.3.7 時多處文字衝突與 API 不相容。 |
| 根因 | 上游在 7.2／7.3 改了下表的介面。 |
| 解法 | 見下表。 |
| 補丁／套件 | 併入 7.3 系列各補丁；Wi-Fi 部分集中在 `begonia: connectivity: adapt the vendor WMT/BTIF/gen4m port to Linux 7.3` |
| 上游查證 | 見表中上游提交 |
| 驗證 | 7.3 實機：畫面、Wi-Fi、藍牙、觸控正常（KMIG-12） |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第三節 |

| 衝突 | 上游變更 | 處理 |
| --- | --- | --- |
| `MMSYS_ROUTE` 巨集簽名 | 7.3 改成 `MMSYS_ROUTE(from, fsid, to, tsid, …)` | `drivers/soc/mediatek/mt6785-mmsys.h` 全部改寫成新簽名 |
| `strncpy` 被移除 | 上游 `079a028d63` | WMT／BTIF／gen4m 改用 `memcpy_and_pad(dst, n, src, strnlen(src, n), 0)` |
| `alarm_start_relative` 改名 | 7.3 改為 `alarm_start_timer` | 改成 `alarm_start_timer(alarm, expires, true)`（哪個驅動文件未寫） |
| cfg80211 `remain_on_channel`／`mgmt_tx` | 上游 `914781c72813`：cookie 改以值傳入、由 cfg80211 事先指定；`remain_on_channel` 多 `const u8 *rx_addr` | gen4m 以 `CFG80211_VERSION_CODE` 條件編譯兩種簽名 |
| mt6359 `ldo_vcn33_[12]_wifi`／`_bt` | 上游 `c991e458a4` 合併成 `ldo_vcn33_[12]`，且沒有電壓範圍 | begonia DT 自己補 2.8～3.5 V |
| mt6359 RTC compatible | 改成 `"mediatek,mt6359-rtc", "mediatek,mt6358-rtc"` | DT 改用新 compatible |
| nt36672a 面板驅動 | 上游 `a89d9a327d` 改寫成 `mipi_dsi_multi_context` 風格 | begonia 初始化序列改寫成同風格函式 |
| audsys／lvts binding、`drivers/misc` Kconfig、novatek-nvt-ts-core | 上游與本地同時修改 | 手動解；novatek-nvt-ts-core 採本專案版本 |

### KMIG-09 7.2 上游改動造成的回歸：UFS lane 數不符

| 項目 | 內容 |
| --- | --- |
| 症狀 | 7.3 開機黑屏、沒有網路；journal 顯示 `Tx lane mismatch [config,reported] [2,1]`、`link startup failed -67`，rootfs 找不到，initramfs 進 debug shell。 |
| 根因 | 上游 `e72323f3b0`（7.2）「scsi: ufs: core: Configure only active lanes during link」在 lane 數與 DT 不符時讓 link startup 失敗。DT 沒寫時預設 2，begonia 實際只接 1 條（7.1 `power_info`：HS-G3、1 lane）。 |
| 解法 | kernel 提交 `bd70f42dc1`，DT 加 `lanes-per-direction = <1>`。 |
| 補丁／套件 | 7.3.7-r0 起 |
| 上游查證 | 上游 `e72323f3b0`；kalpak rosemary `16116edfbc` 同樣做法 |
| 驗證 | 7.3 UFS rootfs 正常 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第七節之 1 |

### KMIG-10 7.2 上游改動造成的回歸：nt36672a 面板 DSI HS clock

| 項目 | 內容 |
| --- | --- |
| 症狀 | `Wait DSI IRQ(0x00000002) Timeout`、`sending dcs data ff 25 failed: -62`，面板不亮。 |
| 根因 | 上游 `3e191eddbd`（7.2，已回補 stable 7.1.x）「drm/mediatek: mtk_dsi: Enable HS clock only at pre-enable」；begonia 沒有 `MIPI_DSI_MODE_LPM`，DCS 用 HS 送，面板 prepare 比 DSI pre_enable 早，HS clock 還沒開。 |
| 解法 | kernel 提交 `479ca141ad`，nt36672a 設 `prepare_prev_first`。 |
| 補丁／套件 | 7.3.7-r0 起 |
| 上游查證 | 上游 `3e191eddbd`；同類修正 `0a08168d2d`「drm/panel: ebbg-ft8719: Set prepare_prev_first」 |
| 驗證 | 畫面、背光、fbcon 正常（使用者確認） |
| 狀態 | 已解決。7.1 若升到含 `3e191eddbd` 的 stable 也要此修正，但 7.1 已不維護 |
| 原始紀錄 | [docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第七節之 2 |

### KMIG-11 本地 DT 錯誤：i2c5 pin 群組少一個 `};`

| 項目 | 內容 |
| --- | --- |
| 症狀 | 7.3 上 pinctrl-paris 拒絕 `missing pins property in node i2c6-pins`，i2c5（`11016000`）沒 probe，MT6360 全部不見；7.1 一直有 `fuel-gauge: deferred probe pending`。 |
| 根因 | 加入 TFA9874 的提交 `cad1f37033` 在 `i2c5-pins` 少了 `};`，`i2c6-pins` 變成它的子節點（7.1 也有，只是 7.1 沒有拒絕）。 |
| 解法 | kernel 提交 `9a9653a17d` 補上括號。 |
| 補丁／套件 | 7.3.7-r0 起 |
| 上游查證 | 無（本地錯誤） |
| 驗證 | 7.3 電量計 100% Full 4.305 V、mt6360 充電器 online、TCPM PD 5 V 2 A |
| 狀態 | 已解決（7.3）；因 7.1 不再維護，不回補 |
| 原始紀錄 | [docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第七節之 3、第十節 |

### KMIG-12 7.3 首次上機與打包 7.3.7-r0

| 項目 | 內容 |
| --- | --- |
| 症狀 | — |
| 根因 | — |
| 解法 | 先以手動映像 `boot73-r3.img`（kernel `7.3.7-00175-g479ca141ad03`，cmdline 為 r48 去掉 `quiet splash` 與 `irqchip.gicv3_pseudo_nmi=1`，rootfs 另放該版模組）驗證。再打包：VM pmaports 新分支 `begonia-7.3`（從 `begonia-7.1` r43 提交 `2312ad87da` 開出），提交 `f3dd0c1df2`；原始碼 `linux-7.3.7.tar.xz`（cdn.kernel.org，sha256 與 `sha256sums.asc` 相符）；補丁 175 個；`drivers/misc/mediatek` 仍由 minorum/linux `3a1ea769` 原始碼包在 `prepare()` 複製（已比對內容相同）；config 用 7.1-r43 config `olddefconfig`，與實測 config 只差除錯選項。7.1 r44～r48 的除錯修改（補丁 9996～9998、除錯 config）不帶進 7.3：在 `begonia-7.1` 上 `git stash`，另備份 `~/nura/eval/pmaports-r48-debug-backup/`。 |
| 補丁／套件 | kernel 7.3.7-r0（repo `pmaports-patches/linux-7.3/0001`） |
| 上游查證 | kernel.org sha256sums |
| 驗證 | 手動映像：開機約 20 秒可 ssh，UFS、Wi-Fi、藍牙、NFC、電量計、感測器、音效都在，7 秒進 fastboot；自行重置仍存在（4/10，之後由 7.3.7-r1 看門狗修正解決）。套件：模組 1207 個與 `out73` 相同、csot／tianma dtb 反組譯相同，`apk add` 自動刷 boot，約 18 秒可 ssh，沒有失敗服務；建置約 47 分鐘。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第八、九節 |

### KMIG-13 7.1 不再維護；7.3 套件未同步最後幾個補丁

| 項目 | 內容 |
| --- | --- |
| 症狀 | 舊系列的修正要不要回補。 |
| 根因 | 使用者決定（2026-12-03）只做 7.3；7.4 上機後主線開發改到 7.4。 |
| 解法 | 看門狗、i2c5 等修正不回補 7.1。7.3 套件停在 7.3.7-r21：0220（磁力計 mount-matrix）、0221（dmic-mode）只在 7.3 kernel 樹、未打包；0222（觸控中斷順序）只 cherry-pick 到 `wt-73`。 |
| 補丁／套件 | — |
| 上游查證 | — |
| 驗證 | — |
| 狀態 | 7.1：不做。7.3 同步：未處理（文件未寫明原因） |
| 原始紀錄 | [docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第十節；[docs/29](../29-Linux7.4上機測試-2026-12-07.md)「磁力計 mount-matrix 實測」「觸控中斷順序修正」 |

### KMIG-14 7.4 遷移時機；沒有上游 MT6785 7.4 分支

| 項目 | 內容 |
| --- | --- |
| 症狀 | 7.3 非 LTS，預計 2027 年初停止維護。 |
| 根因 | 2026-12-06 時 7.4 是 rc5（2026-11-29）；7.3.8（2026-12-06）仍維護；最新 LTS 6.18；7.4 是否成為 LTS、正式版日期未確認。mt6785-mainline 沒有 7.3／7.4 分支，kalpak 在 7.3.4。 |
| 解法 | 原建議（docs/27）：先建 `begonia-7.4` 分支準備，7.4 正式版再 rebase、打包 7.4.0；不建議把手機換成 rc。使用者同意先準備。**後來改變**：2026-12-07 使用者要求把 7.4_rc5 推上手機測試（docs/29），之後發布版就是 7.4_rc5。理由：支援期、與 Z01R（`7.4_rc1_git20261102_p61`）同基底、日後可能改用 RTC nvmem。代價：rc 不穩、全部重驗、無 `fastboot boot`。 |
| 補丁／套件 | — |
| 上游查證 | kernel.org 主線與穩定版、mt6785-mainline、kalpak（`main` 7.3.4，2026-11-28）、Z01R |
| 驗證 | 不適用 |
| 狀態 | 已決定（自行 rebase；7.4.0 正式版遷移尚未做） |
| 原始紀錄 | [docs/27](../27-Linux7.4遷移評估-2026-12-06.md) 第一、三、四節；[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### KMIG-15 218 個提交試搬到 v7.4-rc5 的模擬

| 項目 | 內容 |
| --- | --- |
| 症狀 | 要先評估衝突量。 |
| 根因 | — |
| 解法 | VM bare repo 用 `git merge-tree --write-tree --merge-base` 逐一模擬 cherry-pick（不建工作樹、不編譯），腳本與結果 `local/logs/eval74/sim74.sh`、`sim74.out`。結果：199 直接套用、19 衝突、0 已被上游收錄；實際衝突來源 8 處（KMIG-16），其餘 11 個是 `mt6785-xiaomi-begonia-common.dtsi` 的連鎖衝突。顯示、SoC、電源域、UFS、IOMMU、SMI、音效、時脈目錄在 7.3.7→7.4-rc5 共 145 檔變動，文字合得進去，語意回歸靠實機。比 docs/05 的 80 個編譯錯誤少很多。 |
| 補丁／套件 | — |
| 上游查證 | v7.4-rc5 |
| 驗證 | 模擬結果 |
| 狀態 | 評估完成 |
| 原始紀錄 | [docs/27](../27-Linux7.4遷移評估-2026-12-06.md) 第二節 |

### KMIG-16 7.3 → 7.4 的 8 處衝突

| 項目 | 內容 |
| --- | --- |
| 症狀 | 見下表。 |
| 根因 | 上游 7.4 重構或新增功能碰到同一檔案。 |
| 解法 | 見下表。`begonia-7.4` 的 DTS 處理後與 begonia-7.3 相同。 |
| 補丁／套件 | 併入 7.4 系列 0001～0218 |
| 上游查證 | v7.4-rc5 原始碼 |
| 驗證 | 7.4 編譯 0 錯誤 0 警告；上機回歸見 KMIG-23 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/27](../27-Linux7.4遷移評估-2026-12-06.md) 第二、三、五節 |

| 檔案 | 上游 7.4 變更 | 處理 | 驗證 |
| --- | --- | --- | --- |
| `rtc-mt6397.c`（reboot-mode 進 fastboot） | 新增 RTC spare 位元組 nvmem（+93 行），用 `RTC_AL_*` 高位元組 | 保留上游 nvmem，再加本專案 reboot-mode（`RTC_PDN1` bit 13，不重疊）；不能直接改用 nvmem，因為 LK 讀的是 `RTC_PDN1` | 編譯通過；fastboot 旗標文件未單獨記錄 |
| `mtk_wdt.c`（panic 重置保留 DRAM） | 大改：新增 mt6589、mt8167、init／deassert 流程 | 併入重構，DDR reserve 與 panic notifier 保留，start/stop 改讀改寫以保住 DDR_RESERVE 位元 | 10 輪重開閒置 pstore 0（未專門測 panic） |
| `stk3310.c`（runtime PM） | 加入 chip_info 與 STK36C61（+203），但仍無 runtime PM | 依 7.4 的 `chan->address` 寫法重寫本專案補丁 | 光感、距離有讀值 |
| `mediatek,mt6397.yaml`（system-power-controller） | 新增 `#sound-dai-cells`、RTC nvmem-layout、efuse | 兩邊都保留 | 編譯通過 |
| `leds-lm36274.c`／`lm36274_bl.c` | 全樹改用 `devm_kzalloc_obj()` | 改用新 API | 背光 1503 |
| `generic-adc-battery.c` | 同上 | 改用 `devm_kzalloc_obj(s)` | 充電 91% Charging |
| `drivers/misc/Makefile`（接上原廠 Wi-Fi） | 上游多一行 | 兩邊都保留 | Wi-Fi 連線 |
| `mt6785.dtsi`（efuse、LVTS、溫度區） | 前項連帶 | 機械式處理 | 溫度區 19 個 |

### KMIG-17 gen4m Wi-Fi 驅動的 7.4 API 修正

| 項目 | 內容 |
| --- | --- |
| 症狀 | 原廠 gen4m 在 7.4 編譯失敗。 |
| 根因 | cfg80211 金鑰 ops 的 `bool pairwise` 改為 `enum nl80211_key_type`；`ndo_do_ioctl` 移除（7.3 上只剩 ieee802154 呼叫，gen4m 的 hook 本來就不會被叫到）。cfg80211 在 7.3→7.4 其餘只新增選用 ops（`update_beacon`、`*_unlocked` 等）。 |
| 解法 | 提交 `04b2312f78`（7.4 系列 0219）：照 mac80211 寫法換算 key type；兩處以 `KERNEL_VERSION(7, 4, 0)` 區隔，不影響 7.3。 |
| 補丁／套件 | 7.4 系列 0219（7.4_rc5-r0 起） |
| 上游查證 | mac80211 寫法 |
| 驗證 | 編譯 0 錯誤 0 警告；7.4 上 Wi-Fi 連線、整晚換鑰正常 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/27](../27-Linux7.4遷移評估-2026-12-06.md) 第二、五節；[docs/29](../29-Linux7.4上機測試-2026-12-07.md) 第一節 |

### KMIG-18 `begonia-7.4` 編譯與 7.4_rc5-r0 打包

| 項目 | 內容 |
| --- | --- |
| 症狀 | — |
| 根因 | — |
| 解法 | `begonia-7.4` 基於 v7.4-rc5，220 個提交（7.3 的 218＋0218 開機亮度＋gen4m 修正），`Image.gz modules dtbs` 完成。打包：pmaports `begonia-7.4`（從 `begonia-7.3` 開出）提交 `d18053709d`（repo `pmaports-patches/linux-7.4/0024`）；`pkgver=7.4_rc5`、`pkgrel=0`；原始碼改用 torvalds snapshot `linux-7.4-rc5.tar.gz`（寫法照 pmOS `linux-postmarketos-mainline` 7.4_rc4）；補丁 0001～0219（vendor import 仍由 conn 原始碼包提供）；`pmbootstrap build --force`。 |
| 補丁／套件 | kernel 7.4_rc5-r0 |
| 上游查證 | pmOS `linux-postmarketos-mainline` 7.4_rc4 |
| 驗證 | 驗證建置 0 錯誤、0 警告、modpost 無警告，1205 個模組，vendor btif、wmt_drv、btmtk_wmt、wlan_gen4m 都編得出來。套件約 47 MiB、kernel release `7.4.0-rc5`；建置約 8 小時 45 分（[BUILD-ENV](BUILD-ENV.md) ENV-11）。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/27](../27-Linux7.4遷移評估-2026-12-06.md) 第五節；[docs/29](../29-Linux7.4上機測試-2026-12-07.md) 第一、三節 |

### KMIG-19 7.4 移除 C binder，改用 Rust binder

| 項目 | 內容 |
| --- | --- |
| 症狀 | `olddefconfig` 後 binder 消失；7.4 只剩 `ANDROID_BINDER_IPC_RUST`。 |
| 根因 | 上游 7.4 移除 C binder。 |
| 解法 | 開 `CONFIG_RUST=y`＋Rust binder；makedepends 加 `clang-libclang rust rust-bindgen rust-src rustfmt`（與 mainline 相同）。Rust binder 只提供 binderfs：沒有 `/dev/binder`，掛 binderfs 後有 binder、hwbinder、vndbinder（Waydroid 本來就用 binderfs）。只編 kernel 時也需要 Rust 工具鏈與 bindgen（BUILD.md 第 6 節）。 |
| 補丁／套件 | kernel 7.4_rc5-r0 config |
| 上游查證 | pmaports `kconfigcheck.toml`（`>=7.4_rc1` aarch64 waydroid／rust 類別要求 `ANDROID_BINDER_IPC_RUST=y`）、pmOS `linux-postmarketos-mainline` 7.4_rc4 |
| 驗證 | 回歸表 binder 項為 binderfs（Rust）；`kconfig check` 的 `category:waydroid category:rust` 通過。2026-12-12 實測 Waydroid：r6 的 binder mmap 一律 EINVAL（`CONFIG_SCHEDSTATS=n` 時 bindgen 把 `task_struct` 的 `mm` 放錯位置，Rust-for-Linux issue 1269）；r7 cherry-pick 上游 `db75368a8696`「rust: bindgen: Preserve sched_statistics alignment」（補丁 0232）後 Waydroid 正常。 |
| 狀態 | 已解決（7.4_rc5-r7）；7.4 正式版已收入上游 `db75368a8696`，7.4-r0 起拿掉 0232（docs/37） |
| 原始紀錄 | [docs/29](../29-Linux7.4上機測試-2026-12-07.md) 第二節、[docs/32](../32-Plasma-Mobile與Waydroid-2026-12-12.md) |

### KMIG-20 7.4 `olddefconfig` 後消失的其他 17 個選項

| 項目 | 內容 |
| --- | --- |
| 症狀 | 7.4 `olddefconfig` 少了 19 個選項（binder 2 個以外的 17 個）。 |
| 根因 | KVM／VMA lock／MMU gather 等架構自動選項（7.4 改無條件或改名）、`GOOGLE_*`（移到 `drivers/firmware/coreboot`）、`VIDEO_MAX96712`、`RUSTC_SUPPORTS_ARM64`、`CPU_LITTLE_ENDIAN`（改名）。 |
| 解法 | 逐項確認後不需處理。 |
| 補丁／套件 | — |
| 上游查證 | v7.4 Kconfig |
| 驗證 | — |
| 狀態 | 已解決（確認不需處理） |
| 原始紀錄 | [docs/27](../27-Linux7.4遷移評估-2026-12-06.md) 第五節；[docs/29](../29-Linux7.4上機測試-2026-12-07.md) 第二節 |

### KMIG-21 `ARM64_BTI_KERNEL` 在 7.4 變成關閉

| 項目 | 內容 |
| --- | --- |
| 症狀 | 7.4 套件的 BTI kernel 選項關閉（VM Ubuntu clang 18 的驗證建置卻是開的）。 |
| 根因 | 7.4 在 clang ≥ 21 時停用（`depends on !CC_IS_CLANG \|\| CLANG_VERSION < 210000`，LLVM issue 215547），Alpine 是 clang 23。 |
| 解法 | 接受上游決定；pmOS mainline 也沒有開。config 以套件實際的 `/boot/config` 為準。 |
| 補丁／套件 | — |
| 上游查證 | v7.4 Kconfig、LLVM issue 215547、pmOS mainline |
| 驗證 | — |
| 狀態 | 接受上游 |
| 原始紀錄 | [docs/29](../29-Linux7.4上機測試-2026-12-07.md) 第二、三節 |

### KMIG-22 kernel config 補齊 `pmbootstrap kconfig check`（7.4_rc5-r3）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 發布前 `pmbootstrap kconfig check linux-postmarketos-mediatek-mt6785` 失敗 9 項：`CONFIG_NFT_FIB_INET`、`CONFIG_NFT_FIB_NETDEV`、`CONFIG_NF_TABLES_NETDEV`（category:containers）、`CONFIG_ISO9660_FS`、`CONFIG_JOLIET`（filesystems）、`CONFIG_BLK_DEV_SR`（usb）、`CONFIG_LSM should be set to "landlock,lockdown,yama,loadpin,safesetid,selinux,smack,tomoyo,ipe,bpf"`、`CONFIG_SECURITY_LOCKDOWN_LSM`、`CONFIG_SECURITY_LOCKDOWN_LSM_EARLY`（hardening），最後 `ERROR: kconfig check failed!`。 |
| 根因 | 繼承自 Nura 原 config 的選項不符合 pmaports 目前的 kconfigcheck 要求；缺 nftables netdev／fib 時 nftables 防火牆規則無法生效。 |
| 解法 | 補齊上述 9 項（nftables 三項讓防火牆生效；ISO9660、JOLIET、BLK_DEV_SR 支援光碟映像／光碟機；lockdown LSM 與 LSM 字串）。連帶開了 `MODULE_SIG`（未強制驗證）。pkgrel 升為 7.4_rc5-r3。 |
| 補丁／套件 | kernel 7.4_rc5-r3（發布分支 `begonia-release` 提交 `4aac98edc4`，訊息「kernel config passes pmbootstrap kconfig check (nftables firewall, ISO9660/sr, lockdown LSM)」） |
| 上游查證 | pmaports kconfigcheck（`https://postmarketos.org/kconfig`） |
| 驗證 | 2026-12-08 19:06:36 `kconfig check succeeded!`。r3 套件 19:07 開始建置，上機驗證尚未記錄（未確認）。 |
| 狀態 | 部分解決（config 通過檢查；實機未驗證） |
| 原始紀錄 | 開發紀錄 docs/ 尚未記載；VM `~/.local/var/pmbootstrap/log.txt`（2026-12-08 19:04～19:07）；[BUILD.md](../BUILD.md) 第 3 節 |

### KMIG-23 7.4 上機、回歸測試與回退方法

| 項目 | 內容 |
| --- | --- |
| 症狀 | 換 7.4 有風險；7.3 模組會被 7.4 套件取代、無 `fastboot boot`。 |
| 根因 | — |
| 解法 | 上機前備份 `local/backups/boot-7.3.7-r21-d19-20261207.img`（sha256 `48418d53…`）；`apk add --allow-untrusted` 自動重做 initramfs 並刷 boot。回退：手機上 `apk add --allow-untrusted linux-postmarketos-mediatek-mt6785-7.3.7-r21.apk` 後重開；開不了機則 fastboot 刷上述備份，再補裝 r21 套件。之後的 7.4 修正：r1（0220 磁力計 mount-matrix、0221 dmic-mode）、r2（0222 觸控中斷順序）、r3（KMIG-22）。 |
| 補丁／套件 | 7.4_rc5-r0～r3 |
| 上游查證 | 不適用 |
| 驗證 | 重開一次就進 7.4。自動回歸（7.3.7-r21 對 7.4_rc5-r0）：開機 running 無失敗服務、載入模組 97／97、dmesg 錯誤 3 行相同、警告 22→17、Wi-Fi 5745 MHz 433 Mbit/s、藍牙、背光、DRM、9 個 IIO、音效播放錄音、充電、19 個溫度區都相同；binder 由 `/dev/binder` 變 binderfs；28 分鐘無自行重開。使用者在場（2026-12-07）：觸控、喇叭、耳機、熄屏、s2idle、Xfce 旋轉、OTG、SD 卡、關機、擴充座全部通過。整晚 Wi-Fi 換鑰 9 次無斷線；連續重開＋閒置 10/10。回退流程未實際演練。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/29](../29-Linux7.4上機測試-2026-12-07.md) 第四、五節與測試總表 |

### KMIG-24 reboot-mode 補丁與 RTC nvmem 的上游化方式

| 項目 | 內容 |
| --- | --- |
| 症狀 | 本專案的 `rtc-mt6397` reboot-mode 補丁是自寫的，7.4 上游又新增了 RTC nvmem。 |
| 根因 | 上游 nvmem 只開放 `RTC_AL_HOU`～`RTC_AL_MTH` 高位元組，不含 LK 讀的 `RTC_PDN1`。 |
| 解法 | 目前在 7.4 兩者並存（KMIG-16）。送上游時要討論：把 `RTC_PDN1` 做成 nvmem cell 改用標準 `nvmem-reboot-mode`，或沿用直接註冊 reboot-mode，並補 DT binding（7.1 系列 0017 已有 binding 修正）；先在 linux-mediatek 討論。7.4 評估時 DT 改放 `mt6785-xiaomi-begonia-common.dtsi`。LK 能否改讀 spare 位元組未確認。 |
| 補丁／套件 | 7.4 系列 `rtc: mt6397: support reboot-mode for begonia fastboot` |
| 上游查證 | v7.4-rc5 `rtc-mt6397` |
| 驗證 | — |
| 狀態 | 未解決（待使用者同意送上游） |
| 原始紀錄 | [docs/04](../04-從Linux重開進fastboot調查-2026-11-30.md)「上游化備註」；[docs/05](../05-Linux7.4移植評估-2026-11-30.md)；[docs/27](../27-Linux7.4遷移評估-2026-12-06.md) 第二節 |

### KMIG-25 回饋上游（尚未推送）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 所有 kernel 與 pmaports 提交都沒有推送到任何上游。 |
| 根因 | 對外動作需使用者同意。 |
| 解法 | 待回饋清單：**Linux**：mt6359-accdet 比對表、TFA9874 驅動、MT6785 AFE／機器驅動、auxadc VBAT 遮罩與 IBAT、mtk_wdt DDR reserve、mtk_iommu reserved regions、ti-lmu 固定 id、mt6360 充電（7.1 系列 0011／0016、0009／0012）、rtc reboot-mode；**mt6785-mainline MR !2**：Wi-Fi／藍牙／WMT 堆疊（7.1 系列 0005～0007、0013～0015、0019～0022）、DT 修正；**pmaports**：buffybox 拆 systemd 子套件、buffyboard unit 修正、console UI 電源鍵／熄屏；**buffybox**：熄屏觸控、unblank 重畫、getty drop-in 的 `kill`；**pmbootstrap**：/boot fsck 欄位。 |
| 補丁／套件 | — |
| 上游查證 | — |
| 驗證 | — |
| 狀態 | 未解決（待使用者同意） |
| 原始紀錄 | [docs/04](../04-從Linux重開進fastboot調查-2026-11-30.md)；[docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)「之後可上游化」；[docs/12](../12-自寫機制清查-2026-12-01.md)「可回饋上游」；[docs/16](../16-交接-2026-12-02.md)「三、規則與習慣」「五、待辦」 |

## 試過但不採用的做法

| 做法 | 結果 | 為什麼放棄 |
| --- | --- | --- |
| 2026-11-30 等 fork 作者出 7.3／7.4 分支，不自行 rebase | 改用 Dinolek 7.1 | 上游停在 7.1，最後仍需自行維護（KMIG-07） |
| 7.4 rc 期間只準備、等 7.4.0 再上機（docs/27 原建議） | 2026-12-07 使用者要求直接上 7.4_rc5 | 使用者決定；7.4_rc5 實機回歸全數通過 |
| 直接採用 kalpak 的看門狗修正 `365ad2b4ed` | 未套用 | 標註 LLM 輔助、未經審查；自行寫最小修改 |
| 7.4 上改用上游 RTC nvmem 取代 reboot-mode 補丁 | 不可行 | LK 讀 `RTC_PDN1`，不在 nvmem 範圍（KMIG-24） |
| 7.3.7-r14／r15 改 kernel 載入位址＋EL2 timer PPI 12 | 開不了機 | 見 [BUILD-ENV](BUILD-ENV.md) ENV-22；PPI 12 提交留在 `try-el2-timer-ppi12` 分支 |

## 未解決與待確認

- kernel 7.4_rc5-r3 的實機驗證（kconfig 9 項、`MODULE_SIG`）尚未記錄；nftables 防火牆是否實際生效未確認。
- 7.4.0 正式版已遷移（7.4-r1，docs/37）；7.4 是否 LTS 未確認。
- 7.3 套件未同步 0220～0222（KMIG-13）。
- 7.4 上未重跑開機畫面交接 100 輪（docs/20 方法）。
- 7.4 的 `mtk_wdt` 合併後未專門測 panic 重置保留 DRAM；`rtc-mt6397` 合併後的 fastboot 旗標文件未單獨記錄。
- 所有補丁都未送上游（KMIG-25）。

## 接手提示

- 換新主線版本的流程（7.4 已驗證可行）：bare repo 上用 `git merge-tree --write-tree --merge-base` 模擬所有提交 → 只處理實際衝突來源 → 在 `wt-NN` 編 `Image.gz modules dtbs`（0 錯誤 0 警告）→ 以舊 config 在 Alpine 工具鏈 `olddefconfig`，逐項檢查消失的選項 → `pmbootstrap kconfig check` → 打包 → 備份 boot → 上機 → 跑 docs/29 的自動回歸表、在場測試、整晚換鑰、10 輪重開閒置、開機交接 100 輪。
- 已知會碰到的熱點：原廠 Wi-Fi（gen4m 的 cfg80211 回呼，用 `KERNEL_VERSION` 條件編譯）、`rtc-mt6397`、`mtk_wdt.c`、`stk3310.c`、`mt6785-mmsys.h`、nt36672a 面板、`mt6785-xiaomi-begonia-common.dtsi` 連鎖衝突。
- 主線語意回歸不會出現在編譯錯誤：7.2 的 UFS lane 與 DSI HS clock 都是開機黑屏才發現。黑屏時先刷回能開的版本，用持久 journal（`journalctl -b -1`）看失敗那次開機。
- 遵守 AGENTS.md：最多兩個 kernel 工作樹；移除舊工作樹用 `git worktree remove`，分支保留。
- 提到補丁編號時一律註明系列（7.1／7.3／7.4），見 KMIG-06。
