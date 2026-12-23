# AI 交接說明

[回索引](README.md)

這一頁寫給接手本專案的人或 AI。讀完這頁、[HISTORY.md](HISTORY.md) 與你要處理的子系統頁，就應該能接著做。若本頁與其他頁衝突，以**較新的子系統頁**為準，並順手修正本頁。

## 1. 一句話現況

Redmi Note 8 Pro（begonia，MT6785）跑 Nura（postmarketOS 改名）edge，最新發布 **v0.2.1**（2026-12-23）：kernel `linux-postmarketos-mediatek-mt6785` **7.4-r9**（Linux 7.4 正式版）、裝置套件 `device-xiaomi-begonia` **7-r42**（熱點與 DNS 見 docs/39，介面相容性檢查見 docs/38，自改驅動檢查見 docs/41、docs/42）。發布版只提供 **文字介面（console + buffyboard 螢幕鍵盤）**，Xfce4 是選裝。CSOT 面板已實機驗證，Tianma 面板未驗證。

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
| pmbootstrap | VM 上 `~/nura/venv/bin/pmbootstrap`（3.12.1，`~/.local/bin/pmbootstrap` 是連結；非互動 SSH 的 PATH 沒有它，先 `export PATH=$HOME/.local/bin:$PATH`，否則 `pmbootstrap checksum` 會靜默失敗），設定 `~/.config/pmbootstrap_v3.cfg` |
| pmaports | VM `~/nura/pmaports`：發布分支 `begonia-release`（乾淨歷史）；實驗分支都從它分出：`begonia-venc`（影片編碼）、`begonia-libva-export`（Chromium 修正）。`begonia-7.4` 已過時（見第 7 節） |
| kernel 原始碼 | VM bare repo `~/nura/eval/k.git`。發布 kernel 分支 `begonia/kernel-7.4-rc5`（99fcca8efa6，patch 系列從這裡匯出；`wt-74` 已在 2026-12-15 移除，目前沒有檢出）。現有兩個 worktree（AGENTS.md 上限）：`wt-vdec`（`begonia-7.4-vdec`）、`wt-venc`（`begonia-7.4-venc`）；要開新的先 `git worktree remove` 一個 |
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

- **充電 r9 部分實測**（2026-12-16）：手機 12-17 已改裝 kernel 7.4_rc5-r12（r10＋0245 電量內阻、0246 OTG 喚醒、0247～0250 標準充電器辨識，pmaports 25a272f7bd）；r10 內容為（r9 的溫度分段＋9 V 2 A、r8 編碼器，加上編碼器溢位修正），pmaports `begonia-charge` 28902d8498、kernel 分支 `begonia-7.4-charge`（VM `~/nura/eval/wt-venc`）；9 V 協商、拔插、大電流與溫度已通過；電量百分比失準已在 r11 修正但未完整實測；OTG 兩個問題見 USB-13、USB-14（後者的 usb-signaller 設定只在手機上，發布時要進 device 套件）；OTG 休眠中插入已通過；換接電腦 USB 已通過；剩長時間電量觀察、一般 5 V 充電器，步驟見 [docs/34](../34-分段溫度保護與9V快充-2026-12-16.md)。維護者已決定編碼器放進下次發布。第 8 節寫的手機版本以本條為準。
- **待決定是否發布**（2026-12-16，見第 8 節）：`temp/libva-v4l2_request` r3（Chromium 硬解，可單獨發布，等維護者驗收）；kernel 7.4_rc5-r8（影片編碼器，實驗）。下次發布時先跑 `tools/release/sync-packages.sh` 同步 `packages/`。
- **有線網卡 MAC**（2026-12-17）：device 7-r37（未發布，ea59e6f527）改用原廠 MAC，見 [CONNECTIVITY](CONNECTIVITY.md) NET-08；與 usb-signaller 設定（USB-14）一起在 7-r38（01989322b9），手機已裝。
- **手機目前是 kernel 7.4_rc5-r13**（2026-12-17，未發布；取代上面寫的 r12）：加 `self-powered`（USB-15），接著 hub 重開機 3 次、改接電腦、PD／5 V 充電器都通過。回退：`local/backups/boot-7.4rc5-r12-pre-r13-20261217.img` 或手機 `~/vdec/` 的 r12 apk。
- **`begonia-7.4` 分支缺 r3**（kconfig 9 項、`MODULE_SIG`），r4 起 config checksum 對不上，無法建置；改動請從 `begonia-release` 開分支。
- **測試手機**：v0.1.3 刷機後，再裝回維護者自用的遠端桌面（noVNC `xfce-remote`、RustDesk `xfce-x11-remote`）與酷音；這些只在測試機，不進 pmaports、不在發布內容（docs/32 第 9、9a 節）。Waydroid 方案已放棄。
- **v0.1.3 的 CSOT 映像已實機刷測**（2026-12-13）。

- **Tianma 面板**：驅動與 dts 已做，但沒有實機驗證；也還不能從系統內判斷面板型號（目前做法：先刷 CSOT，黑屏再換 Tianma）。
- **kernel 跟上 7.4 正式版**：2026-12-22 已完成（7.4-r1，未發布），見 [docs/37](../37-Linux-7.4正式版遷移-2026-12-22.md)。
- **上游化**：自寫補丁中可送上游的（dts、面板驅動、充電相關）尚未送出。
- **關機充電、相機、指紋、數據機**等：見 [NOT-SUPPORTED.md](NOT-SUPPORTED.md) 的原因與評估。
- **影片硬體解碼**（v0.1.2 起）：kernel 解碼器＋`temp/libva-v4l2_request`＋`temp/mesa`（Panfrost MTK tiled 修正）＋`device-xiaomi-begonia-mpv`；完整紀錄 [docs/31](../31-影片硬體解碼上機-2026-12-11.md)。兩個 fork 要隨 Alpine 更新重編（見 [RELEASE.md](../RELEASE.md)）；Firefox、GStreamer 的限制見 NS-11。Chromium 的綠畫面由 libva r3 修正（pmaports 分支 `begonia-libva-export`，未發布；YouTube 要擋 AV1）。
- **影片硬體編碼**（實驗，未發布）：kernel 7.4_rc5-r8，補丁 0233～0237，pmaports 分支 `begonia-venc`、kernel 分支 `begonia-7.4-venc`（VM `~/nura/eval/wt-venc`）；FFmpeg `h264_v4l2m2m` 可用（輸出裸碼流，MKV 會卡死），上限 1080p、只有 CBR；完整紀錄 [docs/33](../33-影片硬體編碼上機-2026-12-15.md)。
- **授權**：本 repo 的文件與腳本尚未選定授權條款（kernel 補丁依 GPL-2.0，pmaports 配方依其原授權）。

## 8. 2026-12-16 交接現況

**未推送**：repo main 自 a6eef4aa5 起的全部 commit（docs/33、補丁 0046～0049、docs/31 Chromium 一節、本檔等；用 `git log origin/main..` 看）。推送前要問維護者。

**VM**：

| 項目 | 內容 |
| --- | --- |
| pmaports `begonia-venc` 461d59c7f1 | kernel 7.4_rc5-r8，影片編碼器（補丁 0233～0237），apk 已建好 |
| pmaports `begonia-libva-export` ab45d90a76 | `temp/libva-v4l2_request` r3（取代 r2），apk 已建好 |
| pmaports `begonia-libva-export` 3861a8d289 | `temp/mesa` r1（Chromium 重複畫面）；要和 libva r3 一起發布。手機上是手動換的測試版 |
| 兩個分支的關係 | 都從 `begonia-release` 93b7b3ac4f 分出，彼此獨立，發布時可只合其中一個 |

**測試手機（192.168.20.217）目前裝的版本**：kernel 7.4_rc5-r8（實驗）、`libva-v4l2_request` r3、`temp/mesa` 999926.3.2-r0、device 7-r36、`chromium` 159（為了測試安裝，不是發布內容）。
回到發布版 kernel：`local/backups/boot-7.4rc5-r7-d36-pre-venc-20261215.img`，或手機 `~/vdec/` 的 r7 apk；回到 libva r1：手機 `~/vdec/libva-v4l2_request-99991.2_git20261205-r1.apk`。

**測試痕跡（手機，可清）**：`~/vdec/`（約 1.3 GB：測試影片、`crtest.sh` 等 Chromium 測試腳本、`mtkimport.c` EGL 匯入測試、`noav1/` 擋 AV1 測試擴充功能、`lvbuild/`、`lvbuild3/` libva 本機建置，`grid.html`／`sw.html`／`mse.html`＋`ckrun.sh` 檢查畫面內容的 Chromium 測試）、`~/venc/`。清之前先確認不再需要；測試影片在 docs/31、docs/33 的 MD5 比對用得到。

**待決定**：
1. 維護者已驗收 Chromium 播 YouTube（12-16），先積著，等維護者說發布。發布時 libva r3 和 `temp/mesa` r1 一起（不要發布 r2：多支影片同播會全綠；只動 libva；發布前要決定是否同時帶 Chromium 的使用說明：YouTube 要擋 AV1）。
2. 影片編碼器 r8 是否併入發布（docs/33；限制：上限 1080p，超過會被驅動改成 1920×1088 而不報錯；只有 CBR）。
3. dmesg 的 `mtk-vcodec-enc … irq status 0x8`：已查明並在 r10 修正（docs/33「注意事項」）。

**Chromium 硬解還沒測的部分**：維護者實際使用、YouTube 長時間播放與自動切換畫質（測試用的未登入設定檔約 45 秒就被 YouTube 中斷，關硬解也一樣）。本機影片的同播、換解析度、5 分鐘連續播放已通過（docs/31）。驗證時要看畫面內容，不能只看中斷數：r2 就是數字正常但全綠；r3 顏色正確但顯示舊幀，所以要用印有幀編號的影片核對（手機 `~/vdec/cnt.html`、`cnt-*`）。
**修正先積著（維護者 12-16 決定）**：修正以測試版裝上手機給維護者測，正確就積著；維護者說要發布時才合併建一次正式套件。

**手機目前是 kernel 7.4_rc5-r14**（2026-12-18，未發布；pmaports `begonia-charge` 957a19a17d）：開機警告由 13 種降為 4 種（KASLR、映像對齊、EL2 timer、藍牙 ext features，都已確認不改）；硬解、編碼、Chromium、Wi-Fi、藍牙重測通過。
測試 Chromium 時另有 `uses wireless extensions`，是 Chromium 呼叫舊介面；gen4m 也需要 `CFG80211_WEXT`，不關。
boot 備份 `local/backups/boot-7.4rc5-r13-d38-pre-r14-20261218.img`。
**維護者決定（12-17）**：等 Linux 7.4 正式版出來再整合 kernel 與 pmaports 官方更新（12-17 時落後 75 個 commit，試算合併無衝突），之後才準備發布。

**正式套件實機驗證（2026-12-17，未發布）**——pmaports `begonia-charge` 01989322b9 已含 kernel r13、libva r3、mesa r1、device 7-r38（r37 網卡 MAC＋USB-14 設定），就是下一版的候選內容。
- 測試用套件庫：VM `~/release/apk-test`（`build-apk-repo.sh` 產生，未上傳）。
- 升級測試：手機先退回已發布的版本（kernel r7、libva r1、mesa r0、device r36）開機，再用 `apk upgrade --repository` 整包升級（88 個，含 Alpine／pmOS 更新），重開後無失敗服務、taint 0，`libgallium` 雜湊與建置檔一致。
- 升級會留下 `/etc/fstab.apk-new`（pmOS `postmarketos-baselayout` 的空白範本），使用者的 fstab 不受影響，**不要拿它覆蓋**：裡面沒有任何掛載項目，自己加的（例如 NAS）會不見；對 `/boot` 的影響未測。
- 影片：結果見 docs/31「正式套件驗證」；編碼器 1080p PSNR 45.9／44.4 dB。
- **v0.1.3 之後的全部修正**（16 項，含徵狀、原因、證據、解法、驗證）：[docs/35](../35-發布前修正詳述-2026-12-18.md)。發布說明可直接取材。
- 擴充座重測（12-18，7-r38＋r14）：接著供電 hub 重開機 6 次、同一次開機改接 Mac 都通過（USB-14）。
- device 7-r39（pmaports `dfe1b67400`，未建置）：login 提示只留一個、關螢幕後面板又亮起的修正（BOOT-29）；手機上是手動放的測試檔，裝正式套件後刪 `/etc/systemd/system/getty@.service.d/test-issue.conf`。
- 還沒做：預製映像刷測、低電量快充與長時間放電。
- 已知特性：充到 4.35 V 截止，換算表在此只到約 93%，回報 Full 時直接跳 100%（docs/34）；可在整合 7.4 正式版時調整換算表，未決定。
- 回到升級前：`local/backups/boot-7.4rc5-r13-pre-upgradetest-20261217.img`。

**手機目前是 kernel 7.4-r1＋device 7-r40**（2026-12-22，未發布；pmaports `begonia-charge` `614666b012`，已合併官方 main `521c93e14c`）：
- kernel 分支：VM `~/nura/eval/wt-venc` 的 `begonia-7.4.0`（rc5 版本備份在 `begonia-7.4-charge-rc5-backup`）；匯出的補丁 0001～0256 在 VM `~/nura/export/linux-7.4.0`。
- 已 `apk upgrade` 官方套件 100 個（systemd 263、postmarketos-base 97、boot-deploy 0.25.0-r3 等）；samba 留下 `/etc/samba/smb.conf.apk-new`（預設範本），使用者的 smb.conf 不受影響，不要拿它覆蓋。
- 自動回歸、重開 20 輪：見 docs/37。維護者已透過自用遠端桌面確認影片播放與聲音（虛擬喇叭）正常、電源鍵正常；實體喇叭以麥克風回錄 1 kHz 驗證正常；hub（供電＋LAN＋滑鼠）、OTG 隨身碟（256 MB 讀寫比對）、非 PD 充電器、接回 Mac（PD＋USB 網路）插拔都通過；PD hub 協商 9 V 2 A、耳機孔左右聲道都通過；在場測試全部完成，等維護者決定是否發布。
- 回退：能開機時，用 `apk add --allow-untrusted` 裝回 VM 上的 `linux-postmarketos-mediatek-mt6785-7.4_rc5-r18.apk`（會自動刷 boot，Image 與模組一致，ENV-13）。開不了機時，用 fastboot 刷 `local/backups/boot-7.4rc5-r18-d38-pre-740-20261221.img`，但手機上只剩 7.4.0 的模組，開機後要立刻裝回 r18 套件。校正分割區備份：`local/backups/calib-20261221/`。

**維護者自用、不在本 repo 的設定**：遠端桌面等個人設定記在 `local/`（不進 git），交接說明在 `local/HANDOFF-personal-2026-12-16.md`。這些不進 pmaports、不寫進發布文件。

