# 從 Linux 直接重開進 fastboot（2026-11-30）

目標：在 begonia 的 Nura 上執行一個指令就重開進 fastboot，不必長按「電源＋音量下」。

## Zenfone 5Z（Z01R）的做法

Z01R 專案沒有另外寫指令，用的是 systemd 內建的
`systemctl --reboot-argument=bootloader reboot`（另有一個 RAM 診斷用的 `restart2.S`，
同樣是呼叫 `reboot(LINUX_REBOOT_CMD_RESTART2, "bootloader")`）。
這要靠 kernel 的 reboot-mode 驅動把 `bootloader` 轉成 bootloader 看得懂的旗標；
SDM845 上游已有，所以指令本身不用另外實作。

## begonia 現況

- kernel 已開 `REBOOT_MODE`、`SYSCON_REBOOT_MODE`、`NVMEM_REBOOT_MODE=m`，但 DTB 沒有任何 reboot-mode 節點，
  所以 `bootloader` 參數目前不會傳給 LK。
- **實測（不成立）**：照 MT6895-Mainline [PR #24](https://github.com/MT6895-Mainline/linux/pull/24) 的做法，
  把 TOPRGU `NONRST_REG2`（0x10007024）低 4 位元設為 3 再重開，LK 不理會，照常開回 Nura。
  原值 `0x40002000` 已寫回。
- **原廠 kernel**（MiCode `begonia-r-oss`）：`reboot bootloader` 走 `rtc_mark_fast()`，
  把 PMIC RTC 的 `RTC_PDN1` bit 13（Fast Boot）設 1，再寫 `RTC_WRTGR` 觸發
  （`drivers/watchdog/mtk_wdt.c`、`drivers/misc/mediatek/rtc/mt6358/mtk_rtc_hal.c`）。
  LK 開機時讀這個位元決定是否進 fastboot。
- **Mainline**：`rtc-mt6397` 支援 begonia 的 PMIC RTC（`mediatek,mt6358-rtc`）。
  7.4-rc5 新增了 nvmem `mt6397_rtc_spare`，但只開放 `RTC_AL_HOU`～`RTC_AL_MTH` 的高位元組，
  **不含 `RTC_PDN1`**，所以還不能直接用 `nvmem-reboot-mode` 指到 Fast Boot 位元。
  7.1 沒有這個 nvmem。

## 可行做法

| 做法 | 說明 | 評估 |
|---|---|---|
| A. kernel：讓 `RTC_PDN1` 可被 reboot-mode 使用 | 例如擴充 `rtc-mt6397` 的 nvmem 或加 reboot-mode 支援，DT 加 `nvmem-reboot-mode`（`mode-bootloader`）。之後 `systemctl reboot bootloader` 直接可用 | 符合上游架構，可送上游；需改 kernel、重編、實測 |
| B. 使用者空間直接經 pwrap 寫 PMIC | 用 `/dev/mem` 操作 pwrap WACS 介面寫 `RTC_PDN1` | 會和 kernel 的 pwrap 存取互相干擾，寫錯 PMIC 暫存器有風險；**不建議** |

## 實作（做法 A，6.16.4-r3）

補丁：[`pmaports-patches/0003-…`](../pmaports-patches/)，kernel 端為
`0002-rtc-mt6397-reboot-mode-for-begonia-fastboot.patch`。

- `rtc-mt6397`：節點有 `mode-bootloader` 時，向通用 reboot-mode 框架註冊（`devm_reboot_mode_register`）；
  寫入時對 `RTC_PDN1`（RTC 基底＋0x2c，MT6358／MT6359 即 0x5b4）設定對應位元，再觸發 `WRTGR`，
  沿用驅動既有的 `mtk_rtc_write_trigger()` 與鎖。沒有 `mode-*` 屬性的板子行為不變。
- begonia DT：`&mt6359rtc { mode-bootloader = <0x2000>; };`（bit 13，與原廠 `rtc_mark_fast()` 相同）。
- 沒有新增使用者空間工具。Nura 的 `reboot` 就是 `systemctl`，直接帶參數即可：

```bash
sudo reboot bootloader
```

### 實機結果

| 項目 | 結果 |
|---|---|
| 新 kernel 一般重開機 | 正常開回 Nura，Wi-Fi 自動連線 |
| `sudo reboot bootloader` | 約 10 秒進入 LK fastboot，Mac 偵測到 `product: begonia` |
| 之後 `fastboot reboot` | 正常開回 Nura，沒有卡在 fastboot（LK 會清掉旗標） |

### 上游化備註

- 7.4-rc5 的 `rtc-mt6397` 已用 nvmem 開放 spare 位元組；送上游時可討論改成把 `RTC_PDN1`
  做成 nvmem cell、改用既有的 `nvmem-reboot-mode`，或沿用本補丁直接註冊 reboot-mode，並補 DT binding。
- `mode-recovery` 尚未加入：原廠註解裡 `RTC_PDN1` bit 4–5 同時涉及 recovery 與恢復原廠設定，
  未確認前不寫入，避免誤觸發清除資料。
