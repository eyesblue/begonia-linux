# 開機、重置與關機

[回移植文件索引](README.md)

本頁涵蓋 begonia 從 LK（bootloader）交棒到 kernel、開機畫面交接、自行重置／看門狗、當機紀錄（pstore）、
關機與關機充電（KPOC）、重開進 fastboot。顯示驅動本身（面板、背光、DPMS、GPU）見 [DISPLAY.md](DISPLAY.md)。

補丁編號說明：本頁的「0NNN」若未特別註明，指 7.3／7.4 系列的編號（兩者相同，7.4 套件含 0001～0222）。
7.1 系列在 7.1-r21 重排過，7.1 編號會寫成「7.1 的 00NN」。對照：7.1 的 0002 → 0117（rtc reboot-mode）、
7.1 的 0017 → 0133（binding）、7.1 的 0018 → 0134（mtk-smi）、7.1 的 0027 → 0142（mtk_wdt DDR reserve）、
7.1 的 0038／0039 → 0153／0154（IOMMU 保留區／lk-splash）、7.1 的 0040／0041 → 0155／0156（vapu／vsram_md 常開）。

## 現況一覽

| 功能 | 狀態 | 相關補丁／套件 | 最後驗證 |
| --- | --- | --- | --- |
| LK 載入 boot.img 開機 | ✅ 可用 | `device-xiaomi-begonia` deviceinfo（header v2、空 dtbo） | 7.4_rc5-r2（2026-12-08） |
| `fastboot boot`（從 RAM 開機） | ❌ 不支援（LK 限制） | — | 2026-11-30 |
| 開機畫面交接（無黑屏、無閃爍） | ✅ 可用 | 0177、0178、`MTK_MMSYS=y`、`DRM_SIMPLEDRM=y` | 7.3.7-r5 100 輪 0 失敗；7.4 只跑 10 輪重開（vblank 逾時 0），100 輪未測 |
| 閒置自行重置 | ✅ 已修 | 0176（移除看門狗 bark 中斷） | 7.4_rc5 10 輪重開＋閒置 0 重置（2026-12-08） |
| systemd 硬體看門狗（30 s） | ✅ 可用 | `90-begonia-watchdog.conf`（device 7-r12） | 7.3.7-r1 實測 30 s 逾時重置 |
| pstore／ramoops | ⚠️ 部分 | `PSTORE_RAM=y`、`PSTORE_CONSOLE=y`、0142 | panic／看門狗重置保留（7.1-r25、7.3）；一般重開不保留（設計） |
| oops 後自動重開 | ✅ 可用 | `90-begonia-recovery.conf`（device 7-r19） | device 7-r19 |
| 真正關機（清 PWRHOLD） | ✅ 可用 | 0215、0216、0217 | 7.4_rc5-r0 使用者在場（2026-12-07） |
| 長按電源鍵 4 秒關機 | ✅ 可用 | `device-xiaomi-begonia-buffyboard`（keyd，device 7-r18） | 7.3（device 7-r18） |
| 關機充電（KPOC） | ✅ 可用（自寫） | `initfs-hook.sh`（device 7-r25） | 使用者在場，r20～r25（2026-12-08） |
| 重開進 fastboot | ✅ 可用 | 0117、0133、`/usr/bin/reboot-bootloader` | 7.3 實測約 7 秒；7.4 未單獨記錄 |
| 開機訊息 KASLR／misaligned／EL2 timer | 🚫 不做 | — | 判定為 LK／韌體限制 |
| cluster-off CPU idle | 🚫 不做（會重開循環） | 0199（cluster-off 設 disabled） | 2026-12-06 |
| kexec | ❌ 不支援 | — | 7.3（docs/18） |
| 其他開機訊息（UEFI、RTC alarm、socinfo、bpf-restrict-fs） | 🚫 不修／⚠️ 部分 | 見 BOOT-28 | docs/15、17、23 |

## 硬體與驅動

- **Bootloader**：preloader → LK（MediaTek little kernel）。LK 讀 boot 分割區的 Android boot image（`ANDROID!` 開頭），
  不支援 `fastboot boot`。AVB 要用停用驗證的 vbmeta（`avbtool make_vbmeta_image --flags 2 --padding_size 2048`，
  等同 `pmbootstrap flasher flash_vbmeta`）。
- **boot.img 組成**（device 套件 `deviceinfo`，7-r25）：`deviceinfo_header_version="2"`、`deviceinfo_flash_pagesize="2048"`、
  base `0x40078000`、kernel offset `0x00008000`、ramdisk `0x07c08000`、dtb／tags `0x0bc08000`、second `0xbff88000`；
  `deviceinfo_bootimg_custom_args="--recovery_dtbo /boot/empty.dtbo"`。APKBUILD 註解寫「begonia bootloader needs empty dtbo」，
  在 build() 用 `dtc` 編一個空 DT、`mkdtboimg create` 包成 `empty.dtbo` 裝到 `/boot/`。這是承襲自原本的 Nura 套件，
  LK 為什麼一定要有 dtbo 文件沒有記載（未確認）。兩個 DTB：`mt6785-xiaomi-begonia-csot`、`-tianma`，由
  `device-xiaomi-begonia-kernel-csot`／`-kernel-tianma` 子套件選擇。
- **kernel cmdline**（`kernel-cmdline.conf`）：`bootopt=64S3,32N2,64N2 fbcon=font:TER16x32 consoleblank=300 mem_sleep_default=s2idle`。
  臨時參數可放 `/etc/kernel-cmdline.d/*.conf` 後跑 `mkinitfs`（會自動刷 boot，`deviceinfo_flash_kernel_on_update="true"`）。
  **boot 檔頭 cmdline 欄位上限 512 位元組**（見 BOOT-02）。
- **LK 交給 kernel 的資訊**：`/chosen/atag,boot`（boot_mode／boot_type，KPOC 判斷用）、`/chosen/atag,videolfb`
  （開機畫面 framebuffer 0x7d9b0000、大小 0x2250000）、ramoops 參數（`mem_address=0x4d010000`、`mem_size=0xe0000`）、
  `androidboot.bootreason=lk_crash`（每次都一樣，不可用）。不提供 `kaslr-seed`。
- **看門狗**：TOPRGU（`watchdog@10007000`），主線 `mtk_wdt`（mt6785-mainline 的 0015／0016 加 MT6785 支援，
  本專案 0142 加 DDR reserve）。bark 中斷 GIC_SPI 72 由安全韌體處理，已從 DT 移除（0176）。
- **PMIC**：MT6359。`rtc-mt6397` 管 RTC 與 reboot-mode（`RTC_PDN1` bit 13）；`mt6397-core` 管關機（清 PWRHOLD，PPCCTL0 0xa08 bit0）。
- **除錯資料來源**：`expdb` 分割區（preloader／LK 紀錄，含 RGU `STA`）、ramoops（0x4d010000）、持久 journal。

## 問題與解法

### BOOT-01 LK 不支援 `fastboot boot`、AVB 與只能刷 boot 分割區

| 項目 | 內容 |
| --- | --- |
| 症狀 | `fastboot boot` 映像傳得上去但回報 `Booting FAILED (usb_read failed …)`，手機停在 MIUI 標誌、按鍵無反應。直接 `fastboot flash boot` 後在 Redmi 標誌處重開機。另：用官方 kernel 配本分支 initramfs／rootfs 的對照映像只會黑屏。 |
| 根因 | 這台 LK 不支援從 RAM 開機；AVB 驗證未停用；對照映像的 kernel 與模組不是同一個 build。 |
| 解法 | 長按「電源＋音量下」回 fastboot；所有測試只能 `fastboot flash boot`，刷前一定備份 boot 分割區。刷入停用驗證的 vbmeta（`--flags 2`）。kernel 與模組必須同一次建置，不能拿不同 build 混搭做對照。 |
| 補丁／套件 | 無（操作規則）。 |
| 上游查證 | pmOS wiki begonia 頁（vbmeta 做法）。 |
| 驗證 | 2026-11-30 實測。 |
| 狀態 | 已迴避（LK 限制，無法修） |
| 原始紀錄 | [docs/03](../03-WiFi與OTG最小整合-2026-11-30.md)、[docs/15](../15-dmesg清查-2026-12-01.md)、[docs/16](../16-交接-2026-12-02.md) |

### BOOT-02 boot 映像 cmdline 欄位只有 512 位元組

| 項目 | 內容 |
| --- | --- |
| 症狀 | 加了 8 個 `trace_event` 事件（cmdline 537 位元組）後 initramfs 找不到 root。 |
| 根因 | Android boot image 檔頭的 cmdline 欄位只有 512 位元組，`pmos_root_uuid` 被擠到 LK 不讀的延伸欄位。 |
| 解法 | fastboot 刷回備份 `boot-7.3.7-r3-20261204.img` 復原；縮成 5 個事件（451 位元組）。之後任何 cmdline 增加都要算總長度（r4＋`clk_ignore_unused` 時 469 位元組）。早期 6.16 測試時手動 boot.img 拿掉 `quiet splash`、加 `vconsole.font=ter-v32n`，屬本機偏好，改由套件產生 boot.img 後失效（字型改由 `fbcon=font:TER16x32`，見 DISP-14）。 |
| 補丁／套件 | 無（陷阱紀錄）。 |
| 上游查證 | 無。 |
| 驗證 | 縮短後正常開機。 |
| 狀態 | 已記錄陷阱 |
| 原始紀錄 | [docs/20](../20-開機黑屏-2026-12-03.md) 第六、七節；[docs/03](../03-WiFi與OTG最小整合-2026-11-30.md) |

### BOOT-03 `KASLR disabled due to lack of seed`、`Kernel image misaligned`：改 kernel 載入位址失敗

| 項目 | 內容 |
| --- | --- |
| 症狀 | 開機警告 `KASLR disabled due to lack of seed`、`[Firmware Bug]: Kernel image misaligned at boot`。為了消掉它們做的 r14、r15 都開不了機：r14 重開後 ping 不到，刷回 r13 後 ramoops 有 CPU0 RCU stall、`timer wakeup didn't happen`；r15 同樣開不了機，ramoops 無新紀錄。 |
| 根因 | LK 不提供 `kaslr-seed`；LK 載入 kernel 的位址（base 0x40078000＋0x8000）沒有 2 MB 對齊。r14 改 `deviceinfo_flash_offset_kernel="0x00188000"`（載入到 0x40200000）＋cmdline `nokaslr`＋EL2 timer PPI 12；r15 拿掉 PPI 12 仍開不了機。兩次共同改動是 0x40200000 載入位址，判斷為主因（為什麼 LK／韌體不接受此位址未確認）。 |
| 解法 | device 7-r16 位址改回 `0x00008000`、拿掉 `nokaslr`。兩條訊息視為 bootloader 限制，不修。**不要改 kernel 載入位址。** |
| 補丁／套件 | device-xiaomi-begonia 7-r16（`b70559e9c4`）。 |
| 上游查證 | 無上游做法可用（需要 bootloader 配合）。 |
| 驗證 | 兩次都由使用者進 fastboot 刷回 `local/backups/boot-7.3.7-r13-20261205.img`（sha256 `b89466bd…`）救回。 |
| 狀態 | 🚫 不修（訊息保留） |
| 原始紀錄 | [docs/15](../15-dmesg清查-2026-12-01.md)「不修」；[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) 第四、五節 |

### BOOT-04 `arch_timer: VHE-capable CPU without EL2 virtual timer interrupt`

| 項目 | 內容 |
| --- | --- |
| 症狀 | 7.3 起開機出現 `arch_timer: VHE-capable CPU without EL2 virtual timer interrupt`。 |
| 根因 | kernel 跑在 EL2（VHE），DT 的 `armv8-timer` 沒有 EL2 virtual timer PPI；有 PPI 12 時 `arch_timer_select_ppi()` 才會改用 hyp-virt timer。原廠 DT 也只有 PPI 13／14／11／10。 |
| 解法 | r14 試在 DT 加 PPI 12（rockchip `d8d7e75493` 前例），但和載入位址一起改、開不了機，無法分辨 PPI 12 本身是否有問題。提交留在 kernel 樹 `try-el2-timer-ppi12` 分支，正式版不採用，訊息不修。 |
| 補丁／套件 | 無（試驗分支 `try-el2-timer-ppi12`）。 |
| 上游查證 | rockchip `d8d7e75493`；原廠 DT。 |
| 驗證 | r14 失敗（見 BOOT-03）。 |
| 狀態 | 🚫 不修（PPI 12 是否可單獨使用未確認） |
| 原始紀錄 | [docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第八節；[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) 第四、五節；[docs/29](../29-Linux7.4上機測試-2026-12-07.md) dmesg 對照表 |

### BOOT-05 LK 交棒時的狀態（背光、看門狗、bootreason、保留記憶體、kexec）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 交棒後畫面全黑；自寫的「早期開看門狗」除錯補丁無效；每次開機 `androidboot.bootreason=lk_crash`；`systemctl kexec` 退回完整重開、`kexec -e` 直接卡死。 |
| 根因 | (1) LK 在跳進 kernel 前關背光（LK log `leds_deinit: LEDS off`），背光要等 kernel 的 lm36274 驅動，不能用背光亮否判斷 kernel 是否在跑。(2) LK 交棒時看門狗是關的（早期補丁為何無效文件未詳述）。(3) bootreason 原因未確認，推測與重開走 mtk_wdt（restart 優先權 192）有關；MT6359 `PONSTS`／`POFFSTS`（0x0c／0x0e）開機後是 0（可能被 preloader／LK 清掉）。(4) MT6785 的 ATF 在 CPU_OFF 之後要呼叫 SIP 0x212，否則 CPU_ON／kexec 會卡住（kalpak `5d2bef3488`）。(5) 參考：kalpak 發現 DT reserved-memory 與 LK 自己的 mblock 重疊時，LK 在 `reserved_memory_conflict_check` 的 `while(1)` 卡死（kalpak `16116edfbc`），本專案未遇到。 |
| 解法 | 背光：無需修改。早期看門狗補丁：移除。bootreason：不使用，KPOC 改讀 `atag,boot`（BOOT-21）、重置原因改讀 expdb（BOOT-14）。kexec：不做，已移除手機上的 kexec 服務、腳本與 `/var/lib/kexec-cmp`。改 reserved-memory 時要避開 LK mblock（lk-splash 節點因此放根節點下，見 DISP-08）。 |
| 補丁／套件 | 無。 |
| 上游查證 | kalpakprod/mt6785-linux（rosemary，同 SoC）`5d2bef3488`、`16116edfbc`。 |
| 驗證 | LK log 觀察；kexec 實測失敗。 |
| 狀態 | 已知行為（不修） |
| 原始紀錄 | [docs/13](../13-硬體盤點-2026-12-01.md)「pstore」；[docs/17](../17-參考原廠補齊硬體-2026-12-02.md)「r43 其他測試」；[docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第四～六節 |

### BOOT-06 7.3 rebase 首次開機全黑、沒有網路

| 項目 | 內容 |
| --- | --- |
| 症狀 | 最初所有 7.3 開機都是黑屏、沒有網路。一度推論「卡在 `early_initcall` 之前」。 |
| 根因 | 推論錯誤：kernel 有跑到 systemd。實際是兩個上游 7.2 變更：(1) UFS e72323f3b0 讓 lane 數與 DT 不符時 link startup 失敗（`Tx lane mismatch [config,reported] [2,1]`、`link startup failed -67`），rootfs 找不到、initramfs 進 debug shell；(2) DSI 3e191eddbd 讓 HS clock 只在 pre-enable 開，面板 DCS 失敗（`Wait DSI IRQ(0x00000002) Timeout`、`sending dcs data ff 25 failed: -62`，見 DISP-03）。 |
| 解法 | 除錯方法：當時 rootfs 的 journal 是持久的（7-r36 起預設只存記憶體，要先 `sudo begonia-persistent-log on` 再重現，見 USERSPACE UI-22），刷回 7.1-r48 後用 `journalctl --list-boots`／`journalctl -b -N` 讀 7.3 那次開機的完整紀錄，這是最有用的資料來源。修正：DT `lanes-per-direction = <1>`（0173）、nt36672a `prepare_prev_first`（0174）。另：只換 Image 沿用舊模組會 `failed to validate module … BTF: -22`，**Image 與模組必須一起建置與安裝**，不能用 `KERNELRELEASE=` 硬套。 |
| 補丁／套件 | 0173-arm64-dts-mediatek-mt6785-xiaomi-begonia-UFS-has-one…、0174-drm-panel-novatek-nt36672a-Set-prepare_prev_first（kernel 7.3.7-r0）。 |
| 上游查證 | 上游 e72323f3b0、3e191eddbd；kalpak `16116edfbc`（同樣設 1 lane）；同類修正 0a08168d2d（ebbg-ft8719）。 |
| 驗證 | `boot73-r3.img`：開機到 Wi-Fi ssh 約 20 秒，面板、背光、fbcon、UFS、Wi-Fi、藍牙、充電、感測器、音效都正常；7 秒進 fastboot、`fastboot reboot` 22 秒回 7.3。 |
| 狀態 | 已解決（7.3.7-r0） |
| 原始紀錄 | [docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第六～八節 |

### BOOT-07 偶發開機黑屏（vblank 逾時）：現象與現場分析

| 項目 | 內容 |
| --- | --- |
| 症狀 | 約 1/12（7.1）～1/36（7.3-r2）的開機只亮背光沒畫面：DRM 初始化時（`nt36672a_panel_probe` → `mipi_dsi_attach` → `mtk_dsi_host_attach` → `mtk_drm_bind` → `drm_fb_helper_initial_config`）第一次 `vblank wait timed out`，之後每次 commit 都逾時（22 次），開機延後約 9 秒，電源鍵也只開關背光。r44 重置的部分開機也有。 |
| 根因 | 7.1 r42 現場：`14008000.ovl` 中斷只有 3～5 次（正常 700～800）；`OVL_INTEN`=0x2 但 `OVL_INTSTA` 沒有 bit1（frame done），只有 underflow；mmsys 路由、mutex、OVL／RDMA／DSI、larb0 port、SMI common 設定和正常開機完全相同；失敗時 larb0 0xd8 為 0（正常 0x208000）、iommu 0x70 計數 0（正常 0xfdc），無 iommu fault → OVL 讀取請求沒送到 larb0。最終根因見 BOOT-08（docs/20）。 |
| 解法 | 恢復嘗試都無效：fb0 blank→unblank、直接寫 OVL0／OVL0_2L 的 `OVL_RST`（0x14）1→0（`OVL_STA` bit0 忙碌不退）。最終修正見 BOOT-08、BOOT-09。另：7.1-r11 的 0134（linux-next `dfadc8ba7d2d`）修的是另一個開機沒畫面問題（larb NULL 解參考，見 DISP-07），不是這個。 |
| 補丁／套件 | 見 BOOT-09。 |
| 上游查證 | 原廠 begonia-r-oss 顯示驅動；主線 `mtk-smi.c` 無 larb reset。 |
| 驗證 | 紀錄 `local/logs/vblank-r42-20261202-b.txt`、`-c.txt`、`vblank-r42-20261202-regs.txt`。量測方法：Mac 腳本自動 `systemctl reboot`，ssh 回來讀 dmesg vblank 逾時次數與 OVL 中斷數，失敗輪存 `local/logs/vblank73/`。 |
| 狀態 | 已解決（7.3.7-r5，見 BOOT-09） |
| 原始紀錄 | [docs/06](../06-Linux7.1移植與Wi-Fi-2026-12-01.md)「尚未處理」；[docs/11](../11-已知問題修正-2026-12-01.md)；[docs/14](../14-已知問題第二輪-2026-12-01.md)；[docs/15](../15-dmesg清查-2026-12-01.md)；[docs/16](../16-交接-2026-12-02.md) 待辦第 2 項；[docs/17](../17-參考原廠補齊硬體-2026-12-02.md)「偶發開機 vblank 逾時」；[docs/20](../20-開機黑屏-2026-12-03.md) 第一節 |

### BOOT-08 黑屏根因：`clk_disable_unused` 在 DRM 接手前關掉顯示時脈；r3、r4 的嘗試

| 項目 | 內容 |
| --- | --- |
| 症狀 | 7.3-r2 失敗輪時序：0.446 s `clk: Disabling unused clocks`、1.127 s iommu 綁定 larb0／larb1、1.169 s mediatek-drm 綁定 OVL。r3 修正後換成穩定重現的交接閃爍：LK 的 Redmi → 畫面關掉 → 再亮約 0.5 秒、兩個 Redmi 重疊 → 再關掉 → kernel 畫面。r4 則完全開不了機。 |
| 根因 | `COMMON_CLK_MT6785_MM`、`MTK_SMI` 內建，0.446 s 時 SMI／larb 時脈已註冊但沒有消費者持有（larb 在 runtime suspend），被 `clk_disable_unused` 關掉，而 LK 的開機畫面此時仍經 larb0／larb1 讀記憶體。<br>**r3**（0177，把 `SMI_COMMON`、`SMI_LARB0/1`、`GALS_*` 列為 MM 電源域子系統時脈，同 MT8183）：`CONFIG_MTK_MMSYS=m`，mmsys 時脈是 mtk-mmsys probe 時才建立的子裝置，MM 電源域因此要等 initramfs 載入模組（約 1.08 s）才 probe；0.524 s 的 `clk_disable_unused` 把整個 **`top_mm`** 關掉（第一次關屏），1.086 s 恢復時 OVL／RDMA／DSI 從中途繼續、位置錯開（重疊），1.57 s DRM modeset 關 vddpos → 面板 reset → 開 vddpos（第二次關屏）。<br>**r4**（`MTK_MMSYS=y`、`MTK_CMDQ=y`、`MTK_CMDQ_MBOX=y`）：`mm_*` gate 時脈在 0.47 s 前註冊，mediatek-drm（模組，約 0.97 s）還沒持有 OVL0、OVL0_2L、RDMA0、COLOR、CCORR、AAL、GAMMA、DITHER、POSTMASK、DSI 時脈就被逐一關掉；推測個別引擎在傳輸途中被停會卡死匯流排（整機卡住，pstore、看門狗都沒反應）。是哪一個時脈造成的未確認。 |
| 解法 | r3 → r4 → r5（simple-framebuffer，見 BOOT-09）。 |
| 補丁／套件 | 0177-arm64-dts-mediatek-mt6785-add-the-SMI-and-GALS-clock…（kernel `8d32cd618e`，r3 未單獨提交，併入 r5）。 |
| 上游查證 | 原廠 `smi_drv.c`（probe 時對顯示 larb `smi_bus_prepare_enable()`，到 `late_initcall(smi_late_init)` 才放開）、`ddp_clkmgr.c`（顯示上電時一起開 GALS_COMM0／1、SMI_COMMON、SMI_LARB0／1）、`primary_display.c`（接手時不停 OVL，在 cmdq 等 frame done 後才換 MVA 並開 larb MMU_EN）。上游 MT8183 DISP 電源域 10 個子系統時脈（`mm`、`mm-0`…`mm-9`），MT6785 MM 電源域只有 `CLK_TOP_MM`，時脈 ID 相同；主線 `mtk-smi.c` 無 larb reset；MT8188 SMI reset 系列未合併；沒有上游在 bind 時停 OVL 的補丁。 |
| 驗證 | r3：`clk_summary` 中 `mm_smi_common`、`mm_smi_larb0/1`、`mm_gals_comm0` enable count > 0；**100 輪 0/100**（`local/logs/vblank73/r3-summary.txt`）。追蹤方法：cmdline `trace_event=regmap:regmap_reg_write,gpio:gpio_value,regulator:regulator_enable,regulator:regulator_disable,clk:clk_disable trace_buf_size=8M`（`/etc/kernel-cmdline.d/90-debug-trace.conf`），紀錄 `local/logs/flash73/boot1-trace.txt`。r4＋`/etc/kernel-cmdline.d/91-clk-ignore-unused.conf`：能開機、OVL 中斷 826、vblank 逾時 0、使用者確認不再重疊，MM 電源域 0.340 s 上電（紀錄 `local/logs/flash73/r4-clkignore-boot1*.txt`）。 |
| 狀態 | 後續版本取代（r5） |
| 原始紀錄 | [docs/20](../20-開機黑屏-2026-12-03.md) 第一～三、五～七節 |

### BOOT-09 LK 開機畫面交接：simple-framebuffer＋simpledrm 持有時脈（最終修正）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 需要在 `clk_disable_unused`（late_initcall_sync）之前持有顯示時脈，直到 mediatek-drm 接手。 |
| 根因 | 見 BOOT-08。 |
| 解法 | begonia DT 加 `/chosen/framebuffer@7d9b0000`（`simple-framebuffer`），`clocks` 列 OVL0、OVL0_2L、RDMA0、COLOR0、CCORR0、AAL0、GAMMA0、DITHER0、POSTMASK0、DSI_MM、DSI_IF、`apmixed_mipid0`，`power-domains` 指 MM 電源域；位址／大小沿用 LK `/chosen/atag,videolfb`（0x7d9b0000、0x2250000，與 `reserved-memory/mblock-15-framebuffer` 同區、`no-map`）。`CONFIG_DRM_SIMPLEDRM=y`，保留 r4 的 `MTK_MMSYS=y`、`MTK_CMDQ=y`。`of_platform_default_populate_init()`（arch_initcall_sync）建立 `/chosen/framebuffer` 裝置，simpledrm 逐一 `clk_prepare_enable`；`mtk_drm_bind()` 在 `drm_dev_register()` 前呼叫 `aperture_remove_all_conflicting_devices()` 移除 simpledrm 並放開資源。手機移除 `91-clk-ignore-unused.conf`、`90-debug-trace.conf`。副作用：DRM 卡號互換，見 DISP-10。 |
| 補丁／套件 | 0178-arm64-dts-mediatek-mt6785-xiaomi-begonia-describe-th…（kernel `a7f6159efc`）；**kernel 7.3.7-r5**（pmaports `36d2fc1b18`，含 0177、0178 與 MMSYS／CMDQ／SIMPLEDRM 設定），repo 匯出 `pmaports-patches/linux-7.3/0005-linux-postmarketos-mediatek-mt6785-hand-the-LK-splash-over.patch`。 |
| 上游查證 | simpledrm（`drivers/gpu/drm/sysfb/simpledrm.c`）讀 `clocks`、`*-supply`、`power-domains`，7.3 已支援；`mtk_drm_drv.c` aperture 移除；上游 DT 前例 `qcom/msm8996pro-xiaomi-scorpio.dts` 等；pmaports `linux-postmarketos-mediatek-mt6771` 的 `0002-add-mt6771-gigaset-gs4.patch`（同位址 `framebuffer@7d9b0000`，但用 `clk_ignore_unused pd_ignore_unused` 且關 IOMMU）。 |
| 驗證 | 不加 `clk_ignore_unused` 能開機，OVL 中斷 743、vblank 逾時 0。時序：0.336 MM 電源域上電、0.338 simpledrm（持有 12 時脈與 MM 電源域）、0.487 `clk_disable_unused` 只關 `mm_26m`、`mm_disp_rsz`、1.226 aperture 移除 simpledrm、1.275 mediatek-drm、1.55 fbdev。**100 輪 0/100**（`local/logs/vblank73/r5-summary.txt`：vblank 逾時 0、`top_mm` 被關 0、OVL 中斷 699～814、平均開機 18.7 s），使用者觀察無閃爍。boot 備份 `local/backups/boot-7.3.7-r5-20261204.img`（sha256 `16d3404f0734c198…`）。7.4_rc5 連續重開 10 輪 vblank 逾時 0。 |
| 狀態 | 已解決（7.3.7-r5）。7.4 上 100 輪未重跑。 |
| 原始紀錄 | [docs/20](../20-開機黑屏-2026-12-03.md) 第八～十節；[docs/29](../29-Linux7.4上機測試-2026-12-07.md)「連續重開＋閒置 10 輪」 |

### BOOT-10 開機約 30 秒重置（regulator late cleanup 關掉 LK 開著的電源）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 7.1 開機約 30～31.7 秒 SoC 重置，最後一行是 `xxx: disabling`（`vmodem`、`vsram_md`、`vapu` 等），pstore 沒有紀錄。音效驅動載入時關 vrf18／vbif28 也會偶發重置。 |
| 根因 | LK 開著數據機等電源；7.1 的 regulator late cleanup（開機 30 秒）把沒有使用者的 regulator 關掉。主線 `mt6359` 不會拒絕關 `use_count == 0` 的 regulator，原廠 `mt6359_regulator_disable()` 會拒絕。vrf18／vbif28 的原因未確認。 |
| 解法 | 對應 regulator 設 `regulator-always-on`（同 `mt6358.dtsi`）：最終為 vmodem、vsram_md、vaud18、vrf18、vbif28（MT6359）與 vapu（MT6360 BUCK1）。最初只保留 vmodem 是測試樣本不足（r35 只測 5 輪漏掉 vsram_md）。規則：**偶發問題至少連續重開 10 輪才下結論**。耗電影響（vmodem 常開）未處理，屬電源管理範圍。 |
| 補丁／套件 | 7.1 的 0003（vmodem）、0040（vapu，→ 0155）、0041（vsram_md，→ 0156）；vrf18／vbif28 見 0165、0170。 |
| 上游查證 | `mt6358.dtsi`；原廠 `mt6359_regulator_disable()`。 |
| 驗證 | 7.1-r2 連續 5 小時 49 分無重置；r36 連續重開 10 次正常；r42 全新開機 23 輪 0 次重置。 |
| 狀態 | 已解決（以常開迴避；vrf18／vbif28 原因未明） |
| 原始紀錄 | [docs/06](../06-Linux7.1移植與Wi-Fi-2026-12-01.md)「7.1 開機約 30 秒重置」；[docs/15](../15-dmesg清查-2026-12-01.md)「vapu」「vsram_md」；[docs/16](../16-交接-2026-12-02.md)；[docs/17](../17-參考原廠補齊硬體-2026-12-02.md) |

### BOOT-11 閒置自行重置：docs/17 的調查歷程（錯誤方向）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 7.1 r42／r43 開機後 22～150 秒突然重置（7.3 r0 為開機後一兩分鐘，最後回 ping 約 62～92 秒）。journal 突然中斷（無 `Journal stopped`）、pstore 空、沒有任何 kernel 錯誤；多發生在 ssh 登出、系統轉閒置後；持續 ssh 監看則不重現；過了這段（約 35 分鐘以上）就穩定。 |
| 根因 | 當時的推論（**全部被 docs/18 推翻**）：全部 CPU 一起停住 → 匯流排卡死 → 與 connsys／gen4m 有關。真正原因見 BOOT-12、BOOT-13。 |
| 解法 | docs/17 依序嘗試（都沒找到原因）：<br>• r44：config 開 `SOFTLOCKUP_DETECTOR`、`SOFTLOCKUP_DETECTOR_INTR_STORM`、`HARDLOCKUP_DETECTOR`（buddy）、`DETECT_HUNG_TASK`，sysctl `watchdog_thresh=5`、soft／hardlockup panic、hung task 10 秒、`panic=5`，`debug-kmsg-heartbeat.service` 每 5 秒寫心跳。7 次開機 4 次重置，console-ramoops 保留到重置前但沒有任何 lockup 報告，CPU0 忙碌迴圈也一起停。<br>• r45：`ARM64_PSEUDO_NMI`＋`irqchip.gicv3_pseudo_nmi=1`（perf hardlockup，「NMI watchdog: Enabled」）。仍重置且無 NMI 報告。<br>• 不載入 connsys（`/etc/modprobe.d/debug-no-connsys.conf` 以 `install … /bin/false` 擋 `mtk_vendor_btif`、`wmt_drv`、`wlan_gen4m`、`btmtk_wmt`）：10/10 沒重置 → 錯誤歸因到 connsys。<br>• 分開擋：擋 `btmtk_wmt` 6 輪 4 次、`wmt_drv ps_enable=0` 3 輪 1 次、擋 `wlan_gen4m` 10/10 沒重置 → 錯誤歸因到 gen4m（除錯補丁 `9998-debug-wmt-ps-param.patch`、`9997-debug-gen4m-no-fw-own.patch`，不提交）。<br>• r47 `dbg_no_fw_own=1`：4 輪 2 次 → 排除 FW own。<br>• 原廠 bus tracker（`mediatek,bus_dbg-v2`，0x10208000）以 `/dev/mem` 啟用（`debug-systracker.service`）：5 輪第 5 輪重置，無 SError，tracker 紀錄全 0。<br>• 對照 kalpakprod/mt6785-linux（POCO M5s rosemary，同 SoC，連續 5 天不重開）：`clk_ignore_unused pd_ignore_unused`（4 輪 2 次）、開機後 kick SPM 韌體（r48 除錯補丁 `9996-debug-spm-kick.patch`，10 輪 6 次）都排除。 |
| 補丁／套件 | 都是除錯用，未提交（r44～r48）。 |
| 上游查證 | pmaports PinePhone Pro／Librem 5 也開 `SOFTLOCKUP_DETECTOR`；kalpakprod/mt6785-linux 各提交（`6f59ab36e3`、`16c49f54a1`、`226a65a610`、`9bb8f6323a`、`de7ff01385`、`80303a5097`），多為 LLM 輔助、未審查，不整套換用。 |
| 驗證 | 見上（各實驗輪數）。 |
| 狀態 | 已由 docs/18 取代（connsys 結論錯誤） |
| 原始紀錄 | [docs/16](../16-交接-2026-12-02.md) 待辦第 6 項；[docs/17](../17-參考原廠補齊硬體-2026-12-02.md)「自行重置調查」全節 |

### BOOT-12 閒置自行重置的真正根因：看門狗 bark 中斷

| 項目 | 內容 |
| --- | --- |
| 症狀 | 同 BOOT-11（boot73-r3 4/10、套件版 r0 7/10、8/10）。網路串流 log 顯示重置前 kernel 沒有任何錯誤，最後心跳在開機 62.1～62.6 秒，重置集中在 62.6～67.4 秒。 |
| 根因 | MT6785 TOPRGU 的 bark 中斷（GIC_SPI 72）由安全韌體處理，一觸發就重置 SoC，Linux 收不到。DT 有此中斷時 `mtk_wdt` 進雙段模式：有 irq 就設 `pretimeout = WDT_MAX_TIMEOUT / 2`，`set_timeout` 寫入 `timeout - pretimeout`。systemd `RuntimeWatchdogSec=30s` 時硬體實際只有 15 秒，而 systemd 每 15 秒餵一次，完全沒有餘裕。`mt6785.dtsi` 原有 `interrupts = <GIC_SPI 72 IRQ_TYPE_LEVEL_LOW>`。「所有 CPU 一起停」是韌體接管的結果，不是匯流排卡死。 |
| 解法 | `mt6785.dtsi` 的 watchdog 節點拿掉 `interrupts` 並加註解（kernel 提交 `ea56d35654`）。kalpak 的版本標註 LLM 輔助、未審查，沒有直接套用，自行寫最小修改。 |
| 補丁／套件 | 0176-arm64-dts-mediatek-mt6785-drop-the-watchdog-bark-int.patch；**kernel 7.3.7-r1**（pmaports `7a1e8a8983`，匯出 `pmaports-patches/linux-7.3/0002-…`）。 |
| 上游查證 | kalpak `365ad2b4ed`（實測最後一次餵狗後 15.00 秒重置）；7.3 `drivers/watchdog/mtk_wdt.c`；上游 15 個 MediaTek SoC dtsi 中 9 個（mt8183、mt8192、mt8195 等）watchdog 沒有 interrupts；`mediatek,mtk-wdt.yaml` required 只有 `compatible`、`reg`。 |
| 驗證 | 先以 `fdtput -d … /soc/watchdog@10007000 interrupts` 手改 r0 dtb：10 輪 0/10（改前 8/10、7/10），`/proc/interrupts` 無 `wdt_bark`。r1 csot dtb 與手改版反組譯相同，r1 實機 10 輪 0/10。**移除中斷後看門狗仍有效**：`busctl set-property … RuntimeWatchdogUSec t 0` 讓 systemd 放開 `/dev/watchdog0`，測試程式 `WDIOC_SETTIMEOUT` 30、餵一次後不再餵，3 輪最後回應在餵狗後 +29.8～+30.0 秒重置。7.4_rc5：10 輪重開＋閒置 150 秒、NTP 開著，10/10 無重置（2026-12-08）。 |
| 狀態 | 已解決（7.3.7-r1 起） |
| 原始紀錄 | [docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第五、九節；[docs/29](../29-Linux7.4上機測試-2026-12-07.md)「連續重開＋閒置 10 輪」 |

### BOOT-13 重置的觸發條件：NTP 校時

| 項目 | 內容 |
| --- | --- |
| 症狀 | 7.1 時「不載入 Wi-Fi 就 20/20 不重置」，被誤認為 connsys 問題。 |
| 根因 | 有網路才會 NTP 校時。推測校時調整時鐘頻率（slew），讓 systemd 每 15 秒的餵狗略晚於 15 秒的硬體逾時。確切機制未深究。 |
| 解法 | 根本原因已由 BOOT-12 解決；本項是因果驗證。 |
| 補丁／套件 | 無。 |
| 上游查證 | kalpak 提到 NTP slew。 |
| 驗證 | 換回 r0 帶 bark 中斷的 dtb、Wi-Fi 照常連線：關校時（`timedatectl set-ntp false`、停用 timesyncd）**0/10**；開校時 **6/10**（5 次在 64～72 秒）。首次校時在開機約 26～43 秒，timesyncd 最短輪詢 32 秒，第二次校正約 58～75 秒，與重置集中 62～67 秒相符。測試後裝回 r1 csot dtb（sha256 `91d2152b…`）。 |
| 狀態 | 已確認（機制細節未深究） |
| 原始紀錄 | [docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第九節「觸發條件：NTP 校時」 |

### BOOT-14 重置類問題的除錯方法與陷阱

| 項目 | 內容 |
| --- | --- |
| 症狀 | pstore 空、journal 缺最後一段、監看方式影響結果，造成多次誤判。 |
| 根因 | (1) journal：`vm.dirty_expire_centisecs = 3000`，重置時還沒寫回的頁面遺失，最後一筆（約 31.6～32.0 秒）比真正重置（62～92 秒）早 25～36 秒，一度誤推論「ssh 登出 6 秒後卡住」。(2) 測試腳本 `idle73.sh` 用迴圈次數計時，ping 成功時每圈不到 1 秒，「正常」輪實際只監看到 93 秒。(3) docs/29 第一版重開腳本第 7 輪誤判 NO_BOOT。(4) USB 網路 172.16.42.1 送來的 ssh 主機金鑰與手機不同（可能是別的裝置，未查）。 |
| 解法 | • **expdb**：唯讀讀出 `expdb` 分割區（最近多次開機的 preloader／LK 紀錄）。正常 reboot：RGU `STA` 0x40000000、`g_rgu_status` 2；看門狗重置：`STA` 0xE0000000、`NONRST_REG` 0xA0000000、`g_rgu_status` 6、`DDR RESERVE Success 1`，約 3 秒後必有一筆 `STA` 0、`rst from: ?` 的開機；ATF 有 `aee_wdt_dump_all_core: CPU(0) in ATF by WDT`。expdb 的 RTC 年份多 68（2094 = 2026）、比系統時鐘快約 16 秒。<br>• **網路串流 log**：除錯服務 `debug-logstream-kmsg`／`debug-logstream-journal`（`cat /dev/kmsg`、`journalctl -f` 經 busybox `nc -u` 送到 Mac，用 51666／51667 埠，6667 有雜訊；服務要加 `StartLimitIntervalSec=0`）。<br>• 除錯時 writeback 改 1 秒（`/etc/sysctl.d/99-debug-writeback.conf`）。<br>• 測試腳本改 `idle73pkg.sh`：每輪重開，ssh 一次後只 ping（約每 2 秒），連續 20 秒不通判重置，以實際時間計滿 150 秒；開機判斷用 boot_id。<br>• 不用 USB 網路監看。 |
| 補丁／套件 | 無（除錯工具，已移除）。 |
| 上游查證 | 無。 |
| 驗證 | expdb 與 journal 對照 5 次（r42 boot -83、-80、-65；r43 boot -12、-11）都是看門狗重置，不是 PMIC 斷電或 LDO 被關。`wlan_gen4m dyndbg=+p` 跑 10 輪（6/10 重置），重置前只有例行統計與 ARP，排除 Wi-Fi。 |
| 狀態 | 方法已建立 |
| 原始紀錄 | [docs/17](../17-參考原廠補齊硬體-2026-12-02.md)「重置來源：expdb」「關鍵實驗」；[docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第八、九節；[docs/29](../29-Linux7.4上機測試-2026-12-07.md)「連續重開＋閒置 10 輪」 |

### BOOT-15 清除手機上的除錯設定（r44～r48）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 重置調查期間手機加了大量除錯服務、sysctl、cmdline 與除錯 kernel；r44～r48 的修改在 VM pmaports 工作目錄未提交。 |
| 根因 | 除錯需要。 |
| 解法 | VM `begonia-7.1` 上 `git stash`，另備份 `~/nura/eval/pmaports-r48-debug-backup/`（不帶進 7.3）。手機：先備份 `local/backups/boot-7.3.7-r1-20261203.img`（sha256 `808bc7c6…97454`），封存 `local/debug-archive/phone-debug-20261203.tar.gz`；刪除服務 `debug-kmsg-heartbeat`、`debug-logstream-journal`、`debug-logstream-kmsg`、`debug-systracker`、`debug-busy`、`debug-noconn-cycle`；sysctl `90-debug-printk`、`91-debug-lockup`、`99-debug-writeback`；`/etc/kernel-cmdline.d/90-debug-pseudo-nmi.conf`；`/usr/local/bin/debug-*`；`/var/lib/debug-cycle`、`/var/lib/debug-csot-orig.dtb`；`mkinitfs` 重建並刷 boot。保留 `50-watchdog.conf`（後來進套件，見 BOOT-16）。 |
| 補丁／套件 | 無。 |
| 上游查證 | — |
| 驗證 | cmdline 無 `pseudo_nmi`、無 `debug*` unit、無失敗服務；printk 回 `4 4 1 7`、writeback 回 3000／500；開機 200 秒以上無自行重置。 |
| 狀態 | 已解決（2026-12-03） |
| 原始紀錄 | [docs/17](../17-參考原廠補齊硬體-2026-12-02.md)「目前手機上的除錯設定」；[docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第九節 |

### BOOT-16 systemd 硬體看門狗

| 項目 | 內容 |
| --- | --- |
| 症狀 | 系統卡死時不會自動重開。 |
| 根因 | 未設定。 |
| 解法 | `RuntimeWatchdogSec=30s`、`RebootWatchdogSec=2min`。最初放手機 `/etc/systemd/system.conf.d/50-watchdog.conf`（docs/14），device 7-r12 移進主套件 `/usr/lib/systemd/system.conf.d/90-begonia-watchdog.conf`（同 device-google-gru）。Z01R 另有看門狗服務，begonia 不需要。注意：DT 有 bark 中斷時實際只有 15 秒（BOOT-12）。 |
| 補丁／套件 | device-xiaomi-begonia 7-r12（`systemd-begonia-watchdog.conf`，repo `pmaports-patches/linux-7.3/0010-device-xiaomi-begonia-package-the-hand-installed-fixes.patch`）。 |
| 上游查證 | pmaports `device-google-gru` 的同類設定；Z01R 套件。 |
| 驗證 | `RuntimeWatchdogUSec` 30s；7.3.7-r1 實測停餵後約 30 秒重置（BOOT-12）。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/12](../12-自寫機制清查-2026-12-01.md)「寫回套件」；[docs/13](../13-硬體盤點-2026-12-01.md)「可用」表；[docs/14](../14-已知問題第二輪-2026-12-01.md)「系統休眠」；[docs/26](../26-Z01R修正比對-2026-12-06.md) 第一節 |

### BOOT-17 pstore／ramoops 與 DRAM 保留

| 項目 | 內容 |
| --- | --- |
| 症狀 | (1) oops 後 pstore 沒有紀錄。(2) 開了後端後，刻意 panic（`kernel.panic=5`＋SysRq c）與 `systemctl reboot` 後 `/sys/fs/pstore` 都是空的。(3) panic 時 `pstore: backend (ramoops) writing error (-28)`。(4) 長按重開後讀 console-ramoops，一直讀到很久以前同一份 build #8 的 log。(5) `/sys/fs/pstore` 看起來是空的。 |
| 根因 | (1) LK 以開機參數提供 ramoops（`mem_address=0x4d010000`、`mem_size=0xe0000`、console 256 KB、pmsg 64 KB），原廠 DTS 沒有 ramoops 節點，而 `PSTORE_RAM=m` 沒自動載入、沒開 `PSTORE_CONSOLE`。(2) 原廠只在當機流程開 TOPRGU 的 `DDR_RESERVE`（`mtk_wdt_v2.c` 的 `mtk_rgu_dram_reserved()` 一般重開時明確關閉），主線 `mtk_wdt` 沒有此機制；panic 與一般重開走 PSCI（ATF，restart 優先權 129），即使開 DDR reserve 也不保留；只有看門狗逾時（TOPRGU 直接重設）會保留。(3) ramoops 對 panic 只存第一段的正常行為。(4) LK 的 kedump 會把 pstore 備份到 `expdb`，判定上次異常（例如長按造成 full PMIC reset）時再寫回 ramoops 區域。(5) `systemd-pstore.service` 會把內容搬到 `/var/lib/systemd/pstore`。 |
| 解法 | kernel 7.1-r23：`PSTORE_RAM=y`、`PSTORE_CONSOLE=y`（`REED_SOLOMON=y`）。7.1-r25 補丁（7.1 的 0027 → 0142）：`mtk_wdt` 只對 MT6785 啟用：probe 時設 `WDT_MODE` bit 7（DDR reserve）；restart handler 優先權提到 192（高於 PSCI）；panic 時保留 DDR reserve、一般重開清掉；panic notifier 在 `WDT_DEBUG_CTL2` 的 DVFSRC_EN 有開時先暫停 DVFSRC（同原廠 `mtk_rgu_pause_dvfsrc()`）。7.4 rebase 時 `mtk_wdt.c` 大改，DDR reserve 與 panic notifier 保留，start/stop 改讀改寫以保住 DDR_RESERVE 位元。查紀錄到 `/var/lib/systemd/pstore/`；不要依賴 console-ramoops 判斷最近一次重置（可能是 LK 寫回的舊內容）。改 config 時不要在 VM 主機跑 `olddefconfig`（Ubuntu clang 18 會改掉 `ARM64_LSUI` 等編譯器選項），只手改需要的選項。 |
| 補丁／套件 | 0142-watchdog-mtk_wdt-keep-DRAM-across-panic-resets-on-MT.patch；kernel config `PSTORE_RAM=y`、`PSTORE_CONSOLE=y`。 |
| 上游查證 | 主線與 linux-next `mtk_wdt` 沒有 DDR reserve；mt6785-mainline 沒有；BPI-R3/R4 的 ramoops 補丁只加 DT 節點；原廠 wdt_v2 只當硬體行為參考。 |
| 驗證 | 「ramoops: using 0xe0000@0x4d010000」、「DDR reserve mode enabled (WDT_MODE 0xdd)」；r25：看門狗逾時後 console-ramoops 留有標記；SysRq c panic 後有 `dmesg-ramoops-0`（含 call trace）與 `console-ramoops-0`。7.4：10 輪重開 pstore 0（未專門測 panic 重置）。測試陷阱：刪除舊 pstore 檔後幾秒內就 panic，刪除未寫回，看起來像「留下的是舊紀錄」→ **測 pstore／panic 前先 `sync`**。 |
| 狀態 | 已解決（一般重開不保留，屬設計；7.4 panic 重置未專門測） |
| 原始紀錄 | [docs/11](../11-已知問題修正-2026-12-01.md)「實機結果」；[docs/13](../13-硬體盤點-2026-12-01.md)「pstore」「DDR reserve」；[docs/16](../16-交接-2026-12-02.md)「四、重要陷阱」；[docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第六節；[docs/27](../27-Linux7.4遷移評估-2026-12-06.md) 第二、五節 |

### BOOT-18 oops 後自動重開（無人看管）

| 項目 | 內容 |
| --- | --- |
| 症狀 | Alpine 預設 `kernel.panic=120`、oops 不 panic；無人看管時 oops 後 kernel 狀態不明，systemd 可能仍繼續餵看門狗。 |
| 根因 | 預設值不適合無人看管。 |
| 解法 | `/usr/lib/sysctl.d/90-begonia-recovery.conf`：`kernel.panic = 10`、`kernel.panic_on_oops = 1`（同 Z01R `z01r-server-recovery`）。oops 內容留在 ramoops（BOOT-17）。 |
| 補丁／套件 | device-xiaomi-begonia 7-r19（pmaports `1e75695a41`，repo `pmaports-patches/linux-7.3/0022-…`）。 |
| 上游查證 | Z01R 套件。 |
| 驗證 | 重開後兩個值生效。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/26](../26-Z01R修正比對-2026-12-06.md) 第一、四節 |

### BOOT-19 假關機：`poweroff` 後按電源鍵不會開機（真正關機：清 PWRHOLD）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 關機後再按電源鍵沒反應，要長按 10 秒以上（PMIC 重置）才會開。 |
| 根因 | `poweroff` 走 PSCI SYSTEM_OFF，原廠 TF-A 沒真的斷電，PMIC 一直供電；主線沒有 MT6359 關機驅動（`mt6323-poweroff` 只支援 MT6323；MediaTek 設計交給 TF-A）。 |
| 解法 | 0215：binding 允許 `system-power-controller`；0216：`mt6397-core` 有該屬性時註冊 sys-off handler（`SYS_OFF_PRIO_HIGH`，先於 PSCI）清 MT6359 PWRHOLD（PPCCTL0 0xa08 bit0）；0217：begonia DT 加 `system-power-controller`。7.4 rebase 時 binding 與上游新增的 `#sound-dai-cells`、RTC nvmem-layout 機械式合併。 |
| 補丁／套件 | 0215-dt-bindings-mfd-mediatek-mt6397-allow-system-power-c…、0216-mfd-mt6397-power-off-MT6359-through-the-power-hold.patch、0217-arm64-dts-mediatek-begonia-let-the-MT6359-power-off-…；kernel 7.3.7-r20（pmaports `57cb28c009`，匯出 `pmaports-patches/linux-7.3/0021-…`）。 |
| 上游查證 | 原廠 `begonia-r-oss` `drivers/mfd/mt6358-core.c` `mt6358_power_off()`；上游 TF-A（mt8183／mt8192／mt8195）`pmic_power_off()` 寫 0xa08 = 0；主線 `mt6323-poweroff`。 |
| 驗證 | 一次性模組讀到 0xa08 = 1，清掉後立即斷電；拔 USB 時長按 4 秒關機後按電源鍵可正常開機。7.4_rc5-r0 使用者在場：拔所有線 `systemctl poweroff` 全黑，長按電源鍵開回。關機順序：journal 卸載 /boot、/tmp、swap、`Syncing filesystems`，無錯誤；與 Z01R「關機不正確導致 USB 插入 udev 風暴」對照，begonia 沒有 remoteproc／rmtfs，插拔擴充座 uevent 數有限、無風暴。刷寫前備份 `local/backups/boot-7.3.7-r19-20261206.img`。 |
| 狀態 | 已解決（7.3.7-r20 起）。插著 USB 時關機會被 VBUS 立刻開機，見 BOOT-21。 |
| 原始紀錄 | [docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)「關機後按電源鍵不會開機：假關機」；[docs/27](../27-Linux7.4遷移評估-2026-12-06.md) 第二、五節；[docs/29](../29-Linux7.4上機測試-2026-12-07.md) 使用者在場測試、「對照 ZenFone」 |

### BOOT-20 長按電源鍵 4 秒關機

| 項目 | 內容 |
| --- | --- |
| 症狀 | 需求：按住電源鍵 4 秒關機，要放進 pmaports。 |
| 根因 | console UI 沒有電源鍵處理（logind `HandlePowerKey=ignore`），已用 keyd 接電源鍵（短按切螢幕，見 DISP-15）。 |
| 解法 | 沿用 keyd，不另寫 daemon：`keyd-power-key.conf` 改為 `power = timeout(command(/usr/libexec/console-power-key), 4000, command(poweroff))`；4 秒內放開照舊切換螢幕（改為放開時才動作），按滿 4 秒 `poweroff`。console 與 Xfce 相同。Z01R 的電源鍵腳本不需要。 |
| 補丁／套件 | `device-xiaomi-begonia-buffyboard`（device 7-r18，pmaports `1044b87e77`，匯出 `pmaports-patches/linux-7.3/0020-device-xiaomi-begonia-power-off-on-a-4-s-power-key-h.patch`）。 |
| 上游查證 | keyd 2.6.0 `docs/keyd.scdoc`、`src/keyboard.c`（timeout 第二動作在按滿時執行）、`src/config.c`（`command()` 可巢狀）；Z01R `z01r-power-key.py`（HOLD_SECONDS=4）。 |
| 驗證 | `keyd check` 無錯誤；使用者確認長按 4 秒關機（BOOT-19 驗證時）。 |
| 狀態 | 已解決（device 7-r18） |
| 原始紀錄 | [docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)「長按 4 秒關機」；[docs/26](../26-Z01R修正比對-2026-12-06.md) 第一節 |

### BOOT-21 插電狀態關機會自動開進完整系統（KPOC）與充電開機偵測

| 項目 | 內容 |
| --- | --- |
| 症狀 | r20 起 `poweroff` 真正斷電；若此時接著 USB／充電器，PMIC 偵測到 VBUS 立刻開機（bootreason=usb），LK 照常載入 boot.img 開進完整系統，沒有關機充電畫面、也不會拔線後自動關機。 |
| 根因 | 不是 bootloader 問題。LK 照設計把 boot_mode 8 交給 kernel；原廠也是開進 Linux，由 Android 使用者空間的 kpoc charger 處理（原廠 kernel 只用 boot_mode 判斷：`charger_begonia/mtk_charger.c` 的 `kpoc_power_off_check()`，`kernel_power_off()` 被註解掉）。pmOS 沒有對應機制（BOOT-22）。cmdline 沒有 `androidboot.mode=charger`（LK 只放在 DT），bootreason 是 `lk_crash`，不能用。 |
| 解法 | 偵測：讀 `/proc/device-tree/chosen/atag,boot` 第 9～12 位元組（little-endian u32）為 8 或 9（`KERNEL_POWER_OFF_CHARGING_BOOT = 8`、`LOW_POWER_OFF_CHARGING_BOOT = 9`），不需改 kernel。處理見 BOOT-23。 |
| 補丁／套件 | 見 BOOT-23。 |
| 上游查證 | 原廠 `mt-plat/mtk_boot_common.h`、`mtk_charger.c`。 |
| 驗證 | 關機時接 USB 的開機讀到 `03 00 00 00 02 08 00 41 08 00 00 00 02 00 00 00` → tag 0x41000802（ATAG_BOOT），boot_mode = 8，boot_type = 2。 |
| 狀態 | 已解決（device 7-r25） |
| 原始紀錄 | [docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)「假關機」；[docs/25](../25-關機充電調查-2026-12-06.md) 第一、二、七節 |

### BOOT-22 上游／pmOS 沒有可沿用的關機充電機制；方案選擇

| 項目 | 內容 |
| --- | --- |
| 症狀 | 找不到現成的 KPOC 實作。 |
| 根因 | `charging-sdl` 2021 年 mkinitfs 停用（pmaports MR 2111），2023-02 刪除（commit 05bce128，MR 3872；理由 issue #1064：多年無維護、許多裝置卡住），沒有替代品；issue #1224「Revive power-on charging mode display」仍開啟；`postmarketos-initramfs` 的 init.sh／init_functions.sh 沒有充電模式處理；沒有任何 MediaTek 裝置處理 KPOC；Sailfish DSME ACT_DEAD 未在 Alpine／pmaports 打包。 |
| 解法 | 三個方案：(1) 維持現狀（2026-12-06 使用者先選此方案，與 pmOS 其他裝置一致）；(2) 最小 hook 仿 crownlte，只顯示與等待（效益有限，未採用）；(3) 簡易關機充電模式（對應 #1224，屬自寫）。**2026-12-08 使用者改選方案 3，並指定放 initramfs**（BOOT-23）。 |
| 補丁／套件 | — |
| 上游查證 | pmaports MR 2111、MR 3872、commit 05bce128、issue #1064、#1224；`device-samsung-crownlte` initfs hook（MR 6219，偵測 `androidboot.mode=charger`，電量 0 時等 24 秒再 `reboot -ff`）；`linux-samsung-a6lte`（MR 4845，拿掉原廠充電模式判斷）；2026-12-08 再查 pmaports main（`6e7903fa9a`，2026-12-07）除 crownlte 外仍無。 |
| 驗證 | 不適用。 |
| 狀態 | 已確認（調查結論） |
| 原始紀錄 | [docs/25](../25-關機充電調查-2026-12-06.md) 第三、四、七節 |

### BOOT-23 initramfs 關機充電 hook（最終做法）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 同 BOOT-21。 |
| 根因 | 同 BOOT-21。 |
| 解法 | 沿用 crownlte 的機制：devicepkg-dev 把裝置套件的 `initfs-hook.sh` 裝成 `/usr/share/mkinitfs/hooks/00-device-xiaomi-begonia.sh`，在 initramfs 的 splash 之後、掛 rootfs 之前執行。只在 boot_mode 為 8／9 時動作：<br>• plymouth 顯示「Charging NN%」與「Hold the power key to start」，10 秒後關背光（只寫 `bl_power`）。<br>• 短按電源鍵（`iskey KEY_POWER`，每 0.25 秒輪詢）：重新亮屏顯示電量。<br>• 按住電源鍵 2 秒：繼續正常開機（不重開）。<br>• USB／Mains power supply 全部離線連續 3 秒：`poweroff -f`。<br>• 20 秒內找不到任何 USB／Mains power supply：照常開機（避免驅動缺失造成「關機→插電開機→關機」循環）。<br>• 每個決定寫一行 info 等級 `begonia-charging:` 到 kmsg，開機後可用 `dmesg` 查。<br>• 不用 s2idle：插著充電器時省電不是重點，電源鍵與拔線能否喚醒 s2idle 沒驗證過，喚醒失敗會卡住。<br>initramfs 模組（`modules-initfs`）為此加了 `mt6359-auxadc`、`adc-battery-helper`、`generic-adc-battery`、`thermal-generic-adc`、`mt6360_adc`（另有原本的顯示、背光、觸控、按鍵、充電器模組）。逐版問題見 BOOT-24。 |
| 補丁／套件 | device-xiaomi-begonia 7-r20～7-r25（合併為 pmaports `begonia-7.4` `d0b144d46c` 一個提交），repo 匯出 `pmaports-patches/linux-7.4/0025-device-xiaomi-begonia-power-off-charging-in-the-init.patch`。 |
| 上游查證 | pmaports main（`6e7903fa9a`）、crownlte initfs hook、devicepkg-dev、plymouth 26 原始碼。偏離上游原因：上游沒有任何可用機制（BOOT-22），使用者決定自寫。 |
| 驗證 | 使用者在場、接擴充座供電，r20～r25 逐版測：進入充電畫面、短按只亮屏、按住開機、拔線關機、關機後重插回到充電畫面、開機過程短按可切開機文字、r25 一般重開 `running` 無 deferred 警告。換裝前 boot 備份 `local/backups/boot-7.4rc5-r0-d19-20261208.img`（sha256 `5e0fcb99…`）。 |
| 狀態 | 已解決（device 7-r25） |
| 原始紀錄 | [docs/25](../25-關機充電調查-2026-12-06.md) 第七節 |

### BOOT-24 關機充電 r20～r25 逐版問題

| 項目 | 內容 |
| --- | --- |
| 症狀 | r20：boot_mode 8 有偵測到，但 20 秒內沒有充電器 power supply，照設計正常開機；dmesg `mt6360-chg: failed to get battery temperature channel`。r21：熄屏後 unblank，fbcon 把主控台重畫在開機畫面上。r22：改只關背光後，第二次短按電源鍵仍切到開機文字畫面。r23：改好後，繼續開機時電源鍵不再能切換開機文字。r24：initramfs 內 thermal-sensor-charger defer 產生警告。 |
| 根因 | r20：mt6360 充電器 probe 要先拿到電池溫度通道，由 `thermal-generic-adc` 提供，initramfs 沒有它就 defer 到 rootfs。r21：寫 `fb0/blank` 觸發 fbcon unblank 重畫。r22：postmarketos-bootsplash 的 `plymouthd.conf` 設 `XkbExtraEscButton=0x1008ff2a`，電源鍵等於 Esc，會在開機畫面與文字之間切換（plymouth 26 `ply-input-device.c`、`main.c` 的 `toggle_between_splash_and_details`）。r23：VoidSymbol 設定沿用到後續開機。r24：充電器溫度感測器 `mt6360_adc` 不在 initramfs。 |
| 解法 | r21 加 `thermal-generic-adc` 到 initramfs；r22 熄屏改只關背光；r23 充電模式時在 initramfs 的 `/etc/plymouth/plymouthd.conf` 追加 `XkbExtraEscButton=0xffffff`（VoidSymbol；plymouthd.conf 先讀、第一個設定值生效）並重啟 plymouthd；r24 按住開機時等放開電源鍵、還原設定、再重啟 plymouthd（使用者要求開機過程電源鍵照常切換開機文字）；r25 加 `mt6360_adc`、kmsg 改 info 等級。 |
| 補丁／套件 | device-xiaomi-begonia 7-r21～7-r25（同 BOOT-23）。 |
| 上游查證 | plymouth 26 原始碼、postmarketos-bootsplash 設定。 |
| 驗證 | r21 充電器 1.06 s 就 probe、進入充電畫面；r23 短按只亮屏、按住開機正確、拔線關機、重插回到充電畫面；r24 使用者確認開機過程短按可切換開機文字；r25 一般重開 `running`，沒有 deferred 警告。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/25](../25-關機充電調查-2026-12-06.md) 第七節「實機過程」 |

### BOOT-25 關機充電畫面電量跳動；卡住時的還原

| 項目 | 內容 |
| --- | --- |
| 症狀 | 短按時顯示 97、95、94…100%。另需預防 hook 出問題無法開機。 |
| 根因 | `adc-battery-helper` 用電壓與電流推估，initramfs 剛載入還沒累積平均，加上接近充滿時 OCV 曲線平坦，誤差幾個百分點。 |
| 解法 | 電量跳動不處理（要準確需庫侖計，docs/08 未採用）。卡住時：拔掉充電線，長按電源鍵約 4 秒強制關機，再按電源鍵以一般模式（boot_mode 0）開機，hook 不動作；仍不行就 fastboot 刷回 `local/backups/boot-7.4rc5-r0-d19-20261208.img`。 |
| 補丁／套件 | — |
| 上游查證 | — |
| 驗證 | 進系統後連續 30 秒穩定 94%。還原程序文件未記載是否實際演練。 |
| 狀態 | 電量跳動：接受（未解決）；還原：程序已記錄 |
| 原始紀錄 | [docs/25](../25-關機充電調查-2026-12-06.md) 第七節 |

### BOOT-26 從 Linux 重開進 fastboot（reboot-mode）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 要長按「電源＋音量下」才能進 fastboot；`reboot bootloader` 的參數不會傳給 LK。 |
| 根因 | kernel 已開 `REBOOT_MODE`、`SYSCON_REBOOT_MODE`、`NVMEM_REBOOT_MODE=m`，但 DTB 沒有 reboot-mode 節點；LK 以 PMIC RTC `RTC_PDN1` bit 13（Fast Boot）判斷（原廠 `rtc_mark_fast()`）。上游 `syscon-reboot-mode` 不會觸發 RTC 寫入提交（WRTGR）；7.4-rc5 新增的 `mt6397_rtc_spare` nvmem 只開放 `RTC_AL_HOU`～`RTC_AL_MTH` 高位元組，不含 `RTC_PDN1`。 |
| 解法 | `rtc-mt6397` 在節點有 `mode-bootloader` 時 `devm_reboot_mode_register`，寫 `RTC_PDN1`（RTC 基底＋0x2c，MT6358／MT6359 為 0x5b4）再觸發 `WRTGR`，沿用 `mtk_rtc_write_trigger()` 與鎖；DT `&mt6359rtc { mode-bootloader = <0x2000>; };`（7.4 評估起 DT 放 `mt6785-xiaomi-begonia-common.dtsi`）；binding 另一個補丁。7.4 rebase：保留上游 nvmem spare 位元組，再加上 reboot-mode（RTC_PDN1 bit 13，與 nvmem 不重疊）。使用者空間：`/usr/bin/reboot-bootloader`（執行 `systemctl --reboot-argument=bootloader reboot`，非 root 走 sudo），原本手機上的 `/usr/local/bin/fastboot` 因與 android-tools 檔名衝突改名後進主套件（device 7-r12）。`mode-recovery` 刻意不加：原廠註解裡 `RTC_PDN1` bit 4–5 同時涉及 recovery 與恢復原廠設定，未確認前不寫，避免誤觸發清除資料。 |
| 補丁／套件 | 0117-rtc-mt6397-support-reboot-mode-for-begonia-fastboot.patch（7.1 的 0002；最早為 6.16.4-r3 的 `pmaports-patches/0003-linux-postmarketos-mediatek-mt6785-support-reboot-to.patch`）、0133-dt-bindings-mfd-mt6397-allow-reboot-mode-properties-…（7.1 的 0017）；device-xiaomi-begonia 7-r12 `reboot-bootloader`。 |
| 上游查證 | Z01R（SDM845 上游已有 reboot-mode）；MT6895-Mainline PR #24；原廠 MiCode `begonia-r-oss`（`drivers/watchdog/mtk_wdt.c`、`drivers/misc/mediatek/rtc/mt6358/mtk_rtc_hal.c`）；mainline／v7.4-rc5 `rtc-mt6397`。偏離上游原因：上游 nvmem 不含 LK 讀的暫存器。上游化方式（nvmem cell＋`nvmem-reboot-mode`，或直接註冊 reboot-mode＋binding）未定，需先確認 LK 能否改讀 spare 位元組（未確認）、並經使用者同意才送 linux-mediatek。 |
| 驗證 | `sudo reboot bootloader` 約 10 秒進 LK fastboot（Mac 看到 `product: begonia`），`fastboot reboot` 正常回系統（LK 會清旗標）；7.1-r3、r4、7.3（約 7 秒進 fastboot、22 秒回系統）都正常；2026-12-02 root 與一般使用者都能進。7.4 上 fastboot 旗標未單獨記錄測試。docs/16 曾記「`systemctl reboot bootloader` 不行」，原因未記載，實務一律用 `--reboot-argument=bootloader`。 |
| 狀態 | 已解決（未送上游） |
| 原始紀錄 | [docs/04](../04-從Linux重開進fastboot調查-2026-11-30.md) 全文；[docs/05](../05-Linux7.4移植評估-2026-11-30.md)；[docs/06](../06-Linux7.1移植與Wi-Fi-2026-12-01.md)「實機結果」；[docs/12](../12-自寫機制清查-2026-12-01.md)「保留」「寫回套件」；[docs/13](../13-硬體盤點-2026-12-01.md)；[docs/16](../16-交接-2026-12-02.md)「二、環境與連線」；[docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第八節；[docs/27](../27-Linux7.4遷移評估-2026-12-06.md) 第二、三、五節 |

### BOOT-27 cluster-off CPU idle state 導致重開循環

| 項目 | 內容 |
| --- | --- |
| 症狀 | 把 `/cpus/idle-states/cluster-off-l`、`cluster-off-b` 改為 `okay`（`arm,psci-suspend-param = 0x01010001`，與上游 mt8183 同寫法）後，「Redmi 開機畫面 → 黑屏 → Redmi 開機畫面…」重開循環，3 分鐘無網路。ramoops 救回後是空的。 |
| 根因 | 判斷為原廠在這顆 SoC 用 MCDI／SPM 做 cluster 關電，不用 PSCI idle state；原廠 TF-A 對 0x01010001 的 cluster 層級 CPU_SUSPEND 看起來不支援或處理錯（未確認）。SPM 的 0x01010002～0x01010005 也不能加（docs/23 未寫原因）。ramoops 為空的原因未確認（推測在 ramoops 初始化前重置，或 LK 清掉）。 |
| 解法 | 0199 只啟用 cpu-off（`0x00010001`），cluster-off（`0x01010001`，100／200／12500 µs）寫入 DT 但 `status = "disabled"`，不再列為待辦。深入需在 kernel 加早期除錯並多次請使用者 fastboot 救回，成本高、收益只有閒置功耗。 |
| 補丁／套件 | 0199-arm64-dts-mediatek-mt6785-add-PSCI-CPU-idle-states.patch（kernel 7.3.7-r16）。 |
| 上游查證 | 上游 mt8183 寫法；原廠 MCDI 參數；上游沒有 MT6785 cluster idle 實作。 |
| 驗證 | 使用者在場，手機上 `fdtput` 改 status、`mkinitfs` 重建並自動刷 boot。刷前備份 `local/backups/boot-r20-pre-clusteroff.img`（64 MiB，前段 sha256 `50ff3768…` 與 `/boot/boot.img` 相同）。救回：fastboot 刷備份；之後還原 `/boot/dtbs/mediatek/mt6785-xiaomi-begonia-csot.dtb` 並重跑 mkinitfs，boot.img sha256 回到 `50ff3768…`。 |
| 狀態 | 🚫 不做（維持 disabled） |
| 原始紀錄 | [docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) 第三、九節；[docs/24](../24-周邊收尾-2026-12-05.md) 第十一節；[docs/25](../25-關機充電調查-2026-12-06.md) 第六節 |

### BOOT-28 其他開機訊息：查明後不修或只消音

dmesg／journal 清查時查明、決定不修或只消除錯誤訊息的項目，集中在這裡。

| 訊息 | 根因 | 處理 | 狀態 | 原始紀錄 |
| --- | --- | --- | --- | --- |
| `efi: UEFI not found`、`DMI: not present` | 非 UEFI 平台，LK 直接載入 kernel，正常。 | 不修 | 🚫 正常訊息 | [docs/15](../15-dmesg清查-2026-12-01.md)「不修」 |
| `rtc rtc0: invalid alarm value` | RTC 鬧鐘暫存器殘留無效值，下一次設定鬧鐘就覆蓋。 | 不修 | 🚫 正常訊息 | [docs/15](../15-dmesg清查-2026-12-01.md)「不修」 |
| `mtk-socinfo: Failed to get socinfo data`（probe -ENOENT） | 上游驅動沒有 MT6785 的資料，DT 也沒有 efuse cell；需要 G90T 的 efuse 識別值才能補。 | kernel 7.3.7-r16 起讓驅動安靜退出，不再印錯誤；`/sys/devices/soc0` 仍不存在。 | ⚠️ 只消音，見 [NOT-SUPPORTED.md](NOT-SUPPORTED.md) 未解決清單 | [docs/15](../15-dmesg清查-2026-12-01.md)「可再處理」；[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) |
| `systemd: bpf-restrict-fs: Failed to link ... Not supported` | 起初以為是 kernel 沒開 `CONFIG_BPF_LSM`（docs/15）。docs/17 查明：LSM 已含 bpf、BTF 也在，但 arm64 的 `HAVE_DYNAMIC_FTRACE_WITH_CALL_OPS` 依賴 `!CFI`，而 pmOS 強化設定要求 `CFI=y`，沒有 ftrace direct call 就掛不上 BPF LSM 程式。 | 不修。pmaports `kconfigcheck.toml` 已註明 ARM 缺 CFI＋dynamic ftrace（pmaports work item 4411），是所有 arm64 pmOS kernel 的共通問題。 | 🚫 上游共通，不修 | [docs/15](../15-dmesg清查-2026-12-01.md)「可再處理」；[docs/17](../17-參考原廠補齊硬體-2026-12-02.md)「查明不修的 dmesg／journal 項目」 |

### BOOT-29 主控台：login 提示重複、關螢幕後面板又亮起

| 項目 | 內容 |
| --- | --- |
| 症狀 | (1) 文字主控台開機一分鐘內累積 13～19 個 `begonia login:`，之後網路每變動一次（Wi-Fi、USB 網卡、IP）再多一個，沒有「Welcome to Nura!」。(2) 螢幕關著時 `buffyboard` 一重畫（收到 SIGUSR1，或開屏 1 秒內又按關、監看程式剛好送訊號），面板與背光整個亮起，但 `fb0/blank` 仍是 1；此後電源鍵按幾次都關不掉。ZenFone 5Z（同一套腳本）回報的是 (2) 的「只亮面板、背光黑」版本。 |
| 根因 | (1) Alpine 的 `agetty` 2.42.4 沒有 issue.d 支援，預設不讀 `/etc/issue`；比對用的內容永遠是空的，`issue_is_changed()` 每次都回報改變，每個 netlink 位址事件就重印提示（util-linux issue #4306、#4505；master `d380eae906be` 已修，stable/v2.42 還沒有）。(2) buffyboard 重畫、啟動、停止時會 `TIOCSWINSZ` 調整終端機大小，fbcon 透過 `drm_fb_helper_set_par` 重新提交顯示設定，把面板點亮；主控台仍記錄已關，`setterm --blank force` 因此什麼都不做。 |
| 解法 | device 7-r39：(1) `getty@.service.d/begonia-issue-file.conf` 明確指定 `--issue-file /etc/issue`（Alpine 修好後移除）。(2) `console-unblank-watch` 發現「主控台已關、面板卻亮」且在 tty1 時，對 `fb0/blank` 再寫一次 1（寫完多等 1 秒）；`console-power-key` 在這個狀態下也改寫 `fb0/blank`。X／Wayland 占用顯示時核心回 `-EBUSY`，不影響桌面。核心行為屬既有 ABI，留在使用者空間處理。 |
| 補丁／套件 | pmaports `dfe1b67400`，匯出 `pmaports-patches/linux-7.4/0058-device-xiaomi-begonia-login-prompt-and-blank-7-r39.patch`（未建正式套件；手機上是手動放的同內容檔案，getty 設定暫放 `/etc/systemd/system/getty@.service.d/test-issue.conf`，裝正式套件後要刪掉） |
| 驗證 | 2026-12-18，kernel r14＋device 7-r38 加手動修正：網路介面增減 3 輪後 login 仍 1 個；重開機後 1 個（使用者看螢幕確認）。一般開關 8 次、關著時重畫、開屏 0.3 秒後再關 ×5、錯誤狀態下按電源鍵、關螢幕 s2idle ×3 都正確（醒來維持 `dpms Off`、`bl_power 4`）。 |
| 已知限制 | 關著時重啟 buffyboard（套件升級或當掉）會真正解除主控台關閉而亮屏，閒置逾時（300 秒）後自己再關。關螢幕 s2idle 有一次被 `MTK-BTIF ... suspend fail`（藍牙傳輸介面仍有資料）擋下，之後 3 次成功，原因未查。 |
| 狀態 | 已修正（測試版通過，待建正式套件） |
| 原始紀錄 | [docs/35](../35-發布前修正詳述-2026-12-18.md) 第 15 項 |

## 試過但不採用的做法

- **TOPRGU `NONRST_REG2` 設 3 進 fastboot**：把 0x10007024 低 4 位元設 3 後重開，LK 不理會、照常開回系統。begonia 的 LK 看的是 RTC_PDN1，不看這個暫存器（MT6895-Mainline PR #24 的做法不適用）。原值 `0x40002000` 已寫回。（[docs/04](../04-從Linux重開進fastboot調查-2026-11-30.md)）
- **使用者空間經 pwrap 直接寫 PMIC**：用 `/dev/mem` 操作 pwrap WACS 會和 kernel 的 pwrap 存取互相干擾，寫錯 PMIC 暫存器有風險，未實作。（[docs/04](../04-從Linux重開進fastboot調查-2026-11-30.md)）
- **改 kernel 載入位址到 0x40200000＋`nokaslr`＋EL2 timer PPI 12**（r14、r15）：開不了機，見 BOOT-03、BOOT-04。
- **kexec 比較測試**：ATF 需要 SIP 0x212，`kexec -e` 卡死，見 BOOT-05。
- **早期開看門狗的除錯補丁**：無效，已移除（[docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第六節）。
- **lockup／hung task／pseudo-NMI 偵測、不載入 connsys、FW own、bus tracker、`clk_ignore_unused pd_ignore_unused`、kick SPM**：都是 docs/17 自行重置調查的錯誤方向，見 BOOT-11。
- **r3（只加 SMI／GALS 子系統時脈）**：黑屏消失但造成交接閃爍；**r4（`MTK_MMSYS=y`）**：開不了機，需 `clk_ignore_unused`；見 BOOT-08。
- **長期使用 `clk_ignore_unused`**：可修黑屏與閃爍，但會讓所有未用時脈一直開著，改用 simple-framebuffer 精確持有顯示時脈（BOOT-09）。
- **KPOC 方案 1（維持現狀）、方案 2（只顯示等待的最小 hook）**：見 BOOT-22。
- **KPOC 進 s2idle**：喚醒來源沒驗證，失敗會卡住，見 BOOT-23。
- **啟用 cluster-off idle state**：重開循環，見 BOOT-27。

## 未解決與待確認

- **開機畫面交接 100 輪在 7.4 未重跑**（docs/20 的方法）。7.4 只有 10 輪重開、vblank 逾時 0。（[docs/29](../29-Linux7.4上機測試-2026-12-07.md)）
- **黑屏修正的因果確認未做**：使用者同意的確認方法（除錯 kernel 開 `CONFIG_CLOCK_ALLOW_WRITE_DEBUGFS` 手動關 `mm_smi_larb0`／`mm_smi_common` 看是否 100% 重現；`trace_event=clk:clk_disable`；r2＋`clk_ignore_unused` 對照 100 輪；下次失敗讀 larb1 0xd8）都沒執行，因 r5 已同時處理 SMI／larb 與顯示引擎時脈。（[docs/20](../20-開機黑屏-2026-12-03.md) 第四、九節）
- **r5 的交接空檔未解釋**：1.226 s simpledrm 放開 12 個時脈（enable count 歸零）到 DRM 第一次 modeset 之間顯示引擎沒有時脈卻沒卡死，而 r4 在 0.47 s 關同一組時脈會卡死；差異原因未確認。simple-framebuffer 的 stride 是否確認過文件未寫（畫面正常推測正確）。r4 是哪一個時脈造成卡死也未確認。（[docs/20](../20-開機黑屏-2026-12-03.md) 第七～九節）
- **NTP 觸發重置的確切機制**未深究（BOOT-13）。
- **`androidboot.bootreason=lk_crash`** 的原因未確認（BOOT-05）。
- **為什麼 LK 需要空 dtbo**、為什麼 0x40200000 載入位址開不了機、EL2 timer PPI 12 單獨是否可用，皆未確認（BOOT-03、BOOT-04）。
- **reboot-mode 補丁的上游化**方式未定、`mode-recovery` 未加（BOOT-26）。
- **7.4 上 panic 重置保留 pstore** 未專門測（BOOT-17）。
- **開機約 4 小時後 SSH 連不進去、停在 fastboot**（7.1-r5 時一次）：跑約 3 小時 55 分，有人按電源鍵後紀錄中斷、手機停在 fastboot，期間 SSH 連不進但 NetworkManager 連線檢查有 DNS 回應，無 panic 紀錄。原因未確認，之後未再記錄。（[docs/11](../11-已知問題修正-2026-12-01.md)「實機結果」）
- **關機充電電量數字跳動**（BOOT-25）。
- **vmodem 常開的耗電**與 vrf18／vbif28 被關會重置的原因（BOOT-10）。

## 接手提示

- **刷任何 boot 前先備份 boot 分割區**，放 repo `local/backups/`（現有：`boot-r48-20261203.img`、`boot-7.3.7-r0/r1/r3/r3-trace/r5/r13/r15-d16/r16-d16/r17-d17-*.img`、`boot-7.3.7-r19-20261206.img`、`boot-r20-pre-clusteroff.img`、`boot-r20-r19-pre-brightness.img`、`boot-7.3.7-r21-d19-20261207.img`、`boot-7.4rc5-r0-d19-20261208.img`、`boot-7.4rc5-r1-d25-20261208.img` 等，sha256 見各原始紀錄）。7.1 時期另有 `local/backups/boot-7.1-r5-20261201/`、`boot-7.1-r30-20261202/`。
- **救援流程**：開不了機（沒網路）→ 使用者長按「電源＋音量下」進 fastboot，`fastboot flash boot <備份>`。刷回舊 boot 後若 rootfs 模組是新版（`BTF: -22`、Wi-Fi 沒起來）→ 用 USB 網路 ssh 進去 `apk add --allow-untrusted` 對應版本 kernel 套件再重開。Mac 同時接另一台 pmOS 裝置時兩邊 USB 網路都是 172.16.42.2，改用 begonia 介面的 IPv6 link-local 位址。7.4 回 7.3：`apk add --allow-untrusted linux-postmarketos-mediatek-mt6785-7.3.7-r21.apk`（VM `~/.local/var/pmbootstrap/packages/edge/aarch64/`）後重開。（[docs/20](../20-開機黑屏-2026-12-03.md) 第七節；[docs/29](../29-Linux7.4上機測試-2026-12-07.md) 第四、五節）
- **不要改 `deviceinfo_flash_offset_kernel`**；不要加長 cmdline 超過 512 位元組；Image 與模組一定同一次建置。
- **偶發問題至少連續 10 輪**才下結論；開機畫面類問題用 100 輪（docs/20 的 Mac 自動重開腳本：`systemctl reboot` → ssh 讀 dmesg vblank 逾時數、`14008000.ovl` 中斷數）。
- **重置類問題**：先讀 expdb 的 RGU `STA` 判斷是不是看門狗重置；log 用網路串流，不要信 journal 最後一筆時間、也不要信 console-ramoops（可能是 LK 寫回的舊內容）；`/sys/fs/pstore` 的內容會被 systemd-pstore 搬到 `/var/lib/systemd/pstore/`；測 panic 前先 `sync`。
- **看門狗**：不要把 bark 中斷加回 DT；任何改 `mtk_wdt`／TOPRGU 的修改都要重跑「停餵 30 秒重置」與「NTP 開著、閒置 150 秒 × 10 輪」兩個測試。
- **開機畫面交接**：simple-framebuffer 的 `clocks` 清單要和 mediatek-drm 實際用到的引擎時脈一致；改 mmsys／mutex（例如影片解碼 MDP 路由）或 IOMMU 時要重測閃爍與黑屏。LK 會關背光，背光亮不亮不能用來判斷 kernel 狀態。
- **關機充電**：hook 在 `device-xiaomi-begonia` 的 `initfs-hook.sh`，模組清單在 `modules-initfs`；結果看 `dmesg | grep begonia-charging:`。測試需要使用者在場插拔。若之後 pmOS 上游（issue #1224）出現通用機制，應改用上游並移除本 hook。
- **建議下一步**：7.4 上跑 docs/20 的 100 輪交接測試；7.4 上補測 `reboot-bootloader` 與 panic 後 pstore 保留；與使用者確認 reboot-mode 是否送上游。
