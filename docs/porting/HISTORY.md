# 版本時間線

[回移植文件索引](README.md)

依日期列出 kernel 套件 `linux-postmarketos-mediatek-mt6785`、裝置套件 `device-xiaomi-begonia` 與其他自訂套件每個版本（pkgrel）做了什麼、對應哪份文件。補丁編號都註明 kernel 系列（7.1／7.3／7.4 各自編號，見 [KERNEL-MIGRATION](KERNEL-MIGRATION.md) KMIG-06）。文件中找不到內容的版本標「紀錄缺漏」。日期以開發紀錄與 repo 提交日期為準（台灣時間）。

## 現況一覽

| 功能 | 狀態 | 相關補丁／套件 | 最後驗證 |
| --- | --- | --- | --- |
| 目前 kernel | ✅ 可用 | 7.4-r9（實機與發布版 v0.2.1） | 2026-12-23 |
| 目前 device | ✅ 可用 | `device-xiaomi-begonia` 7-r42（v0.2.1） | 2026-12-23 |
| 韌體 | ✅ 可用 | `firmware-xiaomi-begonia` 20260618-r1 | 2026-12-08（r1 內容紀錄缺漏） |
| 其他 | ✅ 可用 | buffybox 3.6.0-r2、postmarketos-ui-buffyboard 4-r2、networkmanager r3、temp/pulseaudio 999917.0-r0（pmaports fork 版號；temp/onboard 已移除，改用 Alpine 1.4.4.6-r0） | 2026-12-11 |

## 硬體與驅動

（不適用；各硬體見子系統頁。）

## 問題與解法

本頁是時間線，不列問題項。下表每列為一個版本。

### 2026-11-30：6.16 基礎、內建 Wi-Fi、重開進 fastboot

| 日期 | 套件 | 版本 | 內容 | 文件 |
| --- | --- | --- | --- | --- |
| 11-30 | kernel | 6.16.4（Nura 原版） | mt6785-mainline/linux 6.16 分支；起點 | [docs/05](../05-Linux7.4移植評估-2026-11-30.md) |
| — | kernel | 6.16.4-r1 | 紀錄缺漏 | — |
| 11-30 | kernel | 6.16.4-r2 | 改用 minorum/linux `3a1ea769`（MR !2 內建 Wi-Fi）、clang `(void)` 補丁、WMT／gen4m／BTIF、`CFG80211_WEXT`、OTG 周邊 config | [docs/03](../03-WiFi與OTG最小整合-2026-11-30.md) |
| 11-30 | firmware | 20260618-r0 | 來源改 firmware MR !1 `33aa9fe1`，新增 `-connectivity` 子套件 | [docs/03](../03-WiFi與OTG最小整合-2026-11-30.md) |
| 11-30 | device | 6-r1 | 相依 connectivity 韌體；`mediatek-wifi` 服務（OpenRC＋systemd） | [docs/03](../03-WiFi與OTG最小整合-2026-11-30.md) |
| 11-30 | device | 6-r2 | NetworkManager `[keyfile] unmanaged-devices`（無效） | [docs/03](../03-WiFi與OTG最小整合-2026-11-30.md) |
| 11-30 | device | 6-r3 | NM `match-device`＋`managed=0` 排除 `wlan1`／`p2p0`／`ap0` | [docs/03](../03-WiFi與OTG最小整合-2026-11-30.md) |
| 11-30 | kernel | 6.16.4-r3 | `rtc-mt6397` reboot-mode（`reboot bootloader` 進 fastboot） | [docs/04](../04-從Linux重開進fastboot調查-2026-11-30.md) |
| 11-30 | — | — | 7.4-rc5 第一次評估（11 衝突、80 錯誤），決定不自行 rebase | [docs/05](../05-Linux7.4移植評估-2026-11-30.md) |

### 2026-12-01：改用 7.1（Dinolek MR !8852）、電池、充電、藍牙、console

| 日期 | 套件 | 版本 | 內容 | 文件 |
| --- | --- | --- | --- | --- |
| 12-01 | kernel | 7.1-r0～r2 | Dinolek 7.1（tag `7.1-r0` `811c3c80`）；r0～r2 無 Wi-Fi；r2 加 vmodem always-on（7.1 系列 0003），5h49m 無重置 | [docs/06](../06-Linux7.1移植與Wi-Fi-2026-12-01.md) |
| 12-01 | kernel | 7.1-r3／r4 | Wi-Fi（0004～0007）、reboot-mode（0002）、vmodem（0003）；OTG、fastboot 驗證；r4 為電量修改前的回退基準 | [docs/06](../06-Linux7.1移植與Wi-Fi-2026-12-01.md)、[docs/08](../08-電池電量-2026-12-01.md) |
| 12-01 | device | 7-r1 | 以 `.wants` 連結啟用服務（只在測試機） | [docs/06](../06-Linux7.1移植與Wi-Fi-2026-12-01.md) |
| 12-01 | device | 7-r2 | preset 啟用、簡化 `mediatek-wifi`、kernel 子套件 `-kernel-csot`／`-kernel-tianma` | [docs/06](../06-Linux7.1移植與Wi-Fi-2026-12-01.md) |
| 12-01 | kernel | 7.1-r5 | 電池電量：0008（AUXADC scale、VBAT 遮罩、IBAT）、0009（generic-adc-battery 接 helper）、0010（電池 DT）、`GENERIC_ADC_BATTERY=m` | [docs/08](../08-電池電量-2026-12-01.md) |
| 12-01 | kernel | 7.1-r6 | 充電：0011（mt6360 AICR／ICHG／CV）、0012（helper 看充電器 Full）；未裝機 | [docs/09](../09-充電電流-2026-12-01.md) |
| 12-01 | kernel | 7.1-r7 | 藍牙：0013 `btmtk_wmt`；未裝機 | [docs/10](../10-藍牙-2026-12-01.md) |
| 12-01 | kernel | 7.1-r8 | 0014（wmt_drv 卸載／錯誤路徑）、0015（consys syscore）、0016（mt6360 binding）、0017（rtc reboot-mode binding）；實機發現 ICHG 未套用、`rmmod wlan_gen4m` oops | [docs/11](../11-已知問題修正-2026-12-01.md) |
| 12-01 | kernel | 7.1-r9 | 0011 自行呼叫 `power_supply_get_battery_info()`，ICHG 1.8 A 生效 | [docs/09](../09-充電電流-2026-12-01.md)、[docs/11](../11-已知問題修正-2026-12-01.md) |
| 12-01 | kernel | 7.1-r10 | 0013 加 `HCI_QUIRK_BROKEN_LOCAL_EXT_FEATURES_PAGE_2`，BlueZ 可用 | [docs/10](../10-藍牙-2026-12-01.md) |
| 12-01 | kernel | 7.1-r11 | 0018（backport linux-next `dfadc8ba7d2d` mtk-smi larb） | [docs/11](../11-已知問題修正-2026-12-01.md) |
| 12-01 | kernel | 7.1-r12 | 0013 補 Supported Commands LE 位元，掃描／BLE 配對可用 | [docs/10](../10-藍牙-2026-12-01.md) |
| — | kernel | 7.1-r13 | 紀錄缺漏 | — |
| 12-01 | kernel | 7.1-r14 | 0013 視韌體預設位址為無效＋每次 open 重跑 setup；0019 WMT 初始化即註冊 BTIF | [docs/10](../10-藍牙-2026-12-01.md) |
| 12-01 | device | 7-r3 | 試 `modules-load.conf` 載入 btmtk_wmt（失敗：CONN 斷電後無法上電） | [docs/10](../10-藍牙-2026-12-01.md)、[docs/11](../11-已知問題修正-2026-12-01.md) |
| 12-01 | device | 7-r4 | 相依 `bootmac`；`mediatek-wifi` 在 Wi-Fi 打開後 `modprobe btmtk_wmt` | [docs/10](../10-藍牙-2026-12-01.md) |
| 12-01 | kernel | 7.1-r15～r17 | 0020（consys runtime PM、gen4m AXI runtime PM）、0021（CONN `KEEP_DEFAULT_OFF`）、0022（關 Wi-Fi 時中止掃描） | [docs/11](../11-已知問題修正-2026-12-01.md) |
| 12-01 | device | 7-r5 | 藍牙改回 `modules-load.conf` | [docs/11](../11-已知問題修正-2026-12-01.md) |
| 12-01 | buffybox | 3.6.0-r1 | 新增 `buffyboard-systemd` 子套件（含 `pkill` 補丁） | [docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)、[docs/12](../12-自寫機制清查-2026-12-01.md) |
| 12-01 | ui-buffyboard | 4-r1 | 移除 `PIDFile=`、安裝 getty drop-in、啟動 2 秒後送 SIGUSR1 | [docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)、[docs/11](../11-已知問題修正-2026-12-01.md) |
| 12-01 | ui-buffyboard | 4-r2 | 移除 getty drop-in 複本（改由 buffybox 子套件提供） | [docs/12](../12-自寫機制清查-2026-12-01.md) |
| — | kernel | 7.1-r18 | 紀錄缺漏 | — |
| 12-01 | kernel | 7.1-r19／r20 | LVTS 溫度：r19 zone 建立但 `-ENODATA`；r20 補命令表後換算時 NULL 解參考 | [docs/13](../13-硬體盤點-2026-12-01.md) |
| 12-01 | kernel | 7.1-r21 | LVTS 補 `.ops`，8 個 zone 正常；0008 改 backport 上游 `3032c3811a8b`，自有部分縮成新 0009（**7.1 補丁重排**）；核心字型 TER16x32；OTG 回歸通過 | [docs/12](../12-自寫機制清查-2026-12-01.md)、[docs/13](../13-硬體盤點-2026-12-01.md) |
| — | device | 7-r6 | 紀錄缺漏 | — |
| 12-01 | device | 7-r7 | OpenRC 移到 `-openrc` 子套件；cmdline `fbcon=font:TER16x32`、`consoleblank=300` | [docs/12](../12-自寫機制清查-2026-12-01.md) |
| — | kernel | 7.1-r22 | 紀錄缺漏 | — |
| 12-01 | kernel | 7.1-r23 | `PSTORE_RAM=y`、`PSTORE_CONSOLE=y` | [docs/13](../13-硬體盤點-2026-12-01.md) |
| 12-01 | kernel | 7.1-r24 | DDR reserve 實驗版（看門狗逾時會保留 DRAM） | [docs/13](../13-硬體盤點-2026-12-01.md) |
| 12-01 | kernel | 7.1-r25 | 0027 `mtk_wdt` DDR reserve（panic 後保留 pstore）；Wi-Fi 換鑰問題在此版重現 | [docs/13](../13-硬體盤點-2026-12-01.md)、[docs/14](../14-已知問題第二輪-2026-12-01.md) |
| — | kernel | 7.1-r26 | 紀錄缺漏 | — |
| 12-01 | kernel | 7.1-r27 | 0028 gen4m 依 key index 記錄廣播 PN（換鑰後外部連不進來的修正）、0029 ratelimit 包 pr_debug、0030 ti-lmu 固定編號（背光 `lm36274-backlight.0`）；`console-local` 移除 | [docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)、[docs/14](../14-已知問題第二輪-2026-12-01.md)、[docs/15](../15-dmesg清查-2026-12-01.md) |
| 12-01 | kernel | 7.1-r28 | 驗證亮度還原；dmesg 清查來源（warn/err 223 行） | [docs/14](../14-已知問題第二輪-2026-12-01.md)、[docs/15](../15-dmesg清查-2026-12-01.md) |
| 12-01 | device | 7-r8 | cmdline `fw_devlink.sync_state=timeout` | [docs/14](../14-已知問題第二輪-2026-12-01.md)、[docs/15](../15-dmesg清查-2026-12-01.md) |
| 12-01 | kernel | 7.1-r29 | 0031 電源域加子系統時脈（ISP／VDEC／VENC 可關） | [docs/14](../14-已知問題第二輪-2026-12-01.md) |
| 12-01 | buffybox | 3.6.0-r2 | 熄屏觸控只喚醒不打字 | [docs/14](../14-已知問題第二輪-2026-12-01.md)、[docs/16](../16-交接-2026-12-02.md) |

### 2026-12-02：dmesg 清理、開機重置、音效（7.1-r30～r43）

| 日期 | 套件 | 版本 | 內容 | 文件 |
| --- | --- | --- | --- | --- |
| 12-02 | kernel | 7.1-r30 | 0032～0037（WMT／gen4m 日誌等級、already powered on 競態）；warn/err 65 行；救援映像 `boot-7.1-r30-20261202` | [docs/15](../15-dmesg清查-2026-12-01.md) |
| 12-02 | device | 7-r9 | cmdline `mem_sleep_default=s2idle`（deep 休眠醒不來） | [docs/14](../14-已知問題第二輪-2026-12-01.md) |
| 12-02 | kernel | 7.1-r31／r32 | 測試版：lk-splash 放 `/reserved-memory`，無限重開（未提交） | [docs/15](../15-dmesg清查-2026-12-01.md) |
| 12-02 | kernel | 7.1-r33 | 測試版：節點移根節點，`mtk_iommu_iova_to_phys()` oops（未提交） | [docs/15](../15-dmesg清查-2026-12-01.md) |
| 12-02 | kernel | 7.1-r34 | 0038（iommu resv regions＋NULL 檢查）、0039（lk-splash DT）；iommu 錯誤 0 | [docs/15](../15-dmesg清查-2026-12-01.md) |
| 12-02 | kernel | 7.1-r35 | 0040 vapu `regulator-always-on`；只測 5 輪漏掉 vsram_md | [docs/15](../15-dmesg清查-2026-12-01.md)、[docs/16](../16-交接-2026-12-02.md) |
| 12-02 | kernel | 7.1-r36 | 0041 vsram_md `regulator-always-on`；10 次重開正常 | [docs/15](../15-dmesg清查-2026-12-01.md)、[docs/16](../16-交接-2026-12-02.md) |
| 12-02 | kernel | 7.1-r37 | 0042 SD 卡偵測極性、0043 supply 接線（觸控、磁力計、面板） | [docs/17](../17-參考原廠補齊硬體-2026-12-02.md) |
| 12-02 | kernel | 7.1-r38 | 0044～0046 MT6785 AFE、`mt6785-mt6359` 機器驅動、DT | [docs/17](../17-參考原廠補齊硬體-2026-12-02.md) |
| 12-02 | kernel | 7.1-r39 | 0047 vaud18 常開 | [docs/17](../17-參考原廠補齊硬體-2026-12-02.md) |
| 12-02 | kernel | 7.1-r40 | 0048、0049 accdet 耳機偵測；0050 vrf18 常開；0051～0053 TFA9874 喇叭功放 | [docs/17](../17-參考原廠補齊硬體-2026-12-02.md) |
| 12-02 | kernel | 7.1-r41 | 開機自動載入音效；warn/err 38 行 | [docs/16](../16-交接-2026-12-02.md)、[docs/17](../17-參考原廠補齊硬體-2026-12-02.md) |
| 12-02 | kernel | 7.1-r42 | vbif28 常開，MT6359 已無會被關的 LDO；23 輪 0 次重置 | [docs/16](../16-交接-2026-12-02.md)、[docs/17](../17-參考原廠補齊硬體-2026-12-02.md) |
| 12-02 | kernel | 7.1-r43 | 0056 MT6359 mic-type DCC（麥克風錄音）；最後一個正式 7.1，也是 7.3 分支的起點（`2312ad87da`） | [docs/17](../17-參考原廠補齊硬體-2026-12-02.md) |
| 12-02～03 | kernel | 7.1-r44～r48 | 自行重置除錯版（lockup 偵測、pseudo-NMI、補丁 9996～9998）；未提交，已清除 | [docs/17](../17-參考原廠補齊硬體-2026-12-02.md)、[docs/18](../18-Linux7.3-rebase-2026-12-03.md) |

### 2026-12-03：rebase 到 7.3.7、7.1 停止維護

| 日期 | 套件 | 版本 | 內容 | 文件 |
| --- | --- | --- | --- | --- |
| 12-03 | kernel | 7.3.7-r0 | rebase 到 v7.3.7，175 個補丁；UFS 1 lane、nt36672a `prepare_prev_first`、i2c5 括號 | [docs/18](../18-Linux7.3-rebase-2026-12-03.md) |
| 12-03 | kernel | 7.3.7-r1 | 0176 移除看門狗 bark 中斷（閒置自行重置的根因） | [docs/18](../18-Linux7.3-rebase-2026-12-03.md) |
| 12-03 | kernel | 7.3.7-r2 | 開 `BT_RFCOMM`、`BT_RFCOMM_TTY`、`BT_BNEP` | [docs/19](../19-音效UCM-2026-12-03.md) |
| 12-03 | device | 7-r10 | ALSA UCM（`device-files/ucm-begonia/`）、相依 `alsa-ucm-conf` | [docs/19](../19-音效UCM-2026-12-03.md) |
| 12-03 | kernel | 7.1 系列 | 停止維護（使用者決定） | [docs/18](../18-Linux7.3-rebase-2026-12-03.md) |

### 2026-12-04：開機畫面交接、電池溫度、手動修正寫回

| 日期 | 套件 | 版本 | 內容 | 文件 |
| --- | --- | --- | --- | --- |
| 12-04 | kernel | 7.3.7-r3 | 0177 SMI／GALS 時脈加入 MM 電源域（黑屏 0/100，但有交接閃爍）；未單獨提交 | [docs/20](../20-開機黑屏-2026-12-03.md) |
| 12-04 | kernel | 7.3.7-r4 | `MTK_MMSYS=y`、`MTK_CMDQ=y`：無法開機（未提交） | [docs/20](../20-開機黑屏-2026-12-03.md) |
| 12-04 | kernel | 7.3.7-r5 | 0178 simple-framebuffer＋`DRM_SIMPLEDRM=y`（黑屏與閃爍 0/100） | [docs/20](../20-開機黑屏-2026-12-03.md) |
| 12-04 | device | 7-r11 | `-x11` 子套件（DRM 卡號互換後 Xorg 用 card1） | [docs/20](../20-開機黑屏-2026-12-03.md) |
| 12-04 | kernel | 7.3.7-r6 | 電池溫度（BATON NTC 經 `generic-adc-thermal`） | [docs/14](../14-已知問題第二輪-2026-12-01.md) |
| 12-04 | kernel | 7.3.7-r7 | 0180、0181 電池溫度 0～50 °C 外停止充電 | [docs/14](../14-已知問題第二輪-2026-12-01.md) |
| 12-04 | kernel | 7.3.7-r8 | 0182 電池溫度 45 °C 降頻 | [docs/14](../14-已知問題第二輪-2026-12-01.md) |
| 12-04 | device | 7-r12 | 手機手動修正寫回套件（watchdog、`reboot-bootloader`、`-buffyboard` 子套件） | [docs/12](../12-自寫機制清查-2026-12-01.md) |
| 12-04 | kernel | 7.3.7-r9 | 第一版熄屏（0183／0184），第一次熄屏整機卡死 | [docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) |
| — | kernel | 7.3.7-r10、r11 | 紀錄缺漏（推測為 r9→r12 的熄屏中間版本，未確認） | — |

### 2026-12-05：熄屏省電、cpuidle、光感、周邊收尾

| 日期 | 套件 | 版本 | 內容 | 文件 |
| --- | --- | --- | --- | --- |
| 12-05 | kernel | 7.3.7-r12 | 加入 0195／0196（DSI 中斷迴圈），DPMS 10 輪正常 | [docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) |
| 12-05 | kernel | 7.3.7-r13 | r14／r15 失敗後的救援基準 | [docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) |
| 12-05 | kernel | 7.3.7-r14 | 試載入位址 0x40200000＋`nokaslr`＋EL2 timer PPI 12：開不了機，退回 | [docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) |
| 12-05 | kernel | 7.3.7-r15 | 只留載入位址＋`nokaslr`：開不了機；到場測試時的 r15＝r13 程式碼 | [docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) |
| — | device | 7-r13～r15 | 紀錄缺漏（r14／r15 的載入位址改動應在 device 的 deviceinfo，對應 device 版本未記錄） | — |
| 12-05 | kernel | 7.3.7-r16 | 0183～0200（熄屏關電源域、周邊省電、cpuidle、開機訊息、stk3310 data-ready、resolved core dump）、0192 GPU 只留 16 個 OPP；X DPMS vblank 逾時修正 | [docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md)、[docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)、[docs/24](../24-周邊收尾-2026-12-05.md) |
| 12-05 | device | 7-r16 | 載入位址改回 `0x00008000`、拿掉 `nokaslr` 與 `fw_devlink.sync_state=timeout`；USB runtime PM、Wi-Fi 省電設定 | [docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) |
| 12-05 | networkmanager | r3 | nm-initrd-generator 改用 POSIX sh | [docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) |
| 12-05 | kernel | 7.3.7-r17 | 0201、0202、`TSL2591=m`（光感改用 0x39 的 TSL2591 相容晶片） | [docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) |
| 12-05 | device | 7-r17 | `99-begonia-iio-sensor-proxy.rules`（光感由 tsl2591 提供） | [docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) |
| 12-05 | kernel | 7.3.7-r18 | 0203／0204 MT6785 AUXADC、0205 mt6360 TEMP_JC、0206 WMT 溫度、0207 五個 thermal zone、0208 AK09918 scale、0209 距離門檻 | [docs/24](../24-周邊收尾-2026-12-05.md) |
| 12-05 | kernel | 7.3.7-r19 | 0210 accdet 按鍵、0211～0213 MT6359 PMIC 溫度、0214 開 I2C8（SMB1351） | [docs/24](../24-周邊收尾-2026-12-05.md) |
| 12-05 | temp/pulseaudio | 17.0-r99 | 修登出時中止（UPower 後端 free）、makedepends、`!check` | [docs/24](../24-周邊收尾-2026-12-05.md) |
| 12-05 | temp/onboard | 1.4.4.5-r99 | 帶入上游 `41c4def990`（udev 事件 GIL） | [docs/24](../24-周邊收尾-2026-12-05.md) |

### 2026-12-06：真正關機、關機充電調查、Z01R 比對

| 日期 | 套件 | 版本 | 內容 | 文件 |
| --- | --- | --- | --- | --- |
| 12-06 | device | 7-r18 | keyd 長按電源鍵 4 秒關機 | [docs/07](../07-console電源鍵熄屏字型-2026-12-01.md) |
| 12-06 | kernel | 7.3.7-r20 | 0215～0217 MT6359 PWRHOLD，`poweroff` 真正斷電；KPOC、cluster-off 調查基準 | [docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)、[docs/25](../25-關機充電調查-2026-12-06.md) |
| 12-06 | device | 7-r19 | `-xfce4` 子套件（自動旋轉＋觸控對齊）、`90-begonia-recovery.conf`（`panic=10`、`panic_on_oops=1`） | [docs/26](../26-Z01R修正比對-2026-12-06.md) |
| 12-06 | buffybox | 3.6.0-r3 | 試帶入 Z01R 補丁，**撤回**（維持 r2；殘留 apk 已移出本機套件庫，見 [BUILD-ENV](BUILD-ENV.md) ENV-07） | [docs/26](../26-Z01R修正比對-2026-12-06.md) |
| 12-06 | — | — | 7.4 遷移評估：218 個提交模擬，8 處實際衝突 | [docs/27](../27-Linux7.4遷移評估-2026-12-06.md) |

### 2026-12-07：開機亮度、7.4 上機

| 日期 | 套件 | 版本 | 內容 | 文件 |
| --- | --- | --- | --- | --- |
| 12-07 | kernel | 7.3.7-r21 | 0218 預設亮度 800→1503；7.3 系列最後一版 | [docs/28](../28-開機亮度-2026-12-07.md) |
| 12-07 | kernel（VM 分支） | `begonia-7.4` | v7.4-rc5＋220 提交（218＋0218＋gen4m `04b2312f78`），編譯 0 錯誤 | [docs/27](../27-Linux7.4遷移評估-2026-12-06.md) |
| 12-07 | kernel | 7.4_rc5-r0 | 首個 7.4 套件：torvalds snapshot、0001～0219、Rust binder、1205 模組；回歸與在場測試全數通過 | [docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### 2026-12-08：關機充電、7.4 修正、發布

| 日期 | 套件 | 版本 | 內容 | 文件 |
| --- | --- | --- | --- | --- |
| 12-08 | device | 7-r20 | initramfs 關機充電 hook 初版（boot_mode 8 偵測到，但充電器 20 秒內未 probe） | [docs/25](../25-關機充電調查-2026-12-06.md) 第七節 |
| 12-08 | device | 7-r21 | initramfs 加 `thermal-generic-adc`，充電器 1.06 s probe | [docs/25](../25-關機充電調查-2026-12-06.md) |
| 12-08 | device | 7-r22 | 熄屏改只關背光 | [docs/25](../25-關機充電調查-2026-12-06.md) |
| 12-08 | device | 7-r23 | 充電中 plymouth 電源鍵改 VoidSymbol | [docs/25](../25-關機充電調查-2026-12-06.md) |
| 12-08 | device | 7-r24 | 繼續開機時還原 plymouth 設定 | [docs/25](../25-關機充電調查-2026-12-06.md) |
| 12-08 | device | 7-r25 | initramfs 加 `mt6360_adc`、kmsg 改 info；r20～r25 合併為 pmaports `d0b144d46c`；在場測試通過 | [docs/25](../25-關機充電調查-2026-12-06.md) |
| 12-08 | kernel | 7.4_rc5-r1 | 0220 磁力計 mount-matrix、0221 MT6359 dmic-mode | [docs/29](../29-Linux7.4上機測試-2026-12-07.md) |
| 12-08 | kernel | 7.4_rc5-r2 | 0222 novatek 觸控先等韌體開機再開中斷；在場測試通過 | [docs/29](../29-Linux7.4上機測試-2026-12-07.md) |
| 12-08 | kernel | 7.4_rc5-r3 | config 補齊 `pmbootstrap kconfig check` 的 9 項（nftables netdev／fib、ISO9660、JOLIET、BLK_DEV_SR、lockdown LSM、LSM 字串），連帶開 `MODULE_SIG`（未強制）；實機驗證未記錄 | [KERNEL-MIGRATION](KERNEL-MIGRATION.md) KMIG-22 |
| 12-08 | firmware | 20260618-r1 | 紀錄缺漏（發布分支 `db95731237`「update firmware」，內容未記錄） | — |
| 12-08 | （發布） | — | VM pmaports `begonia-release`：8 個整理過的提交（firmware、kernel、device、buffybox、ui-buffyboard、networkmanager、temp/pulseaudio、temp/onboard）；README 發布說明 | [BUILD.md](../BUILD.md)、[RELEASE.md](../RELEASE.md) |
| 12-09 | kernel | 7.4_rc5-r4 | 0223 WMT 沒建 connsys 日誌路徑時不送 UTC 同步（開機 3 行 err 與每小時警告消失）；0224 MT6785 不宣告 UFS inline crypto（`crypto enable failed` 消失）；實機驗證通過 | [CONNECTIVITY](CONNECTIVITY.md) WIFI-20、[USB-STORAGE](USB-STORAGE.md) STOR-03 |
| 12-09 | device | 7-r26 | UCM 新增聽筒 `Earpiece`；在場測試聲音清楚 | [AUDIO](AUDIO.md) AUD-20 |
| 12-09 | （發布） | v0.1.0 | 預製映像（kernel r4、device r26）；修正映像腳本（sparse、loop、avbtool、首次開機 rootfs 擴展）；CSOT 刷測通過 | [docs/29](../29-Linux7.4上機測試-2026-12-07.md)、[RELEASE.md](../RELEASE.md) |
| 12-09 | temp/onboard | 移除 | 上游 v1.4.4-6／Alpine 1.4.4.6-r0 已含 GIL 修正；pmaports `6bfc00da38` | [USERSPACE](USERSPACE.md) UI-15 |
| 12-10 | device-xiaomi-begonia | 7-r27 | 登入提示（nmtui、更新指令）；新增 `begonia-upgrade` 更新 `@begonia` 套件；pmaports `bef61147ea` | [USERSPACE](USERSPACE.md) UI-21 |
| 12-10 | device-xiaomi-begonia | 7-r28 | `begonia-upgrade` 只替本專案套件加標籤；v0.1.0 的 PulseAudio r99 換回官方版、藍牙模組換成修補檔 | [USERSPACE](USERSPACE.md) UI-21、[docs/30](../30-套件庫標籤與修正包更新-2026-12-09.md) |
| 12-10 | temp/pulseaudio | 17.0-r12 | 版號由 r99 改為官方 ＋ 1；修補套件（PulseAudio、NetworkManager r3、buffybox r2、ui-buffyboard r2）移出 `@begonia` 索引，改以單獨檔案發布在 `apk/patches/` | [docs/30](../30-套件庫標籤與修正包更新-2026-12-09.md) |
| 12-11 | device-xiaomi-begonia | 7-r29 | 套件庫改為不加標籤，網址與公鑰由套件放在 `/usr/lib/apk/`（同 `postmarketos-repo-nightly`）；`begonia-upgrade` 改為轉換 v0.1.0 的標籤設定；`-xfce4` 拿掉 install_if（自動旋轉維持選裝） | [USERSPACE](USERSPACE.md) UI-21、[docs/30](../30-套件庫標籤與修正包更新-2026-12-09.md) |
| 12-11 | temp/pulseaudio | 999917.0-r0 | 照 pmaports fork 慣例改用 `9999` 前綴版號；修補套件回到套件庫，官方更新時要重新編譯 | [docs/30](../30-套件庫標籤與修正包更新-2026-12-09.md) |
| 12-11 | （發布） | v0.1.1 | 預製映像（kernel r4、device r29、PulseAudio 999917.0-r0）；套件庫由裝置套件設定、不加標籤。CSOT 刷測：rootfs 擴展到 50.2G、`apk update` 讀到套件庫、`apk upgrade -s` 無變動、裝 Xfce 自動帶入 `-x11` 與 `pulseaudio-utils-x11`、LightDM 登入畫面正常 | [RELEASE](../RELEASE.md) |
| 12-11 | linux-postmarketos-mediatek-mt6785 | 7.4_rc5-r5（v0.1.2） | 無韌體影片解碼器（masterxq 移植，補丁 0225～0231）；v0.1.2 發布 | [docs/31](../31-影片硬體解碼上機-2026-12-11.md) |
| 12-12 | temp/libva-v4l2_request | 99991.2_git20261205-r1（v0.1.2） | masterxq 的 MM21 fork，mpv VA-API 可用；零複製需要 temp/mesa；v0.1.2 發布 | [docs/31](../31-影片硬體解碼上機-2026-12-11.md) |
| 12-12 | temp/mesa | 999926.3.2-r0（v0.1.2） | Alpine mesa 26.3.2-r0 加 Panfrost 修正（MTK tiled 解 tile 的遞迴與 Bifrost 尺寸），mpv 零複製可用；v0.1.2 發布 | [docs/31](../31-影片硬體解碼上機-2026-12-11.md) |
| 12-12 | device-xiaomi-begonia | 7-r30（v0.1.2） | 新增 `-mpv` 子套件：`/etc/mpv/mpv.conf` 設 `hwdec=vaapi`、`profile=fast`（隨 mpv＋libva-v4l2_request 自動安裝）；1440p30 由掉 527/600 幀變 0 掉幀；v0.1.2 發布 | [docs/31](../31-影片硬體解碼上機-2026-12-11.md) |
| 12-12 | device-xiaomi-begonia | 7-r31（v0.1.2） | `-mpv` 子套件另裝 `/etc/xdg/mimeapps.list`：影片預設用 mpv（Parole 在 1440p 只有 11～17 fps）；v0.1.2 發布 | [docs/31](../31-影片硬體解碼上機-2026-12-11.md) |
| 12-12 | linux-postmarketos-mediatek-mt6785 | 7.4_rc5-r6（v0.1.2） | `CONFIG_NLS_UTF8=y`：CIFS 可用 `iocharset=utf8` 讀中文檔名，Wi-Fi 下讀 NAS 29.5 MB/s（gvfs 只有 2.6～3.7 MB/s）；v0.1.2 發布 | [docs/31](../31-影片硬體解碼上機-2026-12-11.md) |
| 12-12 | （發布） | v0.1.2 | 預製映像（kernel 7.4_rc5-r6、device 7-r31、Mesa 999926.3.2-r0、libva-v4l2_request 99991.2_git20261205-r1）：影片硬體解碼、mpv 預設硬解、CIFS UTF-8。套件已在 CSOT 實機以 apk 升級驗證；**映像本身未刷測**（使用者決定直接發布），映像腳本的 checksum、套件庫設定、e2fsck 檢查通過 | [RELEASE](../RELEASE.md)、[docs/31](../31-影片硬體解碼上機-2026-12-11.md) |
| 12-12 | device-xiaomi-begonia | 7-r32（v0.1.3） | 相依 `cifs-utils`：網路芳鄰一律用 kernel CIFS 掛載（gvfs 約 3 MB/s、CIFS 29.5 MB/s）；實機驗證移除後重裝會自動帶回 `mount.cifs` | [CONNECTIVITY NET-07](CONNECTIVITY.md) |
| 12-12 | linux-postmarketos-mediatek-mt6785 | 7.4_rc5-r7（v0.1.3） | 0232：backport 上游「rust: bindgen: Preserve sched_statistics alignment」，修正 Rust binder mmap 一律 EINVAL；Waydroid 可用（測試機搭配 Plasma Mobile 驗證） | [docs/32](../32-Plasma-Mobile與Waydroid-2026-12-12.md) |
| 12-12 | device-xiaomi-begonia | 7-r33（v0.1.3） | `console-power-key`：有 logind `handle-power-key` 鎖的 Wayland 桌面（Plasma Mobile 等）由 keyd 虛擬鍵盤轉交 KEY_POWER；文字主控台、Xfce 不變 | [INPUT-SENSORS KEY-04b](INPUT-SENSORS.md) |
| 12-13 | device-xiaomi-begonia | 7-r34（v0.1.3） | 關機充電時長按電源鍵改為 `reboot -f`（原本在充電模式 kernel 內繼續開機，裝置樹留著 `androidboot.mode=charger`，Waydroid 的 Android init 只跑 charger）；實機確認重開為 `mode=normal`；pmaports `0f67484a59` | [docs/32](../32-Plasma-Mobile與Waydroid-2026-12-12.md) 第 11 節 |
| 12-13 | device-xiaomi-begonia | 7-r35（v0.1.3） | Xfce 自動轉向改為可開關、預設關閉（`begonia-autorotate on|off|status`，比照 Z01R board-profile 1-r5）；觸控對齊一直執行；實機測試正常；pmaports `ca0ed0ddcb` | [USERSPACE](USERSPACE.md) UI-14 |
| 12-13 | device-xiaomi-begonia | 7-r36（v0.1.3） | 系統日誌預設只存記憶體（`Storage=volatile`、`RuntimeMaxUse=32M`），新增 `begonia-persistent-log on|off|status`；寫 1 行日誌由 10～21 MB 降到與待機相同；比照 Z01R 14-r53；pmaports `93b7b3ac4f` | [USERSPACE](USERSPACE.md) UI-22 |
| 12-13 | （發布） | v0.1.3 | 預製映像（kernel 7.4_rc5-r7、device 7-r36）。CSOT 刷測：rootfs 擴展到 50.2G、無失敗服務、日誌存記憶體、Wi-Fi、`apk update` 讀到套件庫、`apk upgrade -s` 無變動；`begonia/kernel` 加上 0232 的 commit | [RELEASE](../RELEASE.md) |
| 12-15 | linux-postmarketos-mediatek-mt6785 | 7.4_rc5-r8（實驗，未發布） | 無韌體影片編碼器（masterxq 移植，補丁 0233～0237）：H.264／HEVC 720p／1080p 實機驗證，1080p 20/20；4K 不可用；pmaports 分支 `begonia-venc` 461d59c7f1 | [docs/33](../33-影片硬體編碼上機-2026-12-15.md) |
| 12-16 | temp/libva-v4l2_request | 99991.2_git20261205-r2（未發布） | 解碼前匯出的畫面直接綁定真正的解碼緩衝區：Chromium 159 硬解畫面由全綠變正確（H.264／HEVC／VP9、YouTube VP9 720p60）；ffmpeg MD5 不變；pmaports 分支 `begonia-libva-export` 658527f899 | [docs/31](../31-影片硬體解碼上機-2026-12-11.md)「Chromium」 |
| 12-16 | temp/libva-v4l2_request | 99991.2_git20261205-r3（未發布） | 取代 r2：多支影片同播時 r2 仍全綠。改為解碼器直接寫入已匯出的緩衝區（DMABUF 匯入）；同播、換片、中途換解析度以畫面內容驗證；pmaports 分支 `begonia-libva-export` ab45d90a76 | [docs/31](../31-影片硬體解碼上機-2026-12-11.md)「Chromium」 |
| 12-16 | temp/mesa | 999926.3.2-r1（未發布） | Chromium 硬解時重複顯示最初不到一秒的畫面：重用的 MM21 緩衝區沒有重新轉換。綁定貼圖時更新；以幀編號影片驗證；pmaports 分支 `begonia-libva-export` 3861a8d289 | [docs/31](../31-影片硬體解碼上機-2026-12-11.md)「Chromium」 |
| 12-16 | linux-postmarketos-mediatek-mt6785 | 7.4_rc5-r9（未發布） | 電池溫度分段降流與停充、9 V 2 A PD、ICHG 2.5 A（補丁 0238～0242，含 r8 編碼器）；溫度分段與 9 V（最高 2.35 A）已實測；pmaports 分支 `begonia-charge` a18638bd9c | [docs/34](../34-分段溫度保護與9V快充-2026-12-16.md) |
| 12-16 | linux-postmarketos-mediatek-mt6785 | 7.4_rc5-r10（未發布） | 編碼器輸出緩衝區溢位不再印 err、重編次數減半（補丁 0243、0244）；pmaports 分支 `begonia-charge` 28902d8498 | [docs/33](../33-影片硬體編碼上機-2026-12-15.md)「注意事項」 |
| 12-17 | linux-postmarketos-mediatek-mt6785 | 7.4_rc5-r11（未發布） | 電量計內阻不低於設計值（0245）、OTG 要求 host 時保持控制器運作（0246）；pmaports 分支 `begonia-charge` 4460353976 | [docs/34](../34-分段溫度保護與9V快充-2026-12-16.md) |
| 12-17 | linux-postmarketos-mediatek-mt6785 | 7.4_rc5-r12（未發布） | 由 USB 控制器辨識標準充電器，5 V 輸入上限 500 mA → 1.5 A（0247～0250）；pmaports 分支 `begonia-charge` 25a272f7bd | [docs/34](../34-分段溫度保護與9V快充-2026-12-16.md) |
| 12-17 | device-xiaomi-begonia | 7-r37（未發布） | 有線網卡保留原廠 MAC，修正部分 `cdc_ether` 網卡拿不到 IPv4；pmaports 分支 `begonia-charge` ea59e6f527 | [CONNECTIVITY](CONNECTIVITY.md) NET-08 |
| 12-17 | device-xiaomi-begonia | 7-r38（未發布） | usb-signaller 不設預設模式，USB 角色跟著 Type-C；補丁 0056，pmaports `begonia-charge` 01989322b9（同時併入 libva r3、mesa r1） | [USB-STORAGE](USB-STORAGE.md) USB-14 |
| 12-17 | linux-postmarketos-mediatek-mt6785 | 7.4_rc5-r14（未發布） | 核心訊息清理：0252 解碼器替格式詢問補預設緩衝區大小，0253 WMT／STP／BTIF、0254 accdet 正常狀態不再印成錯誤或警告；pmaports `begonia-charge` 957a19a17d，repo 補丁 0057 | [docs/31](../31-影片硬體解碼上機-2026-12-11.md)、[NOT-SUPPORTED](NOT-SUPPORTED.md) |
| 12-17 | linux-postmarketos-mediatek-mt6785 | 7.4_rc5-r13（未發布） | Type-C connector 加 `self-powered`（0251），修正接著供電 hub 重開機無限斷線重連，實機重開 3 次通過；pmaports 分支 `begonia-charge` 08eb756355 | [USB-STORAGE](USB-STORAGE.md) USB-15 |
| 12-18 | device-xiaomi-begonia | 7-r39（未發布，未建置） | agetty 指定 `--issue-file /etc/issue`，修正 login 提示隨網路事件重複（util-linux #4306）；`console-unblank-watch`／`console-power-key` 在主控台已關而面板亮著時再寫 `fb0/blank`，修正關螢幕後面板又亮起、電源鍵失效；pmaports `begonia-charge` dfe1b67400，repo 補丁 0058 | [BOOT](BOOT.md) BOOT-29、[docs/35](../35-發布前修正詳述-2026-12-18.md) |
| 12-18 | （文件） | — | v0.1.3 之後所有修正的徵狀、原因、證據、解法彙整 | [docs/35](../35-發布前修正詳述-2026-12-18.md) |
| 12-19 | linux-postmarketos-mediatek-mt6785 | 7.4_rc5-r15～r18（未發布） | Wi-Fi WPA3-SAE（上游 wpa_supplicant 外部 SAE、管理訊框註冊、PMKID 修正）、NVRAM 交給 gen4m | [docs/36](../36-WiFi-WPA3與上行量測-2026-12-19.md) |
| 12-22 | linux-postmarketos-mediatek-mt6785 | 7.4-r1 | 換 Linux 7.4 正式版：256 個補丁 rebase、移除 2 個已進上游的補丁、`CONFIG_NFT_REDIR` | [docs/37](../37-Linux-7.4正式版遷移-2026-12-22.md) |
| 12-22 | device-xiaomi-begonia | 7-r40 | 併入 r37～r39（網卡 MAC、USB 角色、console login 提示） | [docs/37](../37-Linux-7.4正式版遷移-2026-12-22.md) |
| 12-22 | linux-postmarketos-mediatek-mt6785 | 7.4-r2 | gen4m 兩個 kCFI 函式型別不符（0257） | [docs/38](../38-驅動與系統介面全面檢查-2026-12-22.md) |
| 12-22 | temp/xf86-input-libinput、temp/xf86-video-fbdev | 99991.5.0-r0、99990.5.0-r0 | 為 pmOS Xorg 21.1 重編（Alpine 版是 Xorg 26 ABI，Xfce 觸控失效） | [docs/38](../38-驅動與系統介面全面檢查-2026-12-22.md) |
| 12-22 | linux-postmarketos-mediatek-mt6785 | 7.4-r3、7.4-r4 | NetworkManager 熱點（0258～0262：wlan0 轉 AP、PSK-SHA256、SAE 交給 hostapd、RSN／RSNXE）；預設法規改用 world 規則（0263） | [docs/39](../39-NetworkManager熱點-2026-12-22.md) |
| 12-22 | device-xiaomi-begonia | 7-r41 | `-systemd` 子套件：熱點 DNS 由 systemd-resolved 回答（同 device-asus-z01r） | [docs/39](../39-NetworkManager熱點-2026-12-22.md) |
| 12-22 | （發布） | v0.2.0 | 預製映像（kernel 7.4-r4、device 7-r41）。CSOT 刷測：rootfs 擴展到 50.2G、無失敗服務、Wi-Fi、熱點第 11 頻道、第二次開機正常 | [docs/39](../39-NetworkManager熱點-2026-12-22.md) |
| 12-23 | linux-postmarketos-mediatek-mt6785 | 7.4-r5 | gen4m 收包卡住十幾秒：GRO 改由 NAPI 排程送出（0264） | [docs/39](../39-NetworkManager熱點-2026-12-22.md) |
| 12-23 | linux-postmarketos-mediatek-mt6785 | 7.4-r6 | 關熱點時移除韌體裡的群組金鑰，修正之後 Wi-Fi 只剩約 1/9 速度（0265） | [docs/39](../39-NetworkManager熱點-2026-12-22.md) |
| 12-23 | linux-postmarketos-mediatek-mt6785 | 7.4-r7 | 晶片重設後 Wi-Fi／藍牙自動恢復；熱點中重啟 Wi-Fi 服務不再當機（0266～0270） | [docs/41](../41-自改驅動收尾檢查-2026-12-23.md) |
| 12-23 | linux-postmarketos-mediatek-mt6785 | 7.4-r8 | Type-C 晶片重設後恢復警示遮罩、TCPC 中斷改低準位觸發；背光與 WMT 溫度鎖的潛在錯誤（0271～0274） | [docs/42](../42-除錯版核心檢查-2026-12-23.md) |
| 12-23 | device-xiaomi-begonia | 7-r42 | 快速開關熱點不再讓 systemd-resolved 超過啟動次數限制 | [docs/42](../42-除錯版核心檢查-2026-12-23.md) |
| 12-23 | linux-postmarketos-mediatek-mt6785 | 7.4-r9 | 觸控隨面板停止時一律斷電（0275）；藍牙遇 STP 忙碌改為重送（0276） | [docs/42](../42-除錯版核心檢查-2026-12-23.md) |
| 12-23 | （發布） | v0.2.1 | 修正版，預製映像（kernel 7.4-r9、device 7-r42）。CSOT 刷測：rootfs 擴展到 50.1G、無失敗服務、Wi-Fi、熱點與 DNS、重開 2 次正常 | [docs/42](../42-除錯版核心檢查-2026-12-23.md) |

## 試過但不採用的做法

只出現在測試、沒有成為正式版的版本：7.1-r31～r33（lk-splash 位置）、7.1-r44～r48（除錯）、7.3.7-r3／r4（未單獨提交，併入 r5）、7.3.7-r14／r15（載入位址）、buffybox 3.6.0-r3（撤回）。原因見上表各列。

## 未解決與待確認

紀錄缺漏的版本：kernel 6.16.4-r1、7.1-r13、7.1-r18、7.1-r22、7.1-r26、7.3.7-r10、7.3.7-r11；device 7-r6、7-r13～r15；firmware 20260618-r1 的內容。日期只能推到「某天」，同一天內的順序以提交紀錄推定。7.4_rc5-r3 的上機結果尚未記錄。

## 接手提示

- 新版本發布時依 [RELEASE.md](../RELEASE.md) 在本頁加一列：日期、套件、版本、內容（含補丁系列與編號）、文件連結。
- 想知道某個功能從哪一版開始有，先查本頁，再看子系統頁的「補丁／套件」欄。
- repo `local/backups/` 的 boot 備份檔名對應這裡的版本（見 [BUILD-ENV](BUILD-ENV.md) ENV-24）。
