# 建置環境、刷機與作業陷阱

[回移植文件索引](README.md)

本頁收錄開發 VM、pmbootstrap、kernel 建置、刷機與救援、除錯與測試方法上踩過的坑。各子系統自己的測試陷阱（例如觸控、音效）只在本頁列索引，細節在各子系統頁。

## 現況一覽

| 功能 | 狀態 | 相關補丁／套件 | 最後驗證 |
| --- | --- | --- | --- |
| 開發 VM（UTM Ubuntu 24.04 arm64） | ✅ 可用 | — | 2026-12-08（發布建置） |
| pmbootstrap 3.12.1 建置套件 | ✅ 可用 | — | 2026-12-08（kernel 7.4_rc5-r3 建置中） |
| `pmbootstrap install`／`export` 產生映像 | ✅ 可用 | — | 2026-12-08 19:02（`zap` 後成功） |
| `pmbootstrap kconfig check` | ✅ 通過 | kernel 7.4_rc5-r3 | 2026-12-08 19:06 |
| `fastboot flash boot`／`vbmeta` | ✅ 可用 | — | 2026-12-08 |
| `fastboot boot`（從 RAM 開機） | ❌ 不支援（LK 限制） | — | 2026-11-30 |
| 從 Linux 重開進 fastboot（`reboot-bootloader`） | ✅ 可用 | kernel rtc reboot-mode 補丁；device `/usr/bin/reboot-bootloader`（7-r12 起） | 7.3 約 7 秒進 fastboot |
| 改 kernel 載入位址 | 🚫 不做（改了開不了機） | device 7-r16 改回 `0x00008000` | 2026-12-05 |
| pstore／ramoops | ⚠️ 部分（panic 與看門狗逾時保留；一般重開不保留） | 7.1-r23 `PSTORE_RAM=y`、0027 DDR reserve | 7.4_rc5（10 輪 pstore 0） |
| 硬體參考來源的選擇 | ✅ 已決定 | 見 ENV-36 | docs/17 |

## 硬體與驅動

（本頁不涉及硬體驅動；只記錄環境與工具。）

**開發 VM**（[docs/01](../01-開發環境-UTM-Ubuntu-VM.md)、[docs/16](../16-交接-2026-12-02.md)）

| 項目 | 內容 |
| --- | --- |
| UTM 名稱／檔案 | `RedmiNote8Pro-Nura`，`/Volumes/Internal-Storage/UTM/RedmiNote8Pro-Nura.utm`（參照匯入，不在系統碟） |
| 系統 | Ubuntu 24.04.5 LTS arm64 cloud image（`noble-server-cloudimg-arm64.img`），cloud-init NoCloud 安裝 |
| 規格 | 4 vCPU、實際 2 GiB RAM＋swap（共 8 GiB）、120 GiB qcow2、無圖形、序列埠 ptty |
| 網路 | UTM Shared，主機名 `redmi-nura`，`192.168.64.4`；`ssh dev@192.168.64.4`（只用金鑰，`dev` 免密碼 sudo） |
| pmbootstrap | `~/nura/pmbootstrap`（tag `3.12.1`），venv `~/nura/venv`，指令 `~/nura/venv/bin/pmbootstrap` |
| pmaports | `~/nura/pmaports`；分支歷程 `begonia-wifi-otg`（6.16）→ `begonia-7.1` → `begonia-7.3` → `begonia-7.4` → `begonia-release`（發布用，8 個整理過的提交） |
| pmbootstrap 設定 | `~/.config/pmbootstrap_v3.cfg`：device `xiaomi-begonia`、`kernel = csot`、`ui = buffyboard`、`ssh_keys = False`；工作目錄 `~/.local/var/pmbootstrap`；本機套件庫 `~/.local/var/pmbootstrap/packages/edge/aarch64/` |
| kernel 樹 | bare repo `~/nura/eval/k.git`；worktree `~/nura/eval/wt-73`（`begonia-7.3`）、`~/nura/eval/wt-74`（`begonia-7.4`）；`wt-71` 已移除（見 ENV-11） |

**與手機連線**（[docs/16](../16-交接-2026-12-02.md)）

| 項目 | 內容 |
| --- | --- |
| Wi-Fi SSH | `ssh -o UserKnownHostsFile=~/.ssh/known_hosts_begonia user@192.168.20.217`（固定 IP，閘道 192.168.20.1；原本的 .218 被別台設備佔用） |
| USB 網路備援 | `user@172.16.42.1`（Mac 端是 172.16.42.2；見 ENV-24 IP 衝突） |
| sudo 密碼 | 存在 repo `local/device-login.txt`，**不抄進文件** |
| 裝自建套件 | `scp` 到手機 `/tmp`，`sudo apk add --no-network --allow-untrusted <apk>`；kernel apk 會自動重做 initramfs、重建 boot.img 並寫入 `boot` 分割區 |
| 規則 | 重開機前先告知使用者；偶發問題至少連續重開 10 輪才下結論 |

## 問題與解法

### ENV-01 cloud-init 設定碟要用 VirtIO 掛載

| 項目 | 內容 |
| --- | --- |
| 症狀 | cloud-init 設定碟以 USB 光碟掛載時，Ubuntu 開機偵測不到，cloud-init 不執行、網路也沒設定。 |
| 根因 | Ubuntu cloud image 開機時偵測不到 USB 介面的 `cidata` 光碟。 |
| 解法 | 設定碟（標籤 `cidata` 的 iso）改用 **VirtIO** 介面掛載。 |
| 補丁／套件 | 無 |
| 上游查證 | 無記載 |
| 驗證 | VM 以 cloud-init NoCloud 自動安裝成功，取得 `192.168.64.4`。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/01](../01-開發環境-UTM-Ubuntu-VM.md)「VM」 |

### ENV-02 UTM 設定有快取；不可結束 UTM

| 項目 | 內容 |
| --- | --- |
| 症狀 | 直接修改 `.utm` 內的 `config.plist` 不會生效。 |
| 根因 | UTM 把設定快取在記憶體中。 |
| 解法 | 改設定只能用 UTM 介面，或 AppleScript／JXA 的 `updateConfiguration`。**不得為了改設定而結束 UTM**：另一個專案（Zenfone 5Z，Z01R）的 VM 也在同一個 UTM 執行。 |
| 補丁／套件 | 無 |
| 上游查證 | 無記載 |
| 驗證 | 無記載 |
| 狀態 | 作業規則 |
| 原始紀錄 | [docs/01](../01-開發環境-UTM-Ubuntu-VM.md)「VM」；[docs/16](../16-交接-2026-12-02.md)「二、環境與連線」 |

### ENV-03 VM 只有 2 GiB RAM：產生 BTF 時 OOM

| 項目 | 內容 |
| --- | --- |
| 症狀 | 建 7.4 kernel 時在產生 BTF 的步驟被 OOM 殺掉。docs/01 早期寫的記憶體數字與實際不符。 |
| 根因 | UTM `MemorySize` 是 2048、`CPUCount` 4，VM 實際只看到 2 GiB RAM。 |
| 解法 | 不改 UTM 記憶體（見 ENV-02），在 VM 加 `/swapfile`（寫入 fstab，swap 共 8 GiB）。同時對 `dev` 開 `loginctl enable-linger`：沒開 linger 時 SSH 斷線會把 `systemd-run --user` 起的背景建置一起停掉；`systemd-run` 也要加 `--working-directory`，否則工作目錄是家目錄。 |
| 補丁／套件 | 無 |
| 上游查證 | 不適用 |
| 驗證 | 之後 7.4 套件建置記憶體峰值 1.4 GiB、swap 峰值 520 MiB，建置完成。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/01](../01-開發環境-UTM-Ubuntu-VM.md)；[docs/27](../27-Linux7.4遷移評估-2026-12-06.md) 第五節；[docs/29](../29-Linux7.4上機測試-2026-12-07.md) 第三節 |

### ENV-04 pmbootstrap 要求 pmaports remote URL 是 postmarketOS 網址

| 項目 | 內容 |
| --- | --- |
| 症狀 | pmbootstrap 會檢查 pmaports 的 remote URL，用 Nura 的網址會不符。 |
| 根因 | pmbootstrap 3.12.1 只接受 `https://gitlab.postmarketos.org/postmarketOS/pmaports.git`。 |
| 解法 | pmaports 的 `origin` 設為上述網址（伺服器會 308 轉址到 `gitlab.nura.eco`）。 |
| 補丁／套件 | 無 |
| 上游查證 | pmbootstrap tag `3.12.1`（`7d23010a125c`） |
| 驗證 | `pmbootstrap build device-xiaomi-begonia` 成功讀取套件索引。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/01](../01-開發環境-UTM-Ubuntu-VM.md)「VM 內的 Nura 建置環境」 |

### ENV-05 同一時間只能跑一個 pmbootstrap

| 項目 | 內容 |
| --- | --- |
| 症狀 | 兩個 pmbootstrap 同時跑會互相弄壞 chroot／工作目錄。 |
| 根因 | 共用同一個 `~/.local/var/pmbootstrap` 工作目錄（文件只寫「會互相弄壞」，細節未記錄）。 |
| 解法 | 作業規則：同時只跑一個。kernel 冷建置要好幾個小時，這段時間內不要再開 `pmbootstrap chroot`、`install` 等指令。 |
| 補丁／套件 | 無 |
| 上游查證 | 無 |
| 驗證 | 無記載 |
| 狀態 | 作業規則 |
| 原始紀錄 | [docs/16](../16-交接-2026-12-02.md)「二、環境與連線」 |

### ENV-06 `ssh_keys` 設定：發布映像不能帶開發者公鑰

| 項目 | 內容 |
| --- | --- |
| 症狀 | `ssh_keys = True` 時，`pmbootstrap install` 會把建置機的 SSH 公鑰放進映像。 |
| 根因 | pmbootstrap 設定。2026-12-08 pmbootstrap 紀錄顯示 `pmbootstrap config ssh_keys false` 之後再查仍不是 False（BUILD.md、RELEASE.md 記為「只能設成 True，要直接改設定檔」）。 |
| 解法 | 直接編輯 `~/.config/pmbootstrap_v3.cfg`，寫 `ssh_keys = False`。發布用設定另有備份 `pmbootstrap_v3.cfg.dev-20261208`（開發用）。 |
| 補丁／套件 | 無 |
| 上游查證 | 未確認（pmbootstrap 這個行為是否為預期，未查） |
| 驗證 | VM 設定檔目前 `ssh_keys = False`。 |
| 狀態 | 已解決（作業規則） |
| 原始紀錄 | [BUILD.md](../BUILD.md) 第 2 節；[RELEASE.md](../RELEASE.md)「環境」；VM `~/.local/var/pmbootstrap/log.txt`（2026-12-08 17:51） |

### ENV-07 install 失敗：rootfs chroot 過期與本機套件庫殘留撤回的版本

| 項目 | 內容 |
| --- | --- |
| 症狀 | 2026-12-08 第一次 `pmbootstrap install` 出現 `WARNING: your rootfs chroot is older than 2 days. Consider running 'pmbootstrap zap'.`、`WARNING: about to install buffybox 3.6.0-r3 (local pmaports: 3.6.0-r2, consider 'pmbootstrap pull')`，接著 apk `ERROR: unable to select packages:`，列出舊 chroot 裡的 `linux-postmarketos-mediatek-mt6785-7.1-r34`、`device-xiaomi-begonia-kernel-csot-7-r9`、`buffyboard-3.6.0-r0` 等與新 world 衝突。 |
| 根因 | (1) `chroot_rootfs_xiaomi-begonia` 是很早以前安裝留下的，裝著 7.1 時代的套件；(2) 本機套件庫還有 docs/26 撤回的 `buffybox 3.6.0-r3`（版本號比配方的 r2 新，apk 會優先選它）。 |
| 解法 | 把撤回的 `buffyboard`／`buffybox`／`iskey` 等 3.6.0-r3 apk 移出本機套件庫，封存到 VM `~/nura/stale-pkgs-20261208/`；`pmbootstrap -y zap` 清掉 chroot；`pmbootstrap index` 重建本機套件索引；再 `install`。 |
| 補丁／套件 | 無 |
| 上游查證 | 不適用 |
| 驗證 | 2026-12-08 19:00 重新 `install`，19:02 `DONE!`。 |
| 狀態 | 已解決。規則：撤回的套件版本要從本機套件庫移走；產映像前先 `zap`。 |
| 原始紀錄 | VM `~/.local/var/pmbootstrap/log.txt`（2026-12-08 17:51～19:02）；buffybox r3 撤回見 [docs/26](../26-Z01R修正比對-2026-12-06.md) 第三節 |

### ENV-08 改配方後要 `pmbootstrap checksum`；avbtool 的套件名稱

| 項目 | 內容 |
| --- | --- |
| 症狀 | 修改 APKBUILD 或補丁後直接建置會因 sha512sums 不符失敗（每次改版都先跑 checksum）。另外 `pmbootstrap chroot --add avbtool -- avbtool make_vbmeta_image …` 失敗：`ERROR: avbtool: Could not find it in pmaports or any APKINDEX!`。 |
| 根因 | APKBUILD 的 `sha512sums` 要跟著來源檔更新；avbtool 在 Alpine 的套件名是 `android-tools-avbtool`，不是 `avbtool`。 |
| 解法 | 每次改 pmaports：pkgrel +1 → `pmbootstrap checksum <套件>` → 有改 kernel config 時 `pmbootstrap kconfig check linux-postmarketos-mediatek-mt6785` → 提交 → `pmbootstrap build`。產 vbmeta 用 `--add android-tools-avbtool`。 |
| 補丁／套件 | 無 |
| 上游查證 | 不適用 |
| 驗證 | 2026-12-08 checksum、kconfig check 流程成功；avbtool 改名後的指令是否執行過，紀錄中未見（未確認）。 |
| 狀態 | 已解決（作業流程） |
| 原始紀錄 | [RELEASE.md](../RELEASE.md) 步驟 1；VM `~/.local/var/pmbootstrap/log.txt`（2026-12-08 19:06、19:34） |

### ENV-09 pmbootstrap 不展開 APKBUILD 裡 `case $CARCH` 的相依

| 項目 | 內容 |
| --- | --- |
| 症狀 | 建 `temp/pulseaudio` 時缺 `webrtc-audio-processing-1-dev`。 |
| 根因 | pmbootstrap 不會展開 APKBUILD 裡 `case $CARCH` 區塊中的 makedepends。 |
| 解法 | 把 `webrtc-audio-processing-1-dev` 直接列進 makedepends。 |
| 補丁／套件 | `temp/pulseaudio` 17.0-r99 |
| 上游查證 | Alpine APKBUILD |
| 驗證 | 建置成功。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/24](../24-周邊收尾-2026-12-05.md) 第十節 |

### ENV-10 pmbootstrap chroot 沒有可寫的 `/dev/shm`，部分套件測試失敗

| 項目 | 內容 |
| --- | --- |
| 症狀 | `temp/pulseaudio` 的 memblock-test、srbchannel-test 失敗。 |
| 根因 | 這兩項測試需要可寫的 `/dev/shm`，pmbootstrap chroot 沒有。 |
| 解法 | APKBUILD 加 `options="!check"`；其他 49 項測試在本機確認通過。 |
| 補丁／套件 | `temp/pulseaudio` 17.0-r99 |
| 上游查證 | 文件未記載 |
| 驗證 | 其他 49 項通過。 |
| 狀態 | 已解決（略過測試） |
| 原始紀錄 | [docs/24](../24-周邊收尾-2026-12-05.md) 第十節 |

### ENV-11 kernel 建置時間與磁碟空間

| 項目 | 內容 |
| --- | --- |
| 症狀 | kernel 建置很久、建置樹佔空間大。 |
| 根因 | VM 只有 4 vCPU；換新主線版本時原始碼全新，ccache 用不上。 |
| 解法 | 時間參考：6.16 + Wi-Fi 第一次 LLVM 建置 17 分鐘；7.3.7-r0 約 47 分鐘；7.3.7-r1（只改 dts，有快取）約 5 分鐘；7.4_rc5-r0 `pmbootstrap build --force` 約 8 小時 45 分（CPU 時間 32 小時）。空間規則（AGENTS.md）：完整建置前至少 15 GiB 可用、目標 30 GiB；最多兩個 kernel 工作樹。7.4 準備時 VM 剩 63 GB，新工作樹＋建置約 9 GB：以 `git worktree remove` 移除 `wt-71`（分支 `begonia-7.1-battery-v2` 保留），`out71`（約 7 GB）刪除前把 config、System.map、HEAD 資訊與 SHA256SUMS 封存到 `~/nura/eval/archive-71/`。更早的 7.4 評估樹（`k.git` 1.3 GB、`wt-74` 2.0 GB、`out74` 2.0 GB）也照同規則管理。 |
| 補丁／套件 | 無 |
| 上游查證 | 不適用 |
| 驗證 | 目前兩個工作樹 `wt-73`、`wt-74`。封存的驗證細節文件未寫。 |
| 補充（2026-12-21） | 換成 7.4 正式版時原始碼目錄由 `linux-7.4-rc5` 變成 `linux-7.4`，ccache 幾乎全部沒命中（每分鐘約 15 個物件，約 7,800 個物件要 8～9 小時）。原因是 ccache 預設 `hash_dir = true`，有 `-g`（BTF 需要除錯資訊）時把工作目錄算進雜湊。已在 VM `~/.local/var/pmbootstrap/cache_ccache_aarch64/ccache.conf` 加 `hash_dir = false`（檔案屬 chroot 使用者，要 sudo 寫）；只對之後建立的快取項目有效，所以 7.4-r0 仍是冷建置，下次換版本（如 7.4.1）才會受益。代價是除錯資訊的 comp_dir 可能是舊路徑，不影響執行與 BTF。 |
| 狀態 | 已解決（規則） |
| 原始紀錄 | [docs/03](../03-WiFi與OTG最小整合-2026-11-30.md)；[docs/05](../05-Linux7.4移植評估-2026-11-30.md)「試做環境」；[docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第九節；[docs/27](../27-Linux7.4遷移評估-2026-12-06.md) 第三、五節；[docs/29](../29-Linux7.4上機測試-2026-12-07.md) 第三節 |

### ENV-12 不可在 VM 主機上對 kernel 跑 `make olddefconfig`；驗證建置與套件用不同 clang

| 項目 | 內容 |
| --- | --- |
| 症狀 | 在 VM（Ubuntu）上跑 `olddefconfig` 後，config 中編譯器相關選項（例如 `ARM64_LSUI`、`CC_*`、`CONFIG_CC_VERSION_TEXT`）被改掉；`out74` 驗證建置的結果和套件不完全一樣（例如 BTI）。 |
| 根因 | olddefconfig 依當下編譯器偵測結果改寫工具鏈相關選項。VM 本機是 Ubuntu clang 18，pmbootstrap 套件用 Alpine clang 23。 |
| 解法 | config 只手改需要的選項；正規化用 `pmbootstrap kconfig migrate`（在 Alpine 環境）。7.4 起提交的 config 一律取自實際套件裝出的 `/boot/config`。BUILD.md 也提醒：提交回配方前只保留真正要改的選項。 |
| 補丁／套件 | 無 |
| 上游查證 | 無 |
| 驗證 | 文件未記載 |
| 狀態 | 已解決（作業規則） |
| 原始紀錄 | [docs/03](../03-WiFi與OTG最小整合-2026-11-30.md)「改動內容」；[docs/13](../13-硬體盤點-2026-12-01.md)「pstore」；[docs/16](../16-交接-2026-12-02.md)「四、重要陷阱」；[docs/29](../29-Linux7.4上機測試-2026-12-07.md) 第二、三節 |

### ENV-13 Image 與模組必須同一次建置（`BTF: -22`）

| 項目 | 內容 |
| --- | --- |
| 症狀 | `failed to validate module … BTF: -22`，大部分模組載入失敗（Wi-Fi 起不來）。 |
| 根因 | 模組的 BTF 與新 Image 不符：只換了 Image、沿用舊模組；或刷回舊 boot 但 rootfs 留著新版模組（docs/20 r4 救援）。 |
| 解法 | **Image 與模組必須一起建置與安裝**；不能用 `KERNELRELEASE=` 硬套舊版本字串。上機一律打包成 apk 用 `apk add` 安裝。刷回舊 boot 後要再裝同版本的 kernel apk（見 ENV-24）。 |
| 補丁／套件 | 無 |
| 上游查證 | 無 |
| 驗證 | 一起安裝後正常。 |
| 狀態 | 已解決（規則） |
| 原始紀錄 | [docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第六節；[docs/20](../20-開機黑屏-2026-12-03.md) 第七節 |

### ENV-14 用官方 kernel 配本分支 initramfs／rootfs 的對照映像只會黑屏

| 項目 | 內容 |
| --- | --- |
| 症狀 | 6.16 時期想做對照組：官方 kernel＋本分支 initramfs／rootfs，開機黑屏。 |
| 根因 | kernel 與模組不是同一個 build（同 ENV-13）。 |
| 解法 | 這種混合映像不能當有效對照組，不再使用。 |
| 補丁／套件 | 無 |
| 上游查證 | — |
| 驗證 | 實測黑屏。 |
| 狀態 | 放棄 |
| 原始紀錄 | [docs/03](../03-WiFi與OTG最小整合-2026-11-30.md)「刷機紀錄與注意事項」 |

### ENV-15 clang 的 `-Werror=strict-prototypes`（原廠 Wi-Fi 驅動）

| 項目 | 內容 |
| --- | --- |
| 症狀 | clang 在 5 個沒有 `(void)` 的函式宣告上觸發 `-Werror=strict-prototypes`。 |
| 根因 | MR !2 原本用 gcc 編譯；Nura kernel 用 LLVM 建置。 |
| 解法 | 維持 LLVM，加補丁 `0001-begonia-wifi-add-void-prototypes-for-clang.patch`（無功能變更）；7.1 系列為補丁 0005。 |
| 補丁／套件 | kernel 6.16.4-r2 起；7.1 系列 0005 |
| 上游查證 | mt6785-mainline/linux MR !2 |
| 驗證 | VM 原生 aarch64、LLVM 建置通過（17 分鐘）。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/03](../03-WiFi與OTG最小整合-2026-11-30.md)「改動內容」；[docs/06](../06-Linux7.1移植與Wi-Fi-2026-12-01.md)「套件內容」 |

### ENV-16 郵件列表補丁原文缺 `MODULE_IMPORT_NS("IIO_CONSUMER")`，modpost 失敗

| 項目 | 內容 |
| --- | --- |
| 症狀 | 0211（MT6359 PMIC 溫度）以模組建置時 modpost 失敗。 |
| 根因 | 郵件列表原文漏了 `MODULE_IMPORT_NS("IIO_CONSUMER")`（只在內建時不會出錯）。 |
| 解法 | 在 0212 補上；0210（accdet）同樣補上。 |
| 補丁／套件 | 7.3 系列 0210～0212（kernel 7.3.7-r19） |
| 上游查證 | 郵件列表原文 |
| 驗證 | r19 建置通過。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/24](../24-周邊收尾-2026-12-05.md) 第一節 |

### ENV-17 dtb 的檔名與測試方式

| 項目 | 內容 |
| --- | --- |
| 症狀 | (1) 7.3.7-r0 比對 dtb 時兩邊都是空的；(2) 把測試 dtb 放 `/boot` 根目錄，重做 boot.img 後被覆蓋、沒生效。 |
| 根因 | (1) 套件只有 `mt6785-xiaomi-begonia-csot.dtb`、`mt6785-xiaomi-begonia-tianma.dtb`，沒有 `mt6785-xiaomi-begonia.dtb`；(2) boot-deploy 取的是 `/boot/dtbs/mediatek/` 的檔案。 |
| 解法 | 比對用正確檔名；只換 dtb 測試時把檔案放 `/boot/dtbs/mediatek/` 再跑 `mkinitfs`。手改 dtb 可用 `fdtput`（例：`fdtput -d … /soc/watchdog@10007000 interrupts`），先備份原檔與 boot 分割區。 |
| 補丁／套件 | 無 |
| 上游查證 | boot-deploy 行為 |
| 驗證 | 重新比對相同；磁力計測試 dtb 成功生效。 |
| 狀態 | 已解決（作法紀錄） |
| 原始紀錄 | [docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第九節；[docs/29](../29-Linux7.4上機測試-2026-12-07.md)「磁力計 mount-matrix 實測」 |

### ENV-18 dt-schema 驗證與上游查證工具

| 項目 | 內容 |
| --- | --- |
| 症狀 | (1) 電池 DT 補丁 0010 當時沒經過 binding 驗證（VM 沒裝 dtschema）；(2) lore.kernel.org 自動抓取回 403，無法自動搜尋郵件列表。 |
| 根因 | 工具未安裝；lore 擋自動抓取。 |
| 解法 | (1) docs/11 在 VM 安裝 dtschema 2026.9，7.1-r8 的 0016／0017 binding 修正完成；(2) 改用 ratatoskr.run 依主旨／寄件者搜尋 linux-iio、linux-pm、linux-rtc、linux-mediatek、devicetree、linux-usb、phone-devel。主旨用字不同的系列可能漏掉，查不到時仍標「未確認」。 |
| 補丁／套件 | 7.1 系列 0016、0017 |
| 上游查證 | 透過 ratatoskr.run 找到 iio.git `3032c3811a8b` 等 |
| 驗證 | 見 docs/11、docs/12 |
| 狀態 | 部分解決（lore 仍無法自動查） |
| 原始紀錄 | [docs/08](../08-電池電量-2026-12-01.md)「已知限制」；[docs/11](../11-已知問題修正-2026-12-01.md) §3；[docs/12](../12-自寫機制清查-2026-12-01.md)「查過的來源」 |

### ENV-19 刷機一定要先刷停用驗證的 vbmeta

| 項目 | 內容 |
| --- | --- |
| 症狀 | 直接 `fastboot flash boot` 後，手機在 Redmi 標誌處重開機。 |
| 根因 | AVB 驗證未停用。 |
| 解法 | 刷停用驗證的 vbmeta：`avbtool make_vbmeta_image --flags 2 --padding_size 2048 --output vbmeta-disabled.img`（等同 `pmbootstrap flasher flash_vbmeta`），`fastboot flash vbmeta vbmeta-disabled.img`。只需一次。 |
| 補丁／套件 | 無 |
| 上游查證 | pmOS wiki begonia 頁 |
| 驗證 | 之後可開機。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/03](../03-WiFi與OTG最小整合-2026-11-30.md)「刷機紀錄與注意事項」；[INSTALL.md](../INSTALL.md) 第 5 節 |

### ENV-20 LK 不支援 `fastboot boot`

| 項目 | 內容 |
| --- | --- |
| 症狀 | `fastboot boot boot.img` 映像傳得上去，但回報 `Booting FAILED (usb_read failed …)`，手機停在 MIUI 標誌、按鍵無反應。 |
| 根因 | 這台的 LK 不支援從 RAM 開機。 |
| 解法 | 長按「電源＋音量下」回 fastboot。測試新 kernel 只能 `fastboot flash boot` 或在手機上 `apk add`（會自動寫 boot），所以**每次換 kernel 前都要先備份 boot 分割區**（見 ENV-24）。 |
| 補丁／套件 | 無 |
| 上游查證 | — |
| 驗證 | 2026-11-30 實測。 |
| 狀態 | 迴避（LK 限制，無法修） |
| 原始紀錄 | [docs/03](../03-WiFi與OTG最小整合-2026-11-30.md)；[docs/16](../16-交接-2026-12-02.md)「二、環境與連線」；[docs/20](../20-開機黑屏-2026-12-03.md) |

### ENV-21 boot 映像 cmdline 欄位只有 512 位元組

| 項目 | 內容 |
| --- | --- |
| 症狀 | 加了 8 個 trace 事件（cmdline 537 位元組）後，initramfs 找不到 root。 |
| 根因 | boot 映像檔頭的 cmdline 欄位只有 512 位元組，`pmos_root_uuid` 被擠到 LK 不讀的延伸欄位。 |
| 解法 | fastboot 刷回備份 `local/backups/boot-7.3.7-r3-20261204.img` 復原；縮成 5 個事件（451 位元組）。之後加 cmdline（`/etc/kernel-cmdline.d/*.conf` 或 deviceinfo）都要算總長度（r4＋`clk_ignore_unused` 時為 469 位元組）。 |
| 補丁／套件 | 無 |
| 上游查證 | 無 |
| 驗證 | 縮短後正常。 |
| 狀態 | 已解決（陷阱已記錄） |
| 原始紀錄 | [docs/20](../20-開機黑屏-2026-12-03.md) 第六、七節 |

### ENV-22 不要改 kernel 載入位址

| 項目 | 內容 |
| --- | --- |
| 症狀 | 為了消除 `KASLR disabled due to lack of seed`、`Kernel image misaligned` 而改載入位址：r14、r15 都開不了機（r14 刷回 r13 後 ramoops 有 CPU0 RCU stall、`timer wakeup didn't happen`）。 |
| 根因 | r14 改 `deviceinfo_flash_offset_kernel="0x00188000"`（載入到 0x40200000，2 MB 對齊）＋`nokaslr`＋EL2 timer PPI 12；r15 拿掉 PPI 12 仍開不了機。共同改動是載入位址，判斷為主因。KASLR 需要 LK 提供 seed，LK 不提供。 |
| 解法 | device 7-r16 改回 `0x00008000`、拿掉 `nokaslr`。兩條訊息視為 bootloader 限制，不修。**不要改 kernel 載入位址。** |
| 補丁／套件 | device-xiaomi-begonia 7-r16 |
| 上游查證 | — |
| 驗證 | 兩次都由使用者進 fastboot 刷回 `local/backups/boot-7.3.7-r13-20261205.img` 救回。 |
| 狀態 | 不做（決定） |
| 原始紀錄 | [docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) 第四、五節 |

### ENV-23 進 fastboot 的方法（說法不一，最後採用 `reboot-bootloader`）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 早期只能長按「電源＋音量下」進 fastboot；`reboot bootloader` 的參數不會傳給 LK。之後各文件說法不同：docs/04、06 寫 `sudo reboot bootloader` 可用；docs/16 寫 `systemctl reboot bootloader` 不行，要用手機上自建的 `/usr/local/bin/fastboot`；docs/12 之後改名為 `reboot-bootloader`。 |
| 根因 | LK 用 PMIC RTC `RTC_PDN1` bit 13 判斷要不要進 fastboot（原廠 `rtc_mark_fast()`），DTB 原本沒有 reboot-mode 節點。`systemctl reboot bootloader` 不行的原因文件沒寫（未確認）。 |
| 解法 | **kernel**：`rtc-mt6397` 補丁在 DT 有 `mode-bootloader` 時註冊 reboot-mode，寫 `RTC_PDN1` 再觸發 `WRTGR`；begonia DT `&mt6359rtc { mode-bootloader = <0x2000>; };`（6.16.4-r3 起；7.1 系列 0002；7.3／7.4 沿用，7.4 與上游新增的 RTC nvmem 並存）。**使用者空間（最終做法）**：device-xiaomi-begonia 7-r12 起提供 `/usr/bin/reboot-bootloader`，內容是 `systemctl --reboot-argument=bootloader reboot`（非 root 時經 `sudo`）。原本手機上的 `/usr/local/bin/fastboot` 因與 android-tools 的 `fastboot` 檔名衝突而改名。用法：手機上 `sudo reboot-bootloader`；Mac 上 `fastboot reboot` 回系統（LK 會清旗標）。非 tty 的 ssh 執行 sudo 需要從 stdin 給密碼（`sudo -S`），或用 root。備援：關機狀態按住「音量下＋電源」。 |
| 補丁／套件 | kernel：6.16 `0002-rtc-mt6397-reboot-mode-for-begonia-fastboot.patch`、7.1 系列 0002；device 7-r12 `reboot-bootloader`（repo `pmaports-patches/linux-7.3/0010`） |
| 上游查證 | Z01R（SDM845 上游已有 reboot-mode，用 `systemctl --reboot-argument=bootloader reboot`）；MT6895-Mainline PR #24；原廠 MiCode `begonia-r-oss`；mainline `rtc-mt6397`（7.4-rc5 的 nvmem spare 不含 `RTC_PDN1`）。試過但不採用的做法見下方。 |
| 驗證 | 6.16／7.1：約 10 秒進 LK fastboot（Mac 看到 `product: begonia`）；2026-12-02 root 與一般使用者都能進；7.3：約 7 秒進 fastboot、`fastboot reboot` 約 22 秒回系統。 |
| 狀態 | 已解決（kernel 補丁未送上游；上游化方式待定，見 [KERNEL-MIGRATION](KERNEL-MIGRATION.md) KMIG-24） |
| 原始紀錄 | [docs/04](../04-從Linux重開進fastboot調查-2026-11-30.md)；[docs/06](../06-Linux7.1移植與Wi-Fi-2026-12-01.md)「實機結果」；[docs/12](../12-自寫機制清查-2026-12-01.md)「寫回套件」；[docs/16](../16-交接-2026-12-02.md)「二、環境與連線」；[docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第八節 |

### ENV-24 boot 分割區備份與救援程序

| 項目 | 內容 |
| --- | --- |
| 症狀 | 新 kernel／cmdline／載入位址開不了機時，沒有 `fastboot boot` 可以臨時試，必須刷回舊 boot。 |
| 根因 | ENV-20；另外刷回舊 boot 後 rootfs 的模組版本不一致（ENV-13）。 |
| 解法 | **刷寫前一律備份 boot 分割區**到 repo `local/backups/`（檔名含 kernel／device 版本與日期，記 sha256，開頭應是 `ANDROID!`）。救援步驟：(1) 開不了機：使用者手動進 fastboot，`fastboot flash boot <備份>`；(2) 刷回後模組不符（`BTF: -22`、Wi-Fi 沒起來）：用 USB 網路 ssh 進去，`apk add --allow-untrusted` 同版本 kernel apk（VM `~/.local/var/pmbootstrap/packages/edge/aarch64/`）再重開；(3) USB 網路 IP 衝突：Mac 同時接另一台 pmOS 裝置時兩邊都是 172.16.42.2，改用 begonia 介面的 IPv6 link-local 位址連；(4) lightdm 起不來螢幕空白：`chvt 1` 並啟動 buffyboard；(5) 7.4 回 7.3：手機上 `apk add --allow-untrusted linux-postmarketos-mediatek-mt6785-7.3.7-r21.apk` 後重開，開不了機就刷 `boot-7.3.7-r21-d19-20261207.img` 再補裝 r21 套件；(6) 關機充電 hook 卡住：拔充電線，長按電源鍵約 4 秒強制關機，再按電源鍵以一般模式開機（hook 不動作），仍不行刷 `boot-7.4rc5-r0-d19-20261208.img`。 |
| 補丁／套件 | 無 |
| 上游查證 | 不適用 |
| 驗證 | r4→r3-trace、r14／r15→r13、cmdline 過長→r3 都實際救回。7.4→7.3 回退與關機充電還原只寫了程序，未記錄實際演練。 |
| 狀態 | 已解決（程序） |
| 原始紀錄 | [docs/08](../08-電池電量-2026-12-01.md)「實機結果」；[docs/11](../11-已知問題修正-2026-12-01.md)；[docs/18](../18-Linux7.3-rebase-2026-12-03.md)；[docs/20](../20-開機黑屏-2026-12-03.md) 第七節；[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md)；[docs/25](../25-關機充電調查-2026-12-06.md) 第七節；[docs/29](../29-Linux7.4上機測試-2026-12-07.md) 第四、五節 |

主要備份（repo `local/backups/`）：

| 檔案 | 說明 |
| --- | --- |
| `boot-7.1-r5-20261201/` | 7.1-r5（sha256 `2bc0e07b…991d`）；r4 的 boot dump 在 `/Volumes/Internal-Storage/RedmiNote8Pro-Nura/images/20261201-boot-7.1-r4/` |
| `boot-7.1-r30-20261202/` | 7.1-r30＋device 7-r9 救援映像 |
| `boot-r48-20261203.img` | 回到 7.1（r48，除錯版） |
| `boot-7.3.7-r0-20261203.img`、`boot-7.3.7-r1-20261203.img` | 看門狗修正前後（r1 sha256 `808bc7c6…97454`） |
| `boot-7.3.7-r3-20261204.img`、`boot-7.3.7-r3-trace-20261204.img` | cmdline 過長、r4 開不了機時用 |
| `boot-7.3.7-r5-20261204.img` | simple-framebuffer 版（sha256 `16d3404f0734c198…`） |
| `boot-7.3.7-r13-20261205.img` | r14／r15 開不了機時用（sha256 `b89466bd…`） |
| `boot-7.3.7-r16-d16-20261205.img`、`boot-7.3.7-r17-d17-20261205.img` | r16（`c21bf80a…`）、r17（`6ae2242b…`） |
| `boot-7.3.7-r19-20261206.img`、`boot-7.3.7-r21-d19-20261207.img` | 7.3 最後版本（r21 sha256 `48418d53…`），7.4 上機前 |
| `boot-7.4rc5-r0-d19-20261208.img`、`boot-7.4rc5-r0-d25-20261208.img` | 7.4 r0，關機充電 hook 前後 |
| `boot-7.4rc5-r1-d25-20261208.img` | r2 觸控修正上機前（sha256 `c1d1abd9…`） |

### ENV-25 在 ssh 指令中用 `pkill -f` 會砍到自己

| 項目 | 內容 |
| --- | --- |
| 症狀 | 2026-12-02 用 `pkill -f "pmbootstrap build"` 把自己的 ssh 連線和建置一起砍了。 |
| 根因 | `pkill -f` 比對完整命令列，ssh 遠端執行的 shell 命令列本身就含有 `pmbootstrap build` 字串。 |
| 解法 | ssh 指令裡不要用 `pkill -f` 比對會出現在自己命令列的字串（改用 PID 檔或 `systemd-run` 的 unit 名稱停止）。 |
| 補丁／套件 | 無 |
| 上游查證 | 無 |
| 驗證 | 無 |
| 狀態 | 作業規則 |
| 原始紀錄 | [docs/16](../16-交接-2026-12-02.md)「四、重要陷阱」 |

### ENV-26 pstore／ramoops 的陷阱

| 項目 | 內容 |
| --- | --- |
| 症狀 | (1) 早期 oops 後 pstore 沒有紀錄；(2) 刻意 panic 與一般重開後 `/sys/fs/pstore` 是空的；(3) panic 後又看到「舊的」pstore 檔；(4) 7.3 期間長按重開後讀 console-ramoops，一直讀到很久以前的同一份 log；(5) `/sys/fs/pstore` 看起來永遠是空的。 |
| 根因 | (1) `PSTORE_RAM=m` 沒自動載入、沒開 `PSTORE_CONSOLE`（LK 以開機參數提供 ramoops：`mem_address=0x4d010000`、`mem_size=0xe0000`）；(2) 一般重開與 panic 走 PSCI，DRAM 不保留；(3) 刪除 `/var/lib/systemd/pstore` 舊檔後幾秒內就 panic，刪除還沒寫回磁碟；(4) LK 的 kedump 把 pstore 備份到 `expdb` 分割區，判定上次異常（例如長按造成 full PMIC reset）時寫回 ramoops 區域；(5) `systemd-pstore.service` 會把內容搬到 `/var/lib/systemd/pstore`。 |
| 解法 | (1) kernel 7.1-r23：`PSTORE_RAM=y`、`PSTORE_CONSOLE=y`（`REED_SOLOMON=y`）；(2) 7.1-r25 補丁 0027（`mtk_wdt` DDR reserve，panic 時保留 DRAM）；一般重開不保留屬設計；(3) **測 pstore／panic 前先 `sync`**；(4) 不依賴 console-ramoops 判斷最近一次重置；(5) 到 `/var/lib/systemd/pstore` 找。`pstore: backend (ramoops) writing error (-28)` 是 panic 時只存第一段的正常行為，無害。 |
| 補丁／套件 | 7.1-r23 config；7.1 系列 0027（7.3／7.4 沿用，7.4 併入上游 `mtk_wdt.c` 重構） |
| 上游查證 | 主線與 linux-next `mtk_wdt` 沒有 DDR reserve；原廠 `mtk_wdt_v2.c` 只當硬體行為參考 |
| 驗證 | r25：SysRq c panic 後 `/var/lib/systemd/pstore/` 有 `dmesg-ramoops-0`、`console-ramoops-0`；7.4 連續重開 10 輪 pstore 0。 |
| 狀態 | 已解決（一般重開不保留） |
| 原始紀錄 | [docs/11](../11-已知問題修正-2026-12-01.md)「實機結果」；[docs/13](../13-硬體盤點-2026-12-01.md)「pstore」「DDR reserve」；[docs/16](../16-交接-2026-12-02.md)「四、重要陷阱」；[docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第六、八節 |

### ENV-27 journal 的陷阱：`--since` 不可靠、最後一筆時間不等於當機時間

| 項目 | 內容 |
| --- | --- |
| 症狀 | (1) 手機上 `journalctl --since` 結果不可靠；(2) 自行重置時 journal 最後一筆多在開機 27～33 秒，比最後回 ping（62～92 秒）早 25～36 秒，一度誤推論「ssh 登出 6 秒後卡住」。 |
| 根因 | (1) 未確認（文件沒寫，推測與 RTC／時間同步有關；expdb 紀錄顯示 RTC 年份多 68、比系統時鐘快約 16 秒）；(2) `vm.dirty_expire_centisecs = 3000`、`dirty_writeback_centisecs = 500`，重置時還沒寫回的 journal 頁面直接遺失。 |
| 解法 | (1) 改用 `journalctl --show-cursor`／`--after-cursor`；(2) 除錯時設 `/etc/sysctl.d/99-debug-writeback.conf`（1 秒）或改用網路串流 log（ENV-28）。開機黑屏但 kernel 有跑到 systemd 時，rootfs 的 journal 若是持久的（7-r36 起預設只存記憶體，需先 `sudo begonia-persistent-log on`，見 USERSPACE UI-22）：刷回能開的版本後用 `journalctl --list-boots`、`journalctl -b -N` 看，是最有用的資料來源。 |
| 補丁／套件 | 無 |
| 上游查證 | 無 |
| 驗證 | 7.3 黑屏就是靠持久 journal 找出 UFS 與面板問題。 |
| 狀態 | 已解決（迴避） |
| 原始紀錄 | [docs/16](../16-交接-2026-12-02.md)「四、重要陷阱」；[docs/17](../17-參考原廠補齊硬體-2026-12-02.md)「重置來源：expdb」；[docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第六、八、九節 |

### ENV-28 抓重置前的 log：網路串流與 expdb

| 項目 | 內容 |
| --- | --- |
| 症狀 | 套件沒開 netconsole、console-ramoops 不可靠、journal 會遺失最後 30 秒，重置原因無從查起。 |
| 根因 | 見 ENV-26、ENV-27。 |
| 解法 | (1) 網路串流：除錯服務 `debug-logstream-kmsg`／`debug-logstream-journal` 把 `cat /dev/kmsg`、`journalctl -f` 經 busybox `nc -u` 送到 Mac 上的 UDP 接收程式（只收手機 IP）。6667 埠有區網雜訊，改用 51666／51667。服務要加 `StartLimitIntervalSec=0`，否則網路未就緒時連續失敗會被 systemd 停掉。(2) 唯讀讀出 `expdb` 分割區：保留最近多次開機的 preloader／LK 紀錄（RGU `STA`、`NONRST_REG`、`g_rgu_status`）。正常 reboot：`STA` 0x40000000；硬體看門狗重置：`STA` 0xE0000000、`g_rgu_status` 6，約 3 秒後必有一筆 `STA` 0 的開機。另外 LK 每次都傳 `androidboot.bootreason=lk_crash`，不能用來判斷重置原因。 |
| 補丁／套件 | 無（除錯服務用完已移除，見 ENV-33） |
| 上游查證 | 無 |
| 驗證 | 7.3 閒置重置：10 輪 8/10 重置，串流證明重置前 kernel 沒有任何錯誤（最終原因是看門狗 bark 中斷）；expdb 與 journal 對照 5 次都是硬體看門狗重置。 |
| 狀態 | 已解決（方法） |
| 原始紀錄 | [docs/13](../13-硬體盤點-2026-12-01.md)「pstore」；[docs/17](../17-參考原廠補齊硬體-2026-12-02.md)「自行重置調查」；[docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第九節 |

### ENV-29 從 ssh 執行程式的陷阱（kmscube、nohup、PulseAudio、monitor-sensor）

| 項目 | 內容 |
| --- | --- |
| 症狀 | (1) kmscube 從 ssh 執行印「user interrupted!」立刻結束；(2) 用 ssh `nohup` 背景錄音在 session 結束時被終止；(3) 最後一個 ssh 斷線約 10 秒後，PulseAudio 與背景錄音一起被停掉；(4) ssh 下 `monitor-sensor` 被拒；(5) ssh 下 `aplay -l` 看不到音效卡、`amixer` 要 sudo。 |
| 根因 | (1) stdin 可讀，kmscube 視為使用者中斷；(2)(3) systemd 在 session／user manager 結束時終止其行程；(4) 感測器權限由 polkit 只給本機作用中的工作階段；(5) 使用者不在 audio 群組、裝置權限屬本機 seat（細節見[音效頁](AUDIO.md)）。 |
| 解法 | (1) 給不會送資料的 stdin，例如 `sleep 40 \| kmscube …`；(2) 改用 `systemd-run`；(3) 測試期間保持一條 ssh 連線；(4) 在本機工作階段測；(5) 用 sudo。 |
| 補丁／套件 | 無 |
| 上游查證 | 無 |
| 驗證 | kmscube 54.5 fps 跑完；`systemd-run` 180 秒錄音完整。 |
| 狀態 | 已解決（作業知識） |
| 原始紀錄 | [docs/14](../14-已知問題第二輪-2026-12-01.md)「GPU 3D」；[docs/16](../16-交接-2026-12-02.md)「四、重要陷阱」；[docs/17](../17-參考原廠補齊硬體-2026-12-02.md)「r43 其他測試」；[docs/19](../19-音效UCM-2026-12-03.md) 第四節；[docs/26](../26-Z01R修正比對-2026-12-06.md) 第二節 |

### ENV-30 `amixer cget` 少了 `iface=CARD` 讀回空值

| 項目 | 內容 |
| --- | --- |
| 症狀 | 重開驗證迴圈 50 輪讀 `Headset Jack` 都是空值，卻被記成「每輪都是 on」。 |
| 根因 | 用了 `amixer cget name="Headset Jack"`，jack 控制項在 CARD 介面，少了 `iface=CARD`。 |
| 解法 | 用 `amixer cget iface=CARD,name="Headset Jack"`；結論另以暫存器與 `EVIOCGSW` 驗證。腳本要檢查讀回值不是空的。 |
| 補丁／套件 | 無 |
| 上游查證 | 無 |
| 驗證 | 更正後的耳機偵測結論見[音效頁](AUDIO.md)。 |
| 狀態 | 已解決（測試技巧） |
| 原始紀錄 | [docs/17](../17-參考原廠補齊硬體-2026-12-02.md)「r42 重開驗證」 |

### ENV-31 重開／閒置測試腳本的缺陷

| 項目 | 內容 |
| --- | --- |
| 症狀 | (1) `idle73.sh` 的「正常」輪次實際只監看到開機後約 93 秒（原定 150 秒）；(2) 7.4 第一版重開腳本第 7 輪誤判 NO_BOOT，手機實際正常開機；(3) 7.1-r35 只測 5 輪就漏掉 vsram_md 的偶發重置。 |
| 根因 | (1) ping 成功時每次迴圈不到 1 秒，卻用迴圈次數計時；(2) 開機偵測方式錯誤；(3) 偶發問題樣本不足。 |
| 解法 | (1) 改寫為 `idle73pkg.sh`：每輪先重開、ssh 一次後只 ping（約每 2 秒），連續 20 秒不通判定重置，以實際經過時間計滿 150 秒；(2) 用 `/proc/sys/kernel/random/boot_id` 確認是新開機；(3) 規則：偶發問題至少連續重開 10 輪才下結論。 |
| 補丁／套件 | 無 |
| 上游查證 | 無 |
| 驗證 | (1) 新腳本測到 7/10；(2) 重跑第 7～10 輪通過；(3) 7.1-r36 連續重開 10 次正常。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/16](../16-交接-2026-12-02.md)「三、規則與習慣」；[docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第八、九節；[docs/29](../29-Linux7.4上機測試-2026-12-07.md)「連續重開＋閒置 10 輪」 |

### ENV-32 USB 網路 172.16.42.1 送來的主機金鑰不同

| 項目 | 內容 |
| --- | --- |
| 症狀 | 用 USB 網路連 `172.16.42.1` 時，ssh 主機金鑰與手機不同。 |
| 根因 | 未確認。可能是同時接在 Mac 上的另一台 pmOS 裝置（Zenfone）也用 172.16.42.1；Mac 預設 known_hosts 裡的 172.16.42.1 屬於那台。 |
| 解法 | 連 begonia 一律指定 `-o UserKnownHostsFile=~/.ssh/known_hosts_begonia`；監看改用 Wi-Fi 固定 IP；兩台同時接 USB 時用 IPv6 link-local（見 ENV-24）。 |
| 補丁／套件 | 無 |
| 上游查證 | 無 |
| 驗證 | 無 |
| 狀態 | 迴避（原因未查） |
| 原始紀錄 | [docs/17](../17-參考原廠補齊硬體-2026-12-02.md)「關鍵實驗：不載入 connsys」；[docs/20](../20-開機黑屏-2026-12-03.md) 第七節 |

### ENV-33 手機上的除錯設定與手動修改要清掉或寫回套件

| 項目 | 內容 |
| --- | --- |
| 症狀 | 除錯期間（7.1 r44～r48）在手機加了多個服務、sysctl、cmdline 與除錯 kernel；另外有一批手動修正檔不屬於任何套件。 |
| 根因 | 除錯需要；早期修正先在手機上手改。 |
| 解法 | **除錯設定**：2026-12-03 先備份 r1 boot（`local/backups/boot-7.3.7-r1-20261203.img`），除錯檔案封存 `local/debug-archive/phone-debug-20261203.tar.gz`，停用並刪除 `debug-kmsg-heartbeat`、`debug-logstream-journal`、`debug-logstream-kmsg`、`debug-systracker`、`debug-busy`、`debug-noconn-cycle` 服務，sysctl `90-debug-printk`、`91-debug-lockup`、`99-debug-writeback`，`/etc/kernel-cmdline.d/90-debug-pseudo-nmi.conf`，`/usr/local/bin/debug-*`，`/var/lib/debug-cycle`；`mkinitfs` 重建並刷 boot。**手動修正**：device 7-r12 寫回套件（以 `apk audit` 與 `/usr/local`、`/etc/systemd/system` 清點）：watchdog 設定 → `/usr/lib/systemd/system.conf.d/90-begonia-watchdog.conf`；`/usr/local/bin/fastboot` → `/usr/bin/reboot-bootloader`；`console-power-key`、`console-unblank-watch` → `-buffyboard` 子套件；手動版本封存 `local/backups/handfixes-20261204.tar`（sha256 `ae70d85c…`）。規則：手機上的腳本／設定都要進 pmaports。例外：RustDesk 等使用者自裝的測試工具不寫回（docs/29）。 |
| 補丁／套件 | device-xiaomi-begonia 7-r12（repo `pmaports-patches/linux-7.3/0010`） |
| 上游查證 | watchdog 設定位置同 device-google-gru |
| 驗證 | 清除後 cmdline 無 `pseudo_nmi`、無 `debug*` unit、無失敗服務，開機 200 秒以上無自行重置；7-r12 後檔案皆屬套件。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/12](../12-自寫機制清查-2026-12-01.md)「寫回套件」；[docs/17](../17-參考原廠補齊硬體-2026-12-02.md)「目前手機上的除錯設定」；[docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第九節；[docs/29](../29-Linux7.4上機測試-2026-12-07.md)「發布前事件量檢查」 |

### ENV-34 `/boot` 每次開機 `mounting unchecked fs`，fsck 欄位無法由套件提供

| 項目 | 內容 |
| --- | --- |
| 症狀 | `EXT4-fs (loop0p1): mounting unchecked fs`，前 12 次開機都有。 |
| 根因 | initramfs 3.12.8 不再掛 /boot，改由 systemd 依 fstab 掛載；pmbootstrap `pmb/install/_install.py` 的 `create_fstab()` 產生的 /boot 一律 `0 0`，從不 fsck，以前某次非正常重置留下的 not clean 永遠保持。 |
| 解法 | 手機上手動 `umount /boot; e2fsck -f -p /dev/loop0p1`，`/etc/fstab` 的 /boot 改 `0 2`（副本在 `rootfs-local/etc/fstab`）。fstab 由 pmbootstrap 安裝時產生，device 套件無法提供，需改 pmbootstrap，未做。 |
| 補丁／套件 | 無（手機本機設定） |
| 上游查證 | pmbootstrap `create_fstab()`；上游是否已修未確認；回饋上游需使用者同意 |
| 驗證 | 重新掛載不再出現警告。 |
| 狀態 | 部分解決（新安裝的映像仍是 `0 0`） |
| 原始紀錄 | [docs/12](../12-自寫機制清查-2026-12-01.md)「寫回套件」；[docs/17](../17-參考原廠補齊硬體-2026-12-02.md)「/boot 每次開機 unchecked」 |

### ENV-35 其他子系統的測試陷阱（索引）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 下列測試方法曾導致錯誤結論，細節在各子系統頁。 |
| 根因 | 見各項。 |
| 解法 | `TIOCL_BLANKSCREEN` 會設 `ignore_poke`，不能用來測熄屏喚醒，改用 `consoleblank` 計時（docs/14）；`/sys/class/graphics/fb0/blank` 不會觸發觸控重啟，驗證觸控要用 `xset dpms force off/on`（docs/29）；Wi-Fi 換鑰問題測 20 分鐘沒重現是因為沒經過 AP 每小時 `:05:20` UTC 換鑰時刻（docs/14）；主線 MT6359 `AIF Out Mux`=Sgen 沒有 DAPM 路由，codec sine 產生器根本沒開（docs/17）；用「重載震動模組」測輸入熱插拔無效，改重啟 keyd（docs/26）；kmscube／amixer 見 ENV-29、ENV-30。 |
| 補丁／套件 | 無 |
| 上游查證 | 無 |
| 驗證 | 見各頁 |
| 狀態 | 已解決（作業知識） |
| 原始紀錄 | [docs/14](../14-已知問題第二輪-2026-12-01.md)；[docs/17](../17-參考原廠補齊硬體-2026-12-02.md)「耳機實聽」；[docs/26](../26-Z01R修正比對-2026-12-06.md) 第三節；[docs/29](../29-Linux7.4上機測試-2026-12-07.md)「觸控中斷順序修正」 |

### ENV-36 硬體參考來源的選擇

| 項目 | 內容 |
| --- | --- |
| 症狀 | 補齊硬體（感測器、音效、充電等）時需要參考實作。 |
| 根因 | 調查後發現 LineageOS 非官方版、crDroid、Pixel Experience、Ubuntu Touch 的 begonia 都使用 Android 4.14 kernel（TTTT555、AgentFabulous 等人的樹），全部衍生自小米原廠 MiCode 原始碼，沒有原廠以外的新驅動。 |
| 解法 | 實際參考來源定為原廠 kernel（MiCode `begonia-r-oss`）與其 DTS，依 AGENTS.md 第 11 條只當硬體行為的參考；驅動優先用上游框架。另參考 mt6785-mainline。 |
| 補丁／套件 | 不適用（設計決定）。 |
| 上游查證 | LineageOS 系、Ubuntu Touch、mt6785-mainline、MiCode `begonia-r-oss`。 |
| 驗證 | 不適用。 |
| 狀態 | ✅ 已決定 |
| 原始紀錄 | [docs/17](../17-參考原廠補齊硬體-2026-12-02.md) 開頭 |

## 試過但不採用的做法

| 做法 | 結果 | 為什麼放棄 |
| --- | --- | --- |
| `fastboot boot` 測試新 kernel | `Booting FAILED (usb_read failed …)` | LK 不支援（ENV-20） |
| 官方 kernel＋本分支 initramfs 對照映像 | 黑屏 | kernel 與模組不同 build（ENV-14） |
| 進 fastboot：TOPRGU `NONRST_REG2`（0x10007024）低 4 位元設 3 | LK 不理會，照常開回 Nura；原值 `0x40002000` 已寫回 | begonia 的 LK 看 `RTC_PDN1`，不看這個暫存器（[docs/04](../04-從Linux重開進fastboot調查-2026-11-30.md)） |
| 進 fastboot：使用者空間經 `/dev/mem` 操作 pwrap WACS 直接寫 PMIC | 未實作 | 會和 kernel 的 pwrap 存取互相干擾，寫錯 PMIC 暫存器有風險（[docs/04](../04-從Linux重開進fastboot調查-2026-11-30.md)） |
| `mode-recovery`（`RTC_PDN1` bit 4–5） | 未加入 | 原廠註解這兩位元同時涉及 recovery 與恢復原廠設定，未確認前不寫，避免誤觸發清除資料 |
| 改 kernel 載入位址＋`nokaslr`（7.3.7-r14、r15） | 開不了機 | ENV-22 |
| kexec 做開機比較測試 | `systemctl kexec` 退回完整重開，`kexec -e` 卡死 | MT6785 ATF 在 CPU_OFF 後要呼叫 SIP 0x212，否則 CPU_ON／kexec 卡住（kalpak `5d2bef3488`）；已移除手機上的 kexec 服務、腳本與 `/var/lib/kexec-cmp`（[docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第四、五節） |
| 依賴 console-ramoops 抓重置前 log | 讀到很久以前的舊 log | LK expdb 還原（ENV-26） |
| 自寫早期開看門狗的除錯補丁 | 沒有效果，已移除 | LK 交棒時看門狗是關的；無效的確切原因文件未詳述（[docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第六節） |
| 在 VM 用 Ubuntu clang 跑 `olddefconfig` 正規化 config | 改到編譯器相關選項 | ENV-12 |

## 未解決與待確認

- `systemctl reboot bootloader`（不帶 `--reboot-argument`）為什麼不行：未確認。
- `pmbootstrap config ssh_keys false` 無效是否為 pmbootstrap 預期行為：未確認。
- `/boot` 的 fstab fsck 欄位（`0 0`）要改 pmbootstrap 才能進預製映像；是否回饋上游待使用者決定。
- journal 曾累積 729 MB（115 次開機，含舊映像）未清理（[docs/11](../11-已知問題修正-2026-12-01.md)「資源使用觀察」）；之後是否清過，紀錄缺漏。
- `journalctl --since` 不可靠的原因未確認。
- 7.4→7.3 回退、關機充電卡住的還原程序未實際演練。
- `begonia/kernel` 分支用 `commit-tree` 重建「v7.4-rc5 快照＋begonia commit」的確切指令，RELEASE.md 指向本頁，但開發紀錄（docs/01～29）沒有寫，紀錄缺漏。
- kernel 7.4_rc5-r3 截至 2026-12-08 19:37 仍在 VM 建置中，建置時間與上機結果未記錄。
- 2026-12-08 19:34 曾在 kernel 建置進行中另開 `pmbootstrap chroot`（違反 ENV-05，該指令因套件名錯誤而失敗），有沒有影響建置未確認。

## 接手提示

- 先讀 [BUILD.md](../BUILD.md)（從原始碼建置）、[INSTALL.md](../INSTALL.md)（刷機）、[RELEASE.md](../RELEASE.md)（發布流程），再回來看本頁的陷阱。
- 換 kernel 的標準流程：VM `pmbootstrap checksum` → `kconfig check` → `build` → 備份手機 boot 分割區到 `local/backups/`（記 sha256）→ `scp` apk 到手機 → `sudo apk add --no-network --allow-untrusted` → 告知使用者後重開 → 驗證。開不了機就請使用者進 fastboot 刷回備份，再補裝同版本 kernel apk。
- 不要改 kernel 載入位址；不要在 VM 跑 `olddefconfig` 後直接提交 config；不要只換 Image；cmdline 總長不得超過 512 位元組。
- 同一時間只跑一個 pmbootstrap；長建置用 `systemd-run --user --working-directory=…`（VM 已開 linger），不要用 `pkill -f` 停它。
- 產映像前 `pmbootstrap zap`，並確認本機套件庫沒有比配方新的撤回版本（`~/nura/stale-pkgs-20261208/` 是前例）。
- 偶發問題至少連續重開 10 輪；判斷「新開機」用 `boot_id`；重置調查用網路串流 log＋expdb，不要相信 console-ramoops 與 journal 最後一筆的時間。
- 從 ssh 測試：kmscube 給空 stdin；長時間錄音用 `systemd-run`；`amixer` 讀 jack 要 `iface=CARD`；感測器 D-Bus 介面要在本機工作階段測。
