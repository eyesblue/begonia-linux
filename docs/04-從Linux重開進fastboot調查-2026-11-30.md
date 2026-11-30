# 從 Linux 直接重開進 fastboot（調查，2026-11-30）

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

建議 A，且與 Linux 7.4 移植一起評估（7.4 的 `rtc-mt6397` 已有 nvmem 框架，擴充最小）。
在完成之前，進 fastboot 仍用長按「電源＋音量下」。
