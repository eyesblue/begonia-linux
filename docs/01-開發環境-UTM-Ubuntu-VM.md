# 開發環境：UTM Ubuntu VM（2026-11-30）

所有建置與分析都在專用 Ubuntu VM 內進行；macOS 只負責 UTM、Git、adb、fastboot。

## VM

| 項目 | 值 |
|---|---|
| UTM 名稱 | `RedmiNote8Pro-Nura`（UUID `3E7C8A51-BF74-48A6-BB90-BF4728080AA0`） |
| VM 檔案位置 | `/Volumes/Internal-Storage/UTM/RedmiNote8Pro-Nura.utm`（UTM 以參照方式匯入，不在系統碟） |
| 系統 | Ubuntu 24.04.5 LTS arm64（官方 cloud image，cloud-init NoCloud 自動安裝） |
| 規格 | 4 vCPU、2 GiB RAM（UTM `MemorySize` 2048；2026-12-07 加 /swapfile，swap 共 8 GiB）、120 GiB qcow2（動態配置）、無圖形顯示、序列埠 ptty |
| 網路 | UTM Shared，主機名稱 `redmi-nura`，DHCP（2026-11-30 取得 `192.168.64.4`） |
| 登入 | `ssh dev@192.168.64.4`，僅允許 `~/.ssh/id_ed25519` 金鑰；`dev` 免密碼 sudo |

原始映像與校驗檔保留在 `/Volumes/Internal-Storage/UTM/downloads/ubuntu-noble/`
（`noble-server-cloudimg-arm64.img`，SHA256 `50e24e1f…c50348e`，與官方 SHA256SUMS 相符）。

cloud-init 設定碟（`Data/814FF74D-….iso`，標籤 `cidata`）必須以 **VirtIO** 介面掛載；
以 USB 光碟掛載時 Ubuntu 開機偵測不到，cloud-init 不會執行、網路也不會設定。

UTM 會把設定快取在記憶體中，直接改 `config.plist` 不會生效；要改設定請用 UTM 介面，
或用 AppleScript／JXA 的 `updateConfiguration`。不要為了改設定而結束 UTM，
因為 Zenfone5Z 的 VM 也在同一個 UTM 裡執行。

## VM 內的 Nura 建置環境

| 項目 | 值 |
|---|---|
| pmbootstrap | `~/nura/pmbootstrap`，tag `3.12.1`（`7d23010a125c`），裝在 `~/nura/venv`，指令在 `~/.local/bin/pmbootstrap` |
| pmaports | `~/nura/pmaports`，Nura `main`，下載時為 `499ee5fd9c3a`（2026-11-30） |
| 設定檔 | `~/.config/pmbootstrap_v3.cfg`：device `xiaomi-begonia`、ui `console`、jobs 4 |
| 工作目錄 | `~/.local/var/pmbootstrap` |

pmbootstrap 會檢查 pmaports 的 remote URL 是否為
`https://gitlab.postmarketos.org/postmarketOS/pmaports.git`，所以 origin 設成這個網址
（伺服器會 308 轉址到 `gitlab.nura.eco`）。

驗證：`pmbootstrap build device-xiaomi-begonia` 成功讀取套件索引，回報二進位套件已是最新版。
kernel 尚未在本機建置。
