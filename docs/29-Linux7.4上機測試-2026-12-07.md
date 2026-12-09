# Linux 7.4-rc5 上機測試（2026-12-07，kernel 7.4_rc5-r0）

使用者要求「把新的系統核心推上去測試」：把 docs/27 準備好的 begonia-7.4 打包成套件，裝到手機上做回歸測試。

## 一、套件

- pmaports 分支 `begonia-7.4`（從 `begonia-7.3` 開出），提交 `d18053709d`；repo 匯出
  `pmaports-patches/linux-7.4/0024-linux-postmarketos-mediatek-mt6785-7.4_rc5-test.patch`（接在 linux-7.3/0023 之後）。
- `pkgver=7.4_rc5`、`pkgrel=0`。原始碼改用 torvalds 的 snapshot：
  `git.kernel.org/.../torvalds/linux.git/snapshot/linux-7.4-rc5.tar.gz`，寫法照 pmOS `linux-postmarketos-mainline` 7.4_rc4。
- 補丁：VM `wt-74`（begonia-7.4）的 220 個提交扣掉 vendor import（仍由 conn tarball 提供），
  匯出 0001–0219。0001–0218 檔名與 7.3 完全相同，0219 為 gen4m 的 7.4 修正。
- 安裝檔：`linux-postmarketos-mediatek-mt6785-7.4_rc5-r0.apk`（約 47 MiB，1205 個模組），kernel release `7.4.0-rc5`。

## 二、設定（olddefconfig 後少掉的 19 個選項）

- **binder**：7.4 移除 C binder，只剩 `ANDROID_BINDER_IPC_RUST`。pmaports `kconfigcheck.toml` 對 `>=7.4_rc1` aarch64
  的 waydroid／rust 類別要求 `ANDROID_BINDER_IPC_RUST=y`，pmOS mainline 7.4_rc4 也這樣開。
  因此開 `CONFIG_RUST=y`＋Rust binder，makedepends 加 `clang-libclang rust rust-bindgen rust-src rustfmt`（與 mainline 相同）。
  Rust binder 只提供 binderfs：沒有 `/dev/binder` 節點，掛載 binderfs 後有 binder、hwbinder、vndbinder（Waydroid 本來就用 binderfs）。
- 其他 17 個：KVM／VMA lock／MMU gather 等架構自動選項（7.4 改為無條件或改名）、`GOOGLE_*`（移到 `drivers/firmware/coreboot`，手機不用）、
  `VIDEO_MAX96712`（手機不用）、`RUSTC_SUPPORTS_ARM64`、`CPU_LITTLE_ENDIAN`（改名）。不需處理。
- `ARM64_BTI_KERNEL` 變成關閉：7.4 在 clang ≥ 21 時停用（`depends on !CC_IS_CLANG || CLANG_VERSION < 210000`，LLVM issue 215547），
  Alpine 是 clang 23，上游決定，pmOS mainline 也沒有開。
- 提交的 config 是實際建置後的完整結果（取自套件的 `/boot/config`）。

## 三、建置

- `pmbootstrap build --force`：11:00 開始、19:44 完成（約 8 小時 45 分，CPU 時間 32 小時），記憶體峰值 1.4 GiB、swap 峰值 520 MiB。
  7.4 是全新原始碼，ccache 用不上，所以比 7.3 的小改版慢很多。VM 只有 4 vCPU（UTM 設定 `MemorySize` 2048、`CPUCount` 4）。
- 注意：docs/27 的 `out74` 驗證建置是用 VM 本機的 Ubuntu clang 18，pmbootstrap 套件用的是 Alpine clang 23。

## 四、上機

- 備份：換裝前的 boot 分割區 `local/backups/boot-7.3.7-r21-d19-20261207.img`（sha256 `48418d53…`）。
- `apk add --allow-untrusted` 自動重做 initramfs 並刷 boot，重開一次就進系統（kernel `#1`）。
- 回歸測試（與 7.3.7-r21 開機狀態逐項比對）：

| 項目 | 7.3.7-r21 | 7.4_rc5-r0 |
|---|---|---|
| 開機狀態 | running，無失敗服務 | 相同 |
| 載入模組 | 97 | 97（7.3 載入的 108 個模組名稱 7.4 都有） |
| dmesg 錯誤 | 3（WMT 開機逾時，已知） | 相同 3 行 |
| dmesg 警告 | 22 | 17 |
| Wi-Fi | 已連線 | 已連線，5745 MHz、433 Mbit/s、ping 閘道 0% 遺失 |
| 藍牙 | Powered | hci0 UP RUNNING |
| 背光 | 1503 | 1503 |
| 螢幕／GPU | DSI-1 connected、panfrost | 相同 |
| 感測器（IIO） | 9 個 | 9 個，加速度、光感、距離、磁力有讀值 |
| 音效 | 1 張卡 | UCM HiFi 可用，ALSA 播放與錄音成功 |
| 充電 | — | 91%、Charging，mt6360 online |
| 溫度區 | 19 個 | 19 個 |
| binder | `/dev/binder`（C） | binderfs（Rust） |

- 穩定度：開機後每分鐘 ssh 讀 uptime，28 分鐘連續遞增，沒有自行重開。

### 使用者在場測試（同日 20:00 前後）

| 項目 | 方法 | 結果 |
|---|---|---|
| 觸控 | `evtest` 錄 2 分鐘，使用者點四角、中央、滑動、多指 | 通過：61 次觸碰、最多 5 指（slot 0–4），X 0–1079、Y 75–2310 |
| 喇叭 | PulseAudio，sink 60%，-20 dBFS 1 kHz／500 Hz／2 kHz（docs/19 方式） | 通過：使用者確認三段清楚（兩輪） |
| 耳機 | 插入自動切到 Headphones 埠，sink 30%，三段音＋左右聲道 | 通過：左右正確；拔出後自動切回 Speaker |
| 熄屏／亮屏 | 電源鍵短按 ×3 | 通過：畫面正常，無 kernel 訊息，亮度維持 1503 |
| s2idle | `rtcwake -m freeze -s 15` ×3 | 3/3 成功、`suspend_stats` fail 0；約 1.2 s 被 Wi-Fi 喚醒，與 7.3 相同（docs/14） |
| Xfce 自動旋轉 | 登入 Xfce，四個方向＋點擊 | 通過：畫面跟轉、觸控對齊 |
| USB OTG | Sony 隨身碟、Genesys 讀卡機 | 通過：唯讀掛載讀檔，38／30 MB/s |
| SD 卡槽 | 內部卡托插 32 GB SDHC | 通過：卡偵測中斷 2 次，UHS-I SDR104（1.8 V、192 MHz），直讀 80 MB/s（7.3：77.6） |
| 關機 | 拔掉所有線，`systemctl poweroff` | 通過：正常收尾後斷電，使用者確認全黑，長按電源鍵開回 7.4 |
| 開錯槽 | SD 卡留在卡托開機 | 通過：根目錄仍是 UFS `sdc46` 上的 loop0p2。SD 卡為 Android 合併儲存（android_meta／android_expand），沒有 pmOS UUID |

| USB-C 擴充座 | VIA Labs hub＋讀卡機＋RTL8153 網卡＋Logitech 滑鼠＋Sony 隨身碟 | 通過：經擴充座充電；eth0 自動連線（100 Mbps）、ping 閘道 0% 遺失；兩個儲存裝置各約 34 MB/s；滑鼠移動、左右中鍵與滾輪都有事件（補測） |

- 帶卡拔卡托時 `mtk-msdc … msdc_track_cmd_data: cmd=13 … host->error=0x00000002` 出現 4 次：卡托開關觸發後，
  核心用 CMD13 確認卡片是否還在（`_mmc_detect_card_removed`），逾時即判定移除（`mmc0: card aaaa removed`）。
  卡片沒有掛載過。上游 v7.4-rc5 與 ulfh/mmc `next`（2026-11-30）的 `msdc_track_cmd_data()` 都同樣以 `dev_warn` 記錄，
  7.3 也相同；lore 無法自動查詢，是否有人提過補丁尚未確認。**使用者決定維持上游行為，不擴充 0190。**
- Wi-Fi 延遲：後段 ping 平均約 40～50 ms、最高約 110 ms，是 Wi-Fi 省電（power_save on，DTIM 緩衝）造成：
  同一時間 `iw dev wlan0 set power_save off` 後 30 次平均 1.9 ms、最高 3.3 ms，測完已恢復 on。不是 7.4 退化。

### Wi-Fi 長時間與換鑰（2026-12-07 20:44～12-08 05:44 台灣時間，未重開，`local/logs/rekey74/`）

- 方法同 docs/14 的 rekey73：Mac 每約 23 秒送廣播 ping、`ff02::1` ping6、單播 ping（加記 RTT），共 1434 輪；
  有線網卡（擴充座 eth0）先以 `nmcli dev disconnect` 斷開，確保回覆走 Wi-Fi；每約 8 分鐘 ssh 一次。
- wpa_supplicant 記錄換鑰 9 次（13:05:27～21:05:27 UTC，每小時一次），之後 22:05、23:05 也正常；全程沒有斷線
  （NetworkManager 只有開機那次 activated），`Drop BC replay` 0 筆，ssh 0 次失敗，uptime 連續。
- 單播 0 次失敗；廣播 4 次、`ff02::1` 4 次單輪沒回應（16:28～20:49 UTC 間零星），都不在換鑰附近、下一輪即恢復，
  與 7.3（`ff02::1` 7 次）相同性質，判斷為省電模式下群播緩衝的偶發漏包。
- 單播 RTT：中位數 17 ms、p90 47 ms、p99 75 ms、最高 98 ms（省電模式，見上）。
- kernel 錯誤由 3 增為 5：`wmt_dev_rx_timeout: gRxCount != 0 (1), reset it!` 兩次（開機後約 2.2 h、8.1 h），
  docs/15 已列為既有訊息（7.1 時期就有），不是 7.4 新問題。
  機制：`wmt_dev_rx_event_cb()` 每收到一次 RX 通知加 1，`wmt_dev_rx_timeout()` 取資料後減 1；一次等待收到兩次通知就印這行並歸零，
  資料另外讀取，前後 Wi-Fi／藍牙無異常。每小時的 `WMT_OPID_UTC_TIME_SYNC fail` 警告亦為舊訊息。
  **使用者決定兩者維持現狀，不降級。**
- 結論：7.4 的 Wi-Fi 長時間連線與換鑰正常。
### 連續重開＋閒置 10 輪（2026-12-08 08:01～08:32 台灣時間，`local/logs/stab74/`）

- 方法同 docs/18「套件版閒置測試」：每輪從 ssh 重開，以 boot_id 確認新開機後只用 ping 監看 150 秒（連續 20 秒不通判定重置），
  再 ssh 讀 uptime、開機次數、dmesg warn／err、vblank 逾時、pstore、timesyncd 校時、系統狀態與 Wi-Fi。
  NTP 校時照常開著（docs/18 的觸發條件）。擴充座 eth0 會自動連線，網路回覆可能走有線，不影響本測試。
- 結果：**10/10 通過**。每輪 uptime 163～181 秒連續、每輪開機次數只加 1、沒有 ping 中斷、
  vblank 逾時 0、pstore 0、每輪 timesyncd 都有校時、`running`、Wi-Fi 已連線。
- dmesg warn＋err：20 行 7 輪、22～23 行 2 輪，err 3 行（WMT 開機逾時，已知）；7.3.7-r21 開機為 25 行。
  - 第 4 輪多出的是 WMT wakelock 計數（warn）。
  - 第 5 輪一次 STP-PSM `psm_core.c, 228, (!RB_EMPTY(pOpQ))`／`RB_GET fail`／`Get op from activeQ fail, maybe disable/enable psm`
    （開機約 10 秒）：PSM 執行緒被喚醒時 active 佇列已空，取不到工作就回到迴圈等待，不做其他處理；
    開機時 WMT 反覆開關 PSM，屬時序訊息。repo 內先前紀錄沒有出現過，是否 7.3 也會偶發，未確認。10 輪 1 次，之後 Wi-Fi 正常。
- 腳本第一版的開機偵測有錯（第 7 輪誤判 NO_BOOT，手機實際 00:19:11 UTC 正常開機），改用 boot_id 後重跑第 7～10 輪。

- 尚未測：開機畫面交接 100 輪（docs/20）。
- 接著充電器時關機：2026-12-08 起由 device 7-r25 的 initramfs 關機充電處理，使用者在場測試通過（docs/25 第七節）。

### 發布前修正（kernel 7.4_rc5-r4、device 7-r26，2026-12-09）

- 起因：發布前清查留下 4 個問題，使用者要求「先修，驗證過再提交」。
  1. wlan0 MAC 不是 bootmac 設的值：不是驅動問題。pmOS 的 NetworkManager 設定 `wifi.cloned-mac-address=stable`，每個連線用固定的隨機 MAC（[CONNECTIVITY.md](porting/CONNECTIVITY.md) WIFI-16），只更正文件。
  2. WMT `UTC_TIME_SYNC` 每次失敗：opId 30 只在沒有 Kconfig 項目的 `CONFIG_MTK_CONNSYS_DEDICATED_LOG_PATH` 下實作，必定失敗 → 0223 不送出（WIFI-20）。
  3. UFS `crypto enable failed`：MT6785 ATF 用舊 SMC 0x82000270，上游用 0x82000276 → 0224 不宣告 inline crypto（STOR-03）。
  4. 聽筒從沒測過：UCM 沒有聽筒裝置 → device r26 加 `Earpiece`（AUD-20）。
- 建置：VM `~/nura/eval/wt-74`（`begonia-7.4` kernel 樹）提交 4953e49993、c6a7c83bb2；pmaports `begonia-release` fa64f16265（kernel r4）、61da886a4a（device r26），也 cherry-pick 到 `begonia-7.4`（3feca9d216、a69686bbfc）；repo `pmaports-patches/linux-7.4/0028-…`、`0029-…`。
- 換裝前 boot 備份：`local/backups/boot-k74r2-d25-pre-r4-20261209.img`（sha256 `0f7e3074…`，與手機分割區一致）。
- 實機 r4／r26（`apk add` 後 boot-deploy 寫入 boot，`systemctl reboot`）：
  - 開機正常，Wi-Fi 自動連線，SSH 可連。
  - err 等級 0 行（r2 開機固定 3 行 `opId(30)`）；warn＋err 17 行（r2 為 20 行）。`UTC_TIME_SYNC`、`crypto enable failed` 都沒有出現。
  - UFS `caps: 0x102`，系統碟正常。
  - 聽筒在場測試：`alsaucm set _enadev Earpiece`，`speaker-test` 440 Hz 約 9 秒，使用者確認聲音清楚、音量合理；停用後 `RCV Mux` 回 Open。
- 注意：`begonia-7.4` 分支沒有發布分支 r3 的 config 變更（kconfig check 9 項與 `MODULE_SIG`），兩分支的 config 不同；發布以 `begonia-release` 為準。

### v0.1.0 預製映像刷測（2026-12-09）

- 建置：`tools/release/build-images.sh` 第一次實際執行，修了四個問題：
  1. deviceinfo 設定 sparse，`pmbootstrap install` 產出 Android sparse 映像，無法 loop 掛載 → 改 `--no-sparse`、`losetup -b 4096`，最後 `img2simg`。
  2. 第二次安裝（tianma）時 `mkfs.ext4 /dev/installp2` 失敗（上一次的 loop 還掛著）→ 每次安裝前 `pmbootstrap shutdown`。
  3. vbmeta：套件名是 `android-tools-avbtool`（pmaports.cfg 的 `supported_fastboot_depends`），不是 `avbtool`。
  4. **首次開機根檔案系統沒有擴展**（見下）。
- 另外發現本機套件庫還有已撤回的 buffybox 3.6.0-r3 子套件（`f0rmz`、`unl0kr`、`unl0kr-agent`、`unl0kr-agent-systemd`），比配方 r2 新，移到 `~/nura/stale-pkgs-20261208/` 後 `pmbootstrap index`。
- 刷測前備份：`local/backups/boot-k74r4-d26-pre-v010-20261209.img`（sha256 `0fd453cf…`）、`local/backups/vbmeta-pre-v010-20261209.img`（`2e6cbeb1…`，與 `vbmeta-disabled.img` 內容相同）。
- 第一次刷測：開機、登入（`user`／`00000000`）、服務都正常，但 `df -h /` 只有 2.7G（分割區已擴到 51.8G）。開機紀錄：`pmOS_root: clean` 後 `resize2fs` 回 `Please run 'e2fsck -f /dev/loop0p2' first.`。
  - 根因：建映像時腳本掛載 rootfs 寫入 `@begonia` 設定，last mount time 晚於 last check time；initramfs 的 `check_filesystem` 只跑 `e2fsck -p`（clean 就跳過），`resize_root_filesystem` 的 `resize2fs` 不加 `-f`，於是拒絕擴展。開機、登入看起來都正常，不檢查 `df` 不會發現（使用者在 ZenFone 5Z 也遇過同樣問題）。
  - 修正：卸載後 `e2fsck -fy`，再 `debugfs -w -R "ssv mtime 0"` 清除 last mount time（手機 RTC 常落後，避免開機時完整檢查把 last check 寫成較舊的時間）。
  - VM 模擬（取出 p2、放大成 20G、跑 `e2fsck -p`／`-fp` 再 `resize2fs`）：舊映像重現失敗；新做法在正常時鐘、落後 7 天、超前 400 天、強制完整檢查加時鐘落後都能擴展。
- 第二次刷測（最終映像）：`product: begonia`；照 README 刷 vbmeta／boot／userdata；首次開機 `df -h /` 為 50.2G（userdata 52.3G）；`running`、沒有失敗服務；kernel err 0 行、warn＋err 22 行；映像內沒有任何 SSH 金鑰（使用者以密碼登入後用 `ssh-copy-id` 加入）；`nmcli device wifi connect` 連上 Wi-Fi，外網正常，官方套件庫 `apk update` 正常。

## 五、回到 7.3 的方法

- 手機上：`apk add --allow-untrusted linux-postmarketos-mediatek-mt6785-7.3.7-r21.apk`（VM `~/.local/var/pmbootstrap/packages/edge/aarch64/`）後重開。
- 開不了機：fastboot 刷 `local/backups/boot-7.3.7-r21-d19-20261207.img`。注意 7.3 的模組已被 7.4 套件取代，刷回 boot 後還要再裝 r21 套件。

### 對照 ZenFone 的「關機不正確導致 USB 插入 udev 風暴」（2026-12-08）

- Z01R 報告（side-session note `dsp-shutdown-report-for-redmi-20261208.md`）的四項都是 Qualcomm 專屬：
  q6v5 remoteproc 的 shutdown-ack、rmtfs `-s` 重複啟動數據機、停 MSS 的風險、PAS／MSS 沒有 `.shutdown`。
  begonia（MT6785）上 `/sys/class/remoteproc` 是空的，沒有 rmtfs、沒有 q6v5／sysmon，**都不適用**。
  MediaTek 這邊對應的是 connsys（WMT，Wi-Fi／藍牙），關機時同樣不另外停止，由 PMIC 斷電；
  10 輪重開與多次關機充電開機後 Wi-Fi／藍牙都正常。
- 上次關機的 journal：卸載 /boot、/tmp、swap，`Syncing filesystems`，順序正常，沒有錯誤。
- 閒置 15 秒只有 1 個 uevent（fuel-gauge 定期 change）。
- 插拔擴充座（device 7-r25，`udevadm monitor -k -u`，紀錄 `/var/log/udevplug.txt`）：
  拔出 279～280 s 共 33 個 kernel uevent，插回 294～299 s 共 58 個，之後就停；udev 處理 92 筆；
  沒有 udev 逾時或 worker 被殺，也沒有 kernel error。**沒有 udev 風暴。**
  使用者做了兩輪，但紀錄期間（約 141～381 s）只有一輪拔插；第二輪是否落在紀錄結束後，未確認。

### 開機時接著擴充座的 USB 錯誤（2026-12-08，使用者決定維持上游）

現象：開機時就接著擴充座，dmesg 多 1～3 行 `xhci-mtk: ERROR: unexpected setup address/context command completion code 0x11`、
`device not accepting address`／`hub failed to enable device`，裝置最後都正常辨識。

依 dmesg 與 `/sys/kernel/debug/usb/tcpm-mt6360-tcpc.5.auto/log` 的時序：
1. 0.66 s：擴充座持續供電，mtu3 依預設角色（DT 沒有 `role-switch-default-mode`，即 host）讓 xhci 開始辨識擴充座。
2. 2.28 s：tcpm 以 sink 接上，依 Type-C 規範先要求 usb-role device；mtu3 切到裝置（`gadget pullup D+`），
   正在辨識的裝置被中斷 → `0x11` 錯誤、整個擴充座斷線。
3. 2.60 s：擴充座仍保留上次開機的 PD 合約（手機為 DFP），沒有送 Source_Capabilities；tcpm 軟重置後收到
   對方也是 UFP 的訊息，`Data role mismatch, initiating error recovery`（tcpm.c，PD 規範行為）→ port reset，擴充座斷電約 1 s。
4. 3.62 s 重新接上、協商；4.61 s 擴充座發起 DR_SWAP，手機轉為 host（`pullup D-`），全部裝置一次辨識成功。

- 與 ZenFone「重開後對方保留舊狀態」類似，但這裡是上游 tcpm 依規範處理，結果只是多幾行訊息；上游 tcpm／tcpci 沒有 shutdown 時重置 port 的處理。
- 可行的修法是 DT 加 `role-switch-default-mode = "peripheral"`，讓 tcpm 決定前不先當 host；但上游 MediaTek DT 只有設 `"host"` 的例子，
  且要驗證無線時 runtime PM、接電腦、OTG。**使用者決定維持上游**，不修改。

### dmesg「DT 沒寫」逐項對照原廠（2026-12-08）

| dmesg 訊息 | 原廠資料 | 處置 |
|---|---|---|
| `ak8975: mounting matrix not found` | stock dtbo、原廠 kernel（AgentFabulous/begonia 78b3211b）都沒有磁力計節點；原廠由 SCP 感測器中樞（`scp1`，有 `akm09918` 驅動與 `invalid direction` 字串）處理方向；vendor 的 `libsensor_custom.so` 只有感測器清單，`sensors.mt6785.so` 無軸向設定 | 實測補上（0220） |
| `mt6359-sound: failed to read dmic-mode` | 原廠 DT 沒有；全部是類比麥克風（DCC） | 照上游 `mt6358.dtsi` 寫 `mediatek,dmic-mode = <0>`（0221），行為不變 |
| `ufshcd-mtk: Failed to get reset control mphy_rst` | 原廠 `ufs-mtk-platform.h`：infracfg_ao 0x140 bit 9；但原廠 `SW_RST_TARGET_ALL` 不含 MPHY，平常不重置它 | 不補：主線驅動有 mphy_rst 時每次主機重置都會重置 MPHY，風險在系統碟 |
| `ufshcd-mtk: find ti,syscon-reset fail` | 原廠無此機制；上游 MediaTek DT 也都沒有 | 不補 |
| `ufshcd_populate_vreg: Unable to find vdd-hba／vccq…` | 原廠註解：MT67xx 只有 VCC（vemc）可控，VCCQ2 為外部 LDO，VCCQ 不用 | 不需要（已接 vcc／vccq2／va09） |
| `mediatek-mipi-tx: can't get nvmem_cell_get` | 原廠 kernel 不讀 efuse，只備份 LK 寫好的阻抗暫存器、斷電後寫回（`ddp_dsi.c` `backup_mipitx_impedance`） | efuse 位置只在 LK；畫面正常，不處理 |
| `VHE-capable CPU without EL2 virtual timer interrupt` | 原廠 `armv8-timer` 也只有 PPI 13／14／11／10 | 原廠同樣沒有 |
| `audio-routing not found: using legacy probe` | 與原廠無關，主線較新的 DT 寫法 | 不處理 |

### 磁力計 mount-matrix 實測（使用者在場，`local/logs/mag20261208/`）

- 方法：`magtest.sh` 讀 `in_magn_*_raw`（約 18 Hz）。先 45 秒全方向轉動做硬鐵偏移校正：三軸範圍 660～675 LSB（×0.15 µT ≈ 半徑 50 µT，
  符合地磁），偏移 (22.5, -53, -1178)。之後靜置 5 秒取平均（以另一支手機的指南針定向）：
  - 螢幕朝上、頂端朝北：chip (20.7, 6.9, -16.1) µT
  - 螢幕朝上、頂端朝東：chip (-5.0, 36.0, -16.6) µT
  - 螢幕朝下、頂端朝北：chip (30.1, 5.7, 16.9) µT
- 推得 device X = -chip Y、device Y = chip X、device Z = chip Z（朝上為負、朝下為正，地磁向下），
  `mount-matrix = "0","-1","0", "1","0","0", "0","0","1"`（IIO 慣例，列 = 裝置軸；加速度計是反方向旋轉 `0,1,0;-1,0,0`）。
- 先只換 dtb 測試（boot-deploy 取 `/boot/dtbs/mediatek/` 的檔案，`/boot` 根目錄那份會被覆蓋）；驗證頂端朝西：北方在頂端順時針 92°（預期 90°）。
- 仍有約 260 µT 的固定偏移（機內磁鐵），系統沒有自動校正；指南針 app 需自行校正。
- kernel：`begonia-7.4` 3fd651dfc7、b47c765efb（同步 cherry-pick 到 `begonia-7.3` a48229fd5b、a2510448c6）；
  pmaports `begonia-7.4` 78433e6fc7（7.4_rc5-r1，增量建置 32 分鐘），repo `pmaports-patches/linux-7.4/0026-…`。
- 實機 r1：兩行訊息消失，warn＋err 20 行（沒接擴充座），`running`。
- 換裝前 boot 備份：`local/backups/boot-7.4rc5-r0-d25-20261208.img`（sha256 `bac097e1…`）、
  測試 dtb 版 `local/backups/boot-7.4rc5-r0-d25-magtest-20261208.img`（`696d357e…`）。
- 7.3 套件尚未加入這兩個補丁（只在 kernel 樹）。

### 發布前事件量檢查（2026-12-08，kernel 7.4_rc5-r1、device 7-r25）

- 開機後閒置取樣 60 秒（停在 lightdm greeter、螢幕亮）：
  - arch_timer 約 650～850/s（8 核合計）。
  - Function call IPI 約 250～320/s，Timer broadcast 約 145/s，systimer（timer@10017000）約 110/s。
  - wlan0 約 6/s，panfrost 約 6/s，ufshcd 約 2/s，i2c-4（mt6360）約 0.6/s。
  - softirq：RCU 410/s、SCHED 250/s、TIMER 110/s。
  - context switch 約 5,500/s；30 秒內 udev kernel 事件 1 個；wakeup source 只有 MT662x 偏多（4 分鐘 172 次）。
- 大部分負載來自 `/usr/local` 的使用者工具，不屬於 pmaports：
  - `rustdesk-focus-fix` 停在 greeter 時每秒執行 2 次 `loginctl`，加上 `xdotool`，每 10 秒約產生 490 個程序；system bus 每秒約 4 個新連線。
  - RustDesk 本身透過 flatpak 執行（xdg-dbus-proxy、flatpak-session-helper），佔 CPU 約 3%。
  - `nura-console`（ZenFone 專案的面板）每約 6 秒探測一次本機 sshd，3 小時留下 1,747 行 `Connection closed by 127.0.0.1 [preauth]`。
  - ttyd 的 libwebsockets 連線紀錄約每秒 1 行。
- kernel 長時間紀錄（boot -1，3 小時，開機 300 秒後）：只有 WMT 開關 Wi-Fi 和關機訊息，沒有重複錯誤。
- 套件層的小問題：
  - 關機時 NetworkManager 啟動 `nm_dispatcher` 失敗（`unit is invalid`），也無法把 MAC 還原成 permanent（EFAULT）。兩者都只在關機時出現。
  - systemd-resolved 的 DNSSEC／EDNS0 降級訊息，是區網 DNS 環境造成的。
- 待查：觸控（`novatek-nvt-ts-spi`，mt6785-mainline 的 SPI 補丁，不在上游）偶爾連續出現 8 行 `slot N out of range`／`unknown state`。
  - boot -4 共出現 3 次，每次內容相同，都緊接在螢幕切換或關機之後。
  - 用 DPMS 和 fb0 blank 各試 5 次與 3 次都沒有重現。
  - 推測原因：`nvt_ts_start()` 先 `enable_irq()`，之後才放開 reset 並上傳韌體，可能讀到韌體開機期間的資料。需要在場觸控重現。

### 觸控中斷順序修正（kernel 7.4_rc5-r2，2026-12-08）

- 修正：`0222-Input-novatek-nvt-ts-enable-the-interrupt-after-the-.patch`，`nvt_ts_start()` 改成韌體上傳完成（驅動會輪詢開機狀態）後才 `enable_irq()`；上傳失敗的錯誤路徑也不再需要 `disable_irq()`。
- 上游搜尋：
  - Linux v7.4-rc5 `novatek-nvt-ts.c`：只有 I2C、韌體在 flash，沒有上傳步驟。
  - mt6785-mainline（kalpak main）：SPI 與韌體上傳支援來自這裡，中斷順序相同，沒有更新的修正。
  - 原廠 nt36xxx：resume 時韌體起來後才開中斷。
- 建置：pmaports `begonia-7.4` 3870ec1a27，repo `pmaports-patches/linux-7.4/0027-…`。核心 commit 也 cherry-pick 到 VM 的 `wt-73`。
- 換裝前 boot 備份：`local/backups/boot-7.4rc5-r1-d25-20261208.img`（sha256 `c1d1abd9…`，與手機分割區一致）。
- 實機 r2：
  - 開機 `running`，warn＋err 20 行，與 r1 相同。
  - 觸控 `spi1.0` 正常註冊。
  - DPMS（`xset dpms force off/on`）關開 5 次：每次 SPI 中斷 +73，表示觸控韌體有重新上傳；沒有出現 `slot N` 警告。
- 注意：`/sys/class/graphics/fb0/blank` 關開不會觸發觸控重新啟動（SPI 中斷數不變）。前面 r1 用 fb0 blank 做的 3 次重現測試其實沒有測到這條路徑。
- 在場測試（使用者持續觸控，lightdm greeter）：
  - 螢幕常亮 30 秒：觸控中斷 0→1,708，觸控正常。
  - DPMS 關開 12 輪（暗 3 秒、亮 8 秒，關開期間持續觸控）：每輪觸控中斷增加 180～1,100，韌體都有重新上傳，`slot N` 警告 0 次。
  - 測後 warn＋err 由 20 增為 23，新增的是 WMT 的 `UTC_TIME_SYNC fail`（Wi-Fi 晶片校時），與觸控無關。
- 結論：r2 觸控正常，關開螢幕時不再出現警告。這組警告原本就是偶發，日常使用時繼續觀察。
