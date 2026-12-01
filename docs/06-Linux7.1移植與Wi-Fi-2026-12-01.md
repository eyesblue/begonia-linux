# Linux 7.1 移植與內建 Wi-Fi（2026-12-01）

目標：改用 Dinolek 的 Linux 7.1（nura/pmaports!8852），並保留 6.16 版已可用的
內建 Wi-Fi、OTG 周邊與「重開進 fastboot」。補丁系列在
`pmaports-patches/linux-7.1/`（基準：pmaports `499ee5fd9c`）。

## 上游來源與選擇

| 項目 | 來源 | 選擇理由 |
|---|---|---|
| kernel 7.1 | mt6785-mainline/linux tag `7.1-r0`（811c3c80），Dinolek MR !8852 | 上游 MT6785 維護樹，含兩種面板子套件 |
| 韌體 | firmware MR !1（33aa9fe1） | 是 Dinolek ea59e1c1 的超集，多了 7 個 connectivity blob |
| Wi-Fi 驅動 | mt6785-mainline/linux MR !2（minorum/linux 3a1ea769）的 `drivers/misc/mediatek` | Linux 主線與 linux-next 沒有 MT6785 conn/Wi-Fi 支援；MR !2 是唯一已人工移植的版本。mt76 是否支援此 SoC 尚未確認 |
| 重開進 fastboot | 主線 reboot-mode 框架 + rtc-mt6397 | LK 以 RTC_PDN1 bit 13 判斷（downstream `rtc_mark_fast()`）；詳見 docs/04 |
| 服務啟用方式 | pmaports 慣例 `80-<pkg>.preset`（如 device-powkiddy-x55） | 可用 `systemctl disable` 關閉 |
| kernel 子套件預設 | `$pkgname-kernel-any` + `provider_priority`（同 device-lenovo-21bx） | 升級時一定保有 kernel 與 deviceinfo |

## 7.1 開機約 30 秒重置

原因：LK 開著數據機，7.1 的 regulator late cleanup（開機 30 秒）把沒有使用者的
`vmodem` 關掉，SoC 隨即重置。以自動 fastboot 測試二分確認只需保留 `vmodem`
（vsram_md、vapu、vaud18、vbif28、vrf18 都可關）。修正：
`&mt6359_vmodem_buck_reg { regulator-always-on; }`（同 mt6358.dtsi）。

已知代價（未修）：實機量到 `md` 電源域為 on、`vmodem` on、`vsram_md` off，
數據機邏輯可能在沒有 SRAM 電源下持續漏電。根本作法是正確關閉並隔離 MD 電源域
或把 vmodem 設為 MD 域的 supply，需另外研究與量測耗電。

## 套件內容（7.1-r4 / device 7-r2）

- kernel：Wi-Fi 原始碼以固定 commit 的路徑壓縮檔（2.5 MB）下載，
  `prepare()` 先複製進樹再套補丁；pmaports 只放約 35 KB 的補丁：
  - 0002 rtc reboot-mode；0003 vmodem always-on
  - 0004 Kconfig/Makefile 接線與 DT：SoC 節點放 mt6785.dtsi（預設 disabled），
    carveout、DMA pool、PMIC、A-die 電源放 begonia-common.dtsi
  - 0005 clang 的 `(void)` 原型；0006 7.1 cfg80211／GPIO／syscore API 移植，
    並擋下 NULL wdev 的 tx power 設定（原本會 oops）
  - 0007 gen4m 只建一個 station 介面（不再有 wlan1）
- device：`mediatek-wifi` 服務只做 `modprobe wlan_gen4m` 與 `echo 1 > /dev/wmtWifi`
  （/dev/wmtWifi 在模組初始化時同步建立，不需等待）；不排在 NetworkManager 前面；
  kernel 沒有此驅動時直接略過。NetworkManager 只忽略 p2p0、ap0。

## 實機結果（2026-12-01，CSOT 面板）

- 7.1 穩定：r2 連續 5 小時 49 分無重置。
- Wi-Fi：連上 eyesblue，固定 IP `192.168.20.217`，約 130 Mbit/s；
  開機約 13 秒可從 Wi-Fi 連入；`mediatek-wifi.service` 約 1.5 秒，
  NetworkManager 不再被它阻擋。
- `reboot bootloader` 進 fastboot：r3、r4 都正常。
- OTG（r3）：USB hub、RTL8153 有線網卡（DHCP）、隨身碟 exFAT 與 SD 卡 FAT
  讀寫（sha256 驗證）都正常；USB 鍵盤未測。

## 升級注意

- 從 7-r1（以 `.wants` 連結啟用）升級時，preset 觸發器不會處理已存在的 unit，
  服務會變成停用；需手動一次 `sudo systemctl preset mediatek-wifi`。
  7-r1 只出現在這台測試機。新安裝會由 preset 自動啟用。
- 從 6.16 的 device 6-r3 升級，現在會自動帶入 `-kernel-csot`（優先度較高）；
  Tianma 面板的機器要改裝 `device-xiaomi-begonia-kernel-tianma`。

## 尚未處理

- vmodem 常開的耗電（見上）。
- Wi-Fi 驅動原有問題：CONN 電源域整段開機都開著、休眠時可能被 genpd 關掉；
  `wmt_drv` 初始化失敗後卸載可能 oops。（休眠與卸載已在 docs/11 修正，kernel 7.1-r8，未實機測；
  Wi-Fi 關閉時關掉 CONN 省電仍未做）
- 7.1 偶發 `vblank wait timed out`（開機 17–25 秒間，顯示路徑），
  沒有 Wi-Fi 的 7.1-r0～r2 也出現過，與本次修改無關。
- 電源鍵沒有動作、螢幕不會自動關閉（已在 docs/07 處理）。
- 電池電量（已在 docs/08 處理，kernel 7.1-r5）。
