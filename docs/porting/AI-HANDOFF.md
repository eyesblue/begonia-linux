# AI 交接說明

[回索引](README.md)

這一頁寫給接手本專案的人或 AI。讀完這頁、[HISTORY.md](HISTORY.md) 與你要處理的子系統頁，就應該能接著做。若本頁與其他頁衝突，以**較新的子系統頁**為準，並順手修正本頁。

## 1. 一句話現況

Redmi Note 8 Pro（begonia，MT6785）跑 Nura（postmarketOS 改名）edge，最新發布 **v0.1.3**（2026-12-13）：kernel `linux-postmarketos-mediatek-mt6785` **7.4_rc5-r7**、裝置套件 `device-xiaomi-begonia` **7-r36**（系統日誌預設只存記憶體，見 USERSPACE UI-22）。發布版只提供 **文字介面（console + buffyboard 螢幕鍵盤）**，Xfce4 是選裝。CSOT 面板已實機驗證，Tianma 面板未驗證。

## 2. 必守規則

這些規則來自專案的 `AGENTS.md` 與維護者的明確要求，違反會造成實際損失或返工：

| 規則 | 說明 |
| --- | --- |
| 上游優先 | 新增驅動、補丁、服務、腳本前，先查 Linux mainline、mt6785-mainline、其他同晶片裝置、pmOS／Nura 現有套件。commit 訊息要寫查了哪些來源、為何選這個做法。查不到的標「尚未確認」，不要假設不存在。 |
| 原廠 kernel 只當參考 | downstream 原始碼只用來理解硬體行為；能用上游框架的就不搬 downstream 驅動。 |
| 修正要進套件 | 手機上的任何腳本、設定都要寫回 pmaports（`device-xiaomi-begonia` 或 kernel 套件），不能只留在手機上。 |
| 刷寫前備份 | 刷任何分割區前要有該分割區的備份；校正分割區（nvram、nvdata、persist、proinfo 等）絕不可覆寫。換 kernel 前先備份 boot。 |
| 不改 kernel 載入位址 | 改 offset 會開不了機（見 [BOOT.md](BOOT.md)）。 |
| 不用 `fastboot boot` | 這台 bootloader 不支援，要測就 `fastboot flash boot`。 |
| 重開機前先告知 | 對手機下 reboot 或要刷機之前，先告訴維護者。 |
| 需在場的測試先備妥 | 觸控、按鍵、喇叭、充電線插拔等要人在場的測試，驅動與工具事先全部準備好，一次測完；無害的錯誤訊息也要修。 |
| 只做 7.4 | 7.1 不再維護，不回補。 |
| 不推送、不發布未經同意的內容 | git push、建 Release、改 GitHub 設定都要先問。私鑰（`pmos@local-6b0d38fc.rsa`）永不上傳。 |
| 發布版不含測試工具 | RustDesk、nura-console、ttyd 等是維護者測試用，不進映像也不進 pmaports。 |
| 用繁體中文 | 對維護者的回覆、文件一律繁體中文（英文版 README 等除外）。 |

## 3. 環境

| 項目 | 內容 |
| --- | --- |
| 主機 | macOS，本 repo 在 `~/Documents/Coding/RedMiNote8Pro_Nura` |
| 開發 VM | UTM 上的 Ubuntu（aarch64），`ssh dev@192.168.64.4`。**不要結束 UTM**。詳見 [BUILD-ENV.md](BUILD-ENV.md) |
| pmbootstrap | VM 上 `~/nura/venv/bin/pmbootstrap`（3.12.1），設定 `~/.config/pmbootstrap_v3.cfg` |
| pmaports | VM `~/nura/pmaports`：發布分支 `begonia-release`（乾淨歷史），開發分支 `begonia-7.4` |
| kernel 原始碼 | VM `~/nura/eval/wt-74`，分支 `begonia/kernel-7.4-rc5`（patch 系列即從這裡匯出） |
| 手機 | `ssh user@192.168.20.217`（固定 IP），發布版帳密 `user` / `00000000` |
| 進 fastboot | 手機上 `sudo reboot-bootloader`，或關機後按住音量下 + 電源 |
| 備份 | 本 repo `local/backups/`（不進 git）：原廠分割區、各版 boot 映像 |

## 4. 原始碼與發布物在哪

| 東西 | 位置 |
| --- | --- |
| 套件配方快照 | 本 repo `packages/`（由 `tools/release/sync-packages.sh` 產生，`packages/SOURCE` 記錄 pmaports commit） |
| pmaports 完整分支 | GitHub `begonia/pmaports` 分支 |
| kernel 原始碼分支 | GitHub `begonia/kernel` 分支 |
| kernel 補丁系列 | `packages/device/testing/linux-postmarketos-mediatek-mt6785/*.patch`；歷次 pmaports 差異在 `pmaports-patches/` |
| 預製映像 | GitHub Releases（`begonia-{csot,tianma}-{boot,rootfs}.img`、`vbmeta-disabled.img`、`SHA256SUMS`） |
| apk 套件庫 | GitHub Pages（`apk-pages` 分支），不加標籤；由 `device-xiaomi-begonia` 7-r29 起寫在 `/usr/lib/apk/repositories.d/90-begonia.list`（v0.1.0 是 `@begonia` 標籤，需轉換一次） |
| 發布腳本 | `tools/release/`（見 [../RELEASE.md](../RELEASE.md)） |

## 5. 典型工作流程

1. 在 VM 的 `wt-74` 改 kernel（或在 pmaports 改 device 套件），commit。
2. kernel 改動：`git format-patch` 匯出到 pmaports 的 kernel 套件目錄，更新 APKBUILD 的 source／checksum，`pkgrel` +1。kconfig 改動用 delta 方式套用（主機 clang 18 與 Alpine clang 23 產生的 config 不同，不要整份覆蓋，見 [BUILD-ENV.md](BUILD-ENV.md)）。
3. `pmbootstrap build <套件> --arch aarch64`（kernel 約 1～2 小時，跑在 systemd user unit 裡避免 SSH 斷線中斷）。
4. 備份手機現有 boot → 把 apk 裝上手機（或 `pmbootstrap export` 後 `fastboot flash boot`）→ 告知維護者後重開。
5. 驗證：dmesg 無新錯誤、功能測試、必要時請維護者在場測試。
6. 寫進 `docs/NN-主題-日期.md` 的原始紀錄，並更新對應的子系統頁與 [HISTORY.md](HISTORY.md)。
7. 要發布時照 [../RELEASE.md](../RELEASE.md)。

## 6. 讀文件的順序建議

1. [../HARDWARE.md](../HARDWARE.md)：硬體與驅動對照。
2. [HISTORY.md](HISTORY.md)：每個版本改了什麼。
3. [BUILD-ENV.md](BUILD-ENV.md)：建置、刷機、救援的坑。
4. 你要處理的子系統頁。每頁開頭的「現況一覽」列出該子系統所有問題與狀態。
5. 需要細節時才看 `docs/01`～`docs/29` 原始紀錄。

## 7. 尚未完成、可以接著做的事

完整清單在 [NOT-SUPPORTED.md](NOT-SUPPORTED.md) 的「全專案未解決與待確認清單」。較重要的：

- **待發布**：device 7-r32（網路芳鄰一律用 kernel CIFS，見 [CONNECTIVITY NET-07](CONNECTIVITY.md)）；kernel 7.4_rc5-r7（Rust binder 修正，Waydroid 可用，pmaports 實驗分支 `begonia-binderfix` 2fbdb4cc3a，見 [docs/32](../32-Plasma-Mobile與Waydroid-2026-12-12.md)）；device 7-r33（Wayland 桌面的電源鍵，同一分支 b3e34eac07）；下次發布時先跑 `tools/release/sync-packages.sh` 同步 `packages/`。
- **`begonia-7.4` 分支缺 r3**（kconfig 9 項、`MODULE_SIG`），r4 起 config checksum 對不上，無法建置；改動請從 `begonia-release` 開分支。
- **測試手機**：v0.1.3 刷機後，再裝回維護者自用的遠端桌面（noVNC `xfce-remote`、RustDesk `xfce-x11-remote`）與酷音；這些只在測試機，不進 pmaports、不在發布內容（docs/32 第 9、9a 節）。Waydroid 方案已放棄。
- **v0.1.3 的 CSOT 映像已實機刷測**（2026-12-13）。

- **Tianma 面板**：驅動與 dts 已做，但沒有實機驗證；也還不能從系統內判斷面板型號（目前做法：先刷 CSOT，黑屏再換 Tianma）。
- **kernel 跟上 7.4 正式版**：目前是 7.4-rc5；正式版出來後 rebase，流程見 [KERNEL-MIGRATION.md](KERNEL-MIGRATION.md)。
- **上游化**：自寫補丁中可送上游的（dts、面板驅動、充電相關）尚未送出。
- **關機充電、相機、指紋、數據機**等：見 [NOT-SUPPORTED.md](NOT-SUPPORTED.md) 的原因與評估。
- **影片硬體解碼**（v0.1.2 起）：kernel 解碼器＋`temp/libva-v4l2_request`＋`temp/mesa`（Panfrost MTK tiled 修正）＋`device-xiaomi-begonia-mpv`；完整紀錄 [docs/31](../31-影片硬體解碼上機-2026-12-11.md)。兩個 fork 要隨 Alpine 更新重編（見 [RELEASE.md](../RELEASE.md)）；Firefox、GStreamer 的限制見 NS-11。Chromium 的綠畫面由 libva r2 修正（pmaports 分支 `begonia-libva-export`，未發布；YouTube 要擋 AV1）。
- **影片硬體編碼**（實驗，未發布）：kernel 7.4_rc5-r8，補丁 0233～0237，pmaports 分支 `begonia-venc`、kernel 分支 `begonia-7.4-venc`（VM `~/nura/eval/wt-venc`）；FFmpeg `h264_v4l2m2m` 可用（輸出裸碼流，MKV 會卡死），上限 1080p、只有 CBR；完整紀錄 [docs/33](../33-影片硬體編碼上機-2026-12-15.md)。
- **授權**：本 repo 的文件與腳本尚未選定授權條款（kernel 補丁依 GPL-2.0，pmaports 配方依其原授權）。
