# Linux 7.4 移植評估（2026-11-30）

目標：評估把 begonia 目前能用的狀態（顯示、觸控、USB／OTG、Wi-Fi、reboot 進 fastboot）
從 6.16 搬到 Linux 7.4 的工作量。這份是評估，沒有產生可刷的映像。

## 現況

| 項目 | 狀態 |
|---|---|
| Linux 7.4 | 2026-11-29 為 v7.4-rc5（`fe6ff8d5d`），預計 12 月中下旬正式發布 |
| Nura pmaports `linux-postmarketos-mediatek-mt6785` | 仍是 6.16.4（`mt6785-mainline/linux` 6.16 分支） |
| `mt6785-mainline/linux` | 最新分支 `7.1`（`811c3c80`），在 v7.1 之上 115 個補丁、117 檔、約 +12.2k 行 |
| Wi-Fi（minorum `begonia-conn-wifi`，MR !2） | 只有 6.16 版，在 6.16 之上 51 個 commit（4.14 原廠驅動逐步改到 6.16） |
| **mainline 對 MT6785 的支援** | **v7.1 與 v7.4-rc5 都沒有任何提到 mt6785 的檔案**：時脈、腳位、dtsi、顯示、UFS 等全部只在 fork 裡 |

所以「移植到 7.4」實際上是：把 fork 的 115 個補丁 rebase 到 7.4，加上 Wi-Fi 前移植與本專案的補丁。

## 試做方法

在 VM 建立 `~/nura/eval/k.git`（淺層抓取 v7.1、v7.4-rc5、fork 7.1、Wi-Fi 分支），
具名 worktree `~/nura/eval/wt-74`（分支 `eval-7.4-mt6785`，基於 v7.4-rc5）：

1. 依序 cherry-pick fork 的 `v7.1..7.1`（115 個）。
2. 複製 Wi-Fi 的 `drivers/misc/mediatek/`，接上 `drivers/misc` 的 Kconfig／Makefile。
3. 套用本專案的 reboot-mode 補丁（7.4 的 `rtc-mt6397` 多了 nvmem 註冊，手動改寫；DT 改放 `mt6785-xiaomi-begonia-common.dtsi`）。
4. 用 Nura 6.16 的 config `olddefconfig`，`make LLVM=1 -k Image.gz modules dtbs`。

## 結果

### 1. fork 補丁套用：104／115 直接套上

11 個衝突都是上游在 7.1→7.4 之間改了同一檔案，**不是上游已收錄**（7.4 仍沒有這些功能）：

| 衝突 | 上游變化 | 工作量 |
|---|---|---|
| 面板 `panel-novatek-nt36672a`（2 個：準備多型號、begonia CSOT／天馬） | 上游把指令表重構成 `mipi_dsi_multi_context` 函式（約 520 行變動） | **中**：兩種面板初始化序列改寫成新格式 |
| 觸控 `novatek-nvt-ts`（5 個，連鎖失敗） | 上游只改 6 行，另有 Kconfig／Makefile | 小 |
| 背光 `lm36274`（2 個） | 上游改 3 行 | 小 |
| DT binding：clock（含 `mediatek,mt6785-clk.h`）、lvts-thermal | 小幅變動 | 很小 |

### 2. 編譯：80 個錯誤，未產生 Image

| 類別 | 錯誤 | 原因／修法 | 工作量 |
|---|---|---|---|
| 衝突補丁被跳過的連帶錯誤 | 時脈 12 個檔、DTS、lvts 找不到 `mediatek,mt6785-clk.h`／`MT6785_*` | 解掉上表衝突即消失 | 很小 |
| SoC 補丁碰到 API 變化 | `mt6785-mmsys.h`：`MMSYS_ROUTE` 巨集參數改變（19 個） | 改路由表寫法 | 小 |
| Wi-Fi／BTIF 前移植 | 37 個以上（18 個檔；`gl_init.c` 因錯誤過多提早停止，實際更多） | 見下 | 中 |

Wi-Fi 遇到的 6.16→7.4 API 變化（都是機械式修改，沒有看到需要重新設計的部分）：

- cfg80211 `ops`：多數回呼第二參數 `net_device` → `wireless_dev`；`add/del/get/set_key` 的 `bool pairwise` → `enum nl80211_key_type`；
  `set_wiphy_params`、`set/get_tx_power` 多了 radio 索引；`mgmt_tx`、`remain_on_channel` 的 cookie 參數改變。
- 移除的介面：`linux/of_gpio.h`（改用 gpiod）、`alarm_start_relative()`、`strncpy()`（改 `strscpy`）、`ndo_do_ioctl`（改 `ndo_siocdevprivate`／`ndo_eth_ioctl`）。
- 連結階段（modpost）的問題要等編譯錯誤修完才看得到，目前**尚未確認**。

## 工作量估計與建議

| 工作 | 估計 |
|---|---|
| 解 11 個衝突（面板為主）、修 `MMSYS_ROUTE` | 小～中 |
| Wi-Fi 6.16→7.4 API 修正（含之後的連結問題） | 中 |
| config 遷移（7.x 部分選項型別改變，例如 IPv6 不能再 `=m`）、pmaports 打包 | 小 |
| 實機驗證（顯示兩種面板、觸控、USB／OTG、Wi-Fi、reboot 進 fastboot、休眠） | 中 |

建議：

1. **等 fork 作者出 7.4（或 7.3）分支再跟進**，比自行 rebase 115 個補丁好維護（上游優先原則第 6、7 條）。
   可先在 `mt6785-mainline/linux` 詢問計畫；面板與觸控的衝突也最好由原作者處理。
2. Wi-Fi 的 API 修正可以先做並回饋到 MR !2，因為不論 fork 何時升版都需要。
3. reboot 進 fastboot 的補丁：7.4 的 `rtc-mt6397` 已有 nvmem 框架，送上游前先在 linux-mediatek 討論做法（見 docs/04）。
4. 7.4 正式版（約 12 月下旬）前，實機繼續用目前驗證過的 6.16.4-r3。

## 試做環境（保留中）

- `~/nura/eval/k.git`（1.3 GB，淺層）、worktree `~/nura/eval/wt-74`（2.0 GB）、建置輸出 `~/nura/eval/out74`（2.0 GB）、
  錯誤紀錄 `~/nura/eval/build74.log`。VM 可用空間約 100 GB。
- 目前活躍 kernel 樹：`~/nura/src/linux-3a1ea769`（6.16 實作用）與 `wt-74`，符合「最多兩個」的規則。
  若不繼續 7.4，先保留 `build74.log` 與 cherry-pick 紀錄，再以 `git worktree remove` 移除 `wt-74`、刪除 `out74`。
