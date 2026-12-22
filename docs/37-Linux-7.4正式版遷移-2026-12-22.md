# Linux 7.4 正式版遷移（2026-12-22）

Linux 7.4 於 2026-12-20 發布（kernel.org 列為 latest_stable；同期 stable 7.3.10、longterm 6.18.70）。
begonia 原本就跑 7.4-rc5，這次把所有補丁 rebase 到 v7.4 正式版，打包成
`linux-postmarketos-mediatek-mt6785` **7.4-r1**，並合併官方 pmaports 的最新提交。

pmaports 提交（`begonia-charge` 分支，未推送）：

| 提交 | 內容 | repo 補丁 |
|---|---|---|
| `a714dfd80d` | kernel 7.4_rc5-r18：Wi-Fi NVRAM、WPA3-SAE（docs/36） | `pmaports-patches/linux-7.4/0059` |
| `453f78a387` | device 7-r40：開機送 Wi-Fi NVRAM（docs/36） | `0060` |
| `19eaccc399` | kernel 7.4-r0：rebase 到 Linux 7.4 | `0061` |
| `521c93e14c` | 合併官方 pmaports main（103 個提交，無衝突） | —（官方內容，不匯出） |
| `614666b012` | kernel 7.4-r1：開 `CONFIG_NFT_REDIR=m`（官方 kconfigcheck 新規定） | `0062` |

## 7.4 的改進與我們的關係

- **merge window 的新功能早已在手機上**：rc5 就包含全部合併窗口內容（C 版 binder 移除、只剩 Rust binder；
  io_uring DMA-BUF；sched_ext；panfrost Mali-G68；mt76 更新）。7.4 沒有新增 MT6785 支援。
- **rc5 → 正式版之間的修正**這次才進來，和 begonia 有關的：
  - drm/mediatek：DSI（訊號中斷 IRQ 等待、tx_len 回傳值、長封包讀取、LPM 面板的 HS clock）、ovl coverage blending、mtk_crtc 路由。
  - pmdomain mediatek probe、i2c-mt65xx DMA reset、mtk_wdt。
  - power_supply core use-after-free、ufs-mediatek va09、xhci、videobuf2 dma-buf、panfrost perfcnt。
  - rust_binder 約 10 個修正；mac80211／cfg80211、藍牙（RFCOMM／L2CAP／SMP／btmtk）多項修正；cpuidle-psci、cdc_ncm。
- **兩個自有補丁被上游收入而拿掉**：
  - 7.4 系列 0232「rust: bindgen: Preserve sched_statistics alignment」= 上游 `db75368a8696`（KMIG 的 Waydroid binder 修正）。
  - mt6360_charger CHG_CTRL6 輸入電壓限制 = 上游 `0f281bc667f`。

## 做法

1. kernel 樹 `~/nura/eval/wt-venc`（VM）：備份分支 `begonia-7.4-charge-rc5-backup`，
   `git rebase --onto v7.4 v7.4-rc5` 建 `begonia-7.4.0`：257 個提交、0 衝突、2 個因上游已收入自動略過。
   - 注意：vhost 合併 `95c201c4d3b` 帶進 5 萬多個舊歷史提交，列 rc5→v7.4 提交時用 `^95c201c4d3b^2` 排除；實際差異 1356 個檔案。
2. 從 `begonia-7.4.0` 匯出 256 個 format-patch（重新編號 0001～0256；VENDOR IMPORT 提交照舊不匯出，由 conn vendor tarball 提供）。
3. APKBUILD：`pkgver=7.4`、`pkgrel=0`；tarball 確認為 7.4（`SUBLEVEL = 0`、無 EXTRAVERSION、「Baby Opossum Posse」）。
4. config：7.4 正式版相對 rc5 只多 `CC_OPT_WNO_UNSEQUENCED_VOLATILE`（編譯器旗標偵測），不需改。
5. 合併官方 pmaports 後 `kconfig check` 失敗：官方 `0881c543a8 kconfigcheck: add NFT_REDIR` 要求
   `CONFIG_NFT_REDIR=m`。照 linux-postmarketos-mainline 開成模組（相依 NF_NAT／NFT_NAT／NF_NAT_REDIRECT 原本已開），升 r1。

上游來源檢查：kernel.org 7.4 發布、torvalds v7.4-rc5..v7.4（排除舊歷史後逐一比對我們的補丁）、
pmaports origin/main 的 kconfigcheck.toml 與 mainline config。沒有新增自寫機制。

## 建置

- 7.4-r0 冷建置約 6 小時 44 分（23:22 → 06:06）。原因：pmbootstrap 原始碼目錄名由 `linux-7.4-rc5` 變成 `linux-7.4`，
  ccache 預設 `hash_dir` 把目錄算進雜湊，快取全部失效。已在 VM 的 ccache.conf 加 `hash_dir = false`
  （見 [BUILD-ENV](porting/BUILD-ENV.md) ENV-11 補充），下次換版本就不會整個重編。
- 7.4-r0 與 device 7-r40：`KERNEL_EXIT=0`、`DEVICE_EXIT=0`；`kconfig check` 通過。
- 7.4-r1：06:12 → 08:00（約 1 小時 48 分，快取部分命中），`KERNEL_EXIT=0`，`kconfig check` 通過。

## 上機前備份（`local/backups/`）

- `calib-20261221/`：nvram、nvdata、nvcfg、persist、proinfo、protect1、protect2、seccfg，sha256 與手機一致。
- `boot-7.4rc5-r18-d38-pre-740-20261221.img`（r18＋device r38 的 boot，sha256 `c8373da8…5a92`）。
- `phone-config-pre-740-20261221.tar`：/etc、/usr/local、~/.config、~/.ssh、NetworkManager、bluetooth。

## 實機驗證：7.4-r0 ＋ device 7-r40

裝法：scp 套件後 `sudo apk add --no-network --allow-untrusted`，kernel 套件自動刷 boot；重開。

| 項目 | r18 基準（7.4-rc5） | 7.4-r0 |
|---|---|---|
| `uname -r` | 7.4.0-rc5 | 7.4.0 |
| 開機、systemd | running，0 個失敗 unit | 相同 |
| dmesg err | 0 | 0 |
| dmesg warn | 4 條（韌體 misaligned image、EL2 timer、KASLR 無 seed、BT ext features page 2） | 相同 4 條 |
| 模組 | 121 | 120（見下方 typec_displayport） |
| Wi-Fi | 5 GHz，WPA3 連上 | 相同，433 Mbit/s，ping 0% 掉包 |
| 藍牙 | Powered，掃到 9 台 | Powered，掃到 5 台（周遭裝置數不同） |
| 螢幕、背光、觸控、console 登入 | 正常 | 正常（觸控與 console 登入由使用者確認） |
| IIO 感測器 9 個 | 正常 | 正常（編號順序不同） |
| 硬體解碼 h264／hevc／vp9 | MD5 與軟解相同 | 相同 MD5 |
| 硬體編碼 h264／hevc 120 幀 | 成功 | 成功 |
| 錄音 2 秒 | 384044 bytes | 相同 |
| s2idle 15 秒 ×3 | 喚醒後 Wi-Fi、ping 正常 | 相同 |
| rootfs | 44% 使用 | 45%，未見擴展問題 |

`typec_displayport` 沒載入：手機接在 Mac 的 USB-A（A 轉 C 線），partner 不支援 PD、沒有 alt mode，
DT 也沒宣告 DP alt mode，這種連接本來就不會載入。r18 基準那次有載入的原因未確認（日誌只保留當次開機）；
不影響功能，不視為 7.4 退步。

結果紀錄：`local/logs/k740/snap-740r0.txt`、`func-740r0.txt`（對照 `snap-r18-fresh.txt`、`func-r18.txt`）。

## r1 ＋ 官方套件升級（2026-12-22 08:00 起）

- 裝 7.4-r1（自動刷 boot），接著 `sudo apk upgrade` 官方套件 100 個：systemd 263_rc2 → 263、postmarketos-base 96 → 97、
  boot-deploy 0.25.0-r1 → r3、apk-tools 3.0.14、busybox、samba 4.25.4、libinput 1.33、xwayland 26.1 等。
  自建的 mesa 999926.3.2、libva-v4l2_request、kernel、device 不在升級清單內，維持原樣。
- 升級後 boot 分割區與 `/boot/boot.img` 的 sha256 一致。
- samba 留下 `/etc/samba/smb.conf.apk-new`（上游預設範本），使用者的 `smb.conf` 沒變；不要拿範本覆蓋。
- 功能回歸（`func-741.txt`）：硬解三種 MD5 與 r18 相同；h264／hevc 編碼各 120 幀；錄音 384044 bytes；
  s2idle ×3 Wi-Fi、ping 正常；藍牙掃到 7 台。快照（`snap-741.txt`）和 r0 只差版本字串、溫度、電量、IIO 編號順序。
- 重開 20 輪（`reboot10-741.txt`、`reboot10b-741.txt`，腳本 `reboot-loop.sh`）：20 輪都開到 7.4.0、
  systemd running、0 個失敗 unit、Wi-Fi 連上、藍牙 Powered、DSI connected；`systemd-analyze` 10.0～10.7 秒。
  - 第一批第 2、9 輪各多 1 條 dmesg err（第 9 輪另多 1 條 warn），當時只記數目沒記原文，journal 不跨開機保存，內容已無法查。
    第二批改記原文，10 輪 0 條 err、只有固定 4 條 warn，沒有重現。列為待觀察。
  - 第二批第 1 輪從下 reboot 到 ssh 回來共 226 秒（其餘約 55 秒），但該次開機本身 10.55 秒；
    多出的時間在關機或 ssh 重試，原因未確認（前一次開機剛跑完功能回歸）。

維護者測試（2026-12-22，r1＋官方套件升級後）：透過 TailRemote 遠端看影片播放、聽聲音都正常（聲音走 tr-audio-bridge 的虛擬喇叭，不是手機實體喇叭）。
電源鍵關／開螢幕正常。
實體喇叭（tfa9874）以麥克風回錄驗證：`paplay -d alsa_output.platform-sound.HiFi__Speaker__sink` 播 4 秒 1 kHz 正弦波
（-6 dB，喇叭音量 90%），同時 `parecord` 錄 `HiFi__Mic1__source`（63%）。每 0.5 秒分析：播放前後 RMS 約 2、1 kHz 成分 0；
播放的 4 秒內 RMS 約 468、1 kHz 振幅約 660（RMS×√2，幾乎全是測試音），時間長度吻合。喇叭→麥克風路徑正常。
注意：預設輸出是 TailRemote 的 `remote` 虛擬喇叭，要指定 Speaker sink 才會從手機喇叭出聲。
USB 插拔（維護者操作，手機上 `plugwatch` 暫時單元每秒記錄 typec 角色、power_supply 與 dmesg）：

| 時間（UTC） | 動作 | 結果 |
|---|---|---|
| 01:23:05 | 拔 Mac | partner 消失，mt6360-chg 0／Discharging |
| 01:23:15 | 接帶供電的 hub（LAN＋滑鼠） | 角色換成 host＋sink，充電中；hub、`cdc_ether` 網卡、之後插的 Logitech 滑鼠都列舉成功 |
| 01:24:18～20 | 拔 hub | 斷開時短暫重新列舉一次（拔線過程接觸不穩），之後全部移除，回到 Discharging |
| 01:24:31～39 | 拔掉 hub 後只接 OTG＋隨身碟（測 OTG 供電） | 角色換成 host＋source（手機供電），Sony 32 GB 隨身碟（054c:06b1）列舉為 sdd，vfat |
| 01:28:24 | 拔隨身碟 | partner 消失 |
| 01:28:29～39 | 接非 PD 的牆插充電器，再拔掉 | 角色回到 device＋sink，mt6360-chg 1／Charging；拔掉後回 Discharging |
| 01:28:46 | 接回 Mac | PD 協商 5 V／2 A，充電中；mt6360 判定 SDP，`usb0` 起來，ping Mac（172.16.42.2）約 0.9 ms |

隨身碟讀寫：掛載後在新目錄寫入 256 MB 隨機檔，`sync` 後卸載、清快取、重新掛載讀回，sha256 相同
（寫 16.0 MB/s、讀 36.6 MB/s）；測試目錄已刪除，原有檔案未動，dmesg 沒有 I/O 錯誤或 reset。
手動 `mount` 時中文檔名顯示成「?」：`CONFIG_FAT_DEFAULT_IOCHARSET="iso8859-1"`、`FAT_DEFAULT_UTF8` 未開，
和 pmOS 的 linux-postmarketos-mainline／lts 相同；加 `-o utf8` 就正常，桌面的 udisks 自動掛載本來就帶 utf8。維持上游設定不改。

完整紀錄：`local/logs/k740/plug-741.log`。

9 V PD（01:31:51，重接帶 PD 充電的 OTG hub）：hub 提供 5／9／12／15／20 V，手機以 host＋sink 角色協商到 **9 V 2 A**
（sink-pdos 上限，docs/34），同時當 USB host；電池 89%、31 °C、充電電流約 0.35 A（接近充飽）。

耳機孔：插上後 `Headset Jack` 為 on，PipeWire 自動切到 `HiFi (Headphones, Headset)`；從 Headphones sink 播 440 Hz 2.5 秒＋880 Hz 2.5 秒
（音量 40%，測完還原 68%），維護者確認左右兩邊都有聲音、順序正確。

**在場測試全部完成**：影片播放、聲音（TailRemote 與實體喇叭）、電源鍵、hub／OTG／充電器／Mac 插拔、9 V PD、耳機孔都通過。

## 手機清理

- 停用並刪除 `charge-watch-test.service`（9V 充電紀錄用的測試服務；紀錄檔保留在 `~/vdec`）。
- 刪除 `/etc/systemd/system/getty@.service.d/test-issue.conf`：device 7-r39 起的
  `/usr/lib/systemd/system/getty@.service.d/begonia-issue-file.conf` 內容相同。
- 刪除 `~/vdec` 的 device r33 舊套件與 `/var/tmp` 的安裝檔。

## 未解決

- 7.4 是否為 LTS 未確認。
- 開機畫面交接 100 輪（docs/20 方法）在 7.4 系列仍未重跑。
- 第一批重開偶發的 dmesg err 原文未取得（見 r1 段）；若要追，可開持久 journal 後再跑。
- 所有補丁仍未送上游。
