# Wi-Fi、藍牙與網路

[回移植文件索引](README.md)

本頁整理內建 Wi-Fi（MT6785 CONNSYS＋廠商 WMT／gen4m 驅動）、藍牙（自寫 `btmtk_wmt`）、
NetworkManager／DNS 與 USB 網路的移植歷程。補丁編號以目前的 kernel 套件
`linux-postmarketos-mediatek-mt6785` **7.4_rc5-r3**（222 個補丁）為準，並附註原始紀錄裡的 7.1 系列編號。
7.1 系列補丁在 7.1-r21 重排過，原始紀錄裡的 7.1 編號以該文件當時的寫法為準。

7.1 → 7.4 補丁編號對照（本頁用到的部分）：

| 7.4 補丁（`device/testing/linux-postmarketos-mediatek-mt6785/`） | 7.1 系列 | 內容 |
| --- | --- | --- |
| `0118-arm64-dts-mediatek-mt6785-xiaomi-begonia-keep-vmodem.patch` | 0003 | vmodem 常開 |
| （不匯出）`VENDOR IMPORT: drivers/misc/mediatek from minorum/linux 3a1ea769` | — | 廠商驅動原始碼，套件以壓縮檔下載 |
| `0119-begonia-hook-up-the-MT6785-conn-Wi-Fi-vendor-drivers.patch` | 0004 | Kconfig／Makefile 接線、DT |
| `0120-begonia-wifi-add-void-prototypes-for-clang.patch` | 0005（6.16 時為 pmaports 0001 內的補丁） | clang `(void)` 原型 |
| `0121-begonia-wifi-adapt-the-WMT-gen4m-forward-port-to-Lin.patch` | 0006 | 7.1 API 移植、NULL wdev |
| `0122-begonia-wifi-build-gen4m-with-a-single-station-inter.patch` | 0007 | 只建一個 station 介面 |
| `0129-begonia-bt-Bluetooth-HCI-driver-over-the-vendor-WMT-.patch` | 0013 | `btmtk_wmt` 藍牙 HCI 驅動 |
| `0130-begonia-wifi-fix-WMT-teardown-and-init-failure-unwin.patch` | 0014 | WMT 卸載與錯誤路徑 |
| `0131-begonia-wifi-keep-the-CONN-power-domain-on-across-sy.patch` | 0015 | consys 設為 syscore |
| `0135-begonia-wifi-set-the-WMT-STP-transport-at-module-ini.patch` | 0019 | 模組初始化就註冊 BTIF |
| `0136-begonia-wifi-switch-the-CONN-power-domain-through-ru.patch` | 0020 | CONN 改用 runtime PM |
| `0137-pmdomain-mediatek-mt6785-keep-the-CONN-domain-defaul.patch` | 0021 | CONN `MTK_SCPD_KEEP_DEFAULT_OFF` |
| `0138-begonia-wifi-abort-a-pending-station-scan-when-Wi-Fi.patch` | 0022 | 關 Wi-Fi 時中止掃描 |
| `0143-begonia-wifi-gen4m-check-broadcast-PN-per-key-index.patch` | 0028 | 換群組金鑰後丟廣播 |
| `0144-begonia-connectivity-stop-BTIF-and-gen4m-ISR-log-spa.patch` | 0029 | BTIF LOUD、ratelimit 洗版 |
| `0147`～`0152`（`begonia-connectivity-*`） | 0032～0037 | trace_printk、WMT 日誌等級、already powered on 競態 |
| `0172-begonia-connectivity-adapt-the-vendor-WMT-BTIF-gen4m.patch` | （7.3 新增） | 7.3 API 移植 |
| `0191-begonia-bt-report-the-controller-as-able-to-wake-the.patch` | （7.3 0191） | 藍牙回報可喚醒 |
| `0200-begonia-wlan-gen4m-do-not-send-wireless-events-for-u.patch` | （7.3 0200） | resolved core dump |
| `0206-begonia-connectivity-WMT-thermal-zone-errors-and-log.patch` | （7.3 0206） | WMT 溫度 |
| `0219-begonia-wifi-gen4m-build-on-Linux-7.4.patch` | （7.4 新增） | 7.4 API 移植 |

## 現況一覽

| 功能 | 狀態 | 相關補丁／套件 | 最後驗證 |
| --- | --- | --- | --- |
| Wi-Fi 連線（WPA2，2.4／5 GHz） | ✅ 可用 | 0119～0122、0130～0138、0143、0172、0219；`firmware-xiaomi-begonia-connectivity`；`device-xiaomi-begonia` 的 `mediatek-wifi` | 7.4_rc5-r0：5745 MHz、433 Mbit/s、ping 0% 遺失（[docs/29](../29-Linux7.4上機測試-2026-12-07.md)） |
| Wi-Fi 換群組金鑰後仍可被連入 | ✅ 可用 | 0143 | 7.4：9 小時 1434 輪、9 次換鑰全通過（[docs/29](../29-Linux7.4上機測試-2026-12-07.md)） |
| Wi-Fi 開關、CONN 斷電再上電 | ✅ 可用 | 0136、0137、0138 | 7.1-r17 三種順序各一輪（[docs/11](../11-已知問題修正-2026-12-01.md)） |
| Wi-Fi 省電 | ✅ 可用（延遲 40～110 ms） | device `60-begonia-wifi-powersave.conf`（7-r16） | 7.4_rc5-r0（[docs/29](../29-Linux7.4上機測試-2026-12-07.md)） |
| Wi-Fi MAC 位址 | ✅ pmOS 預設（每個連線固定的隨機 MAC） | `postmarketos-base-ui-networkmanager` | 2026-12-09 查明（WIFI-16） |
| USB 有線網卡 MAC | ✅ 改用原廠 MAC，實接 `35b5:3500` 通過；與 Wi-Fi 同網段時偶爾沒有路由（NET-09） | `device-xiaomi-begonia` 7-r37（未發布） | 2026-12-17（NET-08） |
| 卸載 `wlan_gen4m` 模組 | ❌ 不支援（oops） | — | 7.1-r8（[docs/11](../11-已知問題修正-2026-12-01.md)） |
| Wi-Fi 熱點／P2P | 未測 | gen4m 有 `ap0`、`p2p0`（NetworkManager 不管理） | — |
| 藍牙 LE（掃描、配對、HID） | ✅ 可用 | 0129、0135；`modules-load.conf`；`bootmac` | 7.4_rc5-r0 hci0 UP RUNNING（[docs/29](../29-Linux7.4上機測試-2026-12-07.md)） |
| 藍牙 BR/EDR、A2DP 播放 | ✅ 可用 | 0129；`BT_RFCOMM`／`BT_BNEP`（7.3.7-r2）；`pulseaudio-bluez` | 7.3.7-r2（[docs/19](../19-音效UCM-2026-12-03.md)） |
| 藍牙 HFP／HSP 通話聲音 | 🚫 不做 | — | 使用者 2026-12-05 決定（[docs/24](../24-周邊收尾-2026-12-05.md)） |
| 藍牙喚醒螢幕（熄屏時滑鼠移動） | ✅ 可用 | 0191 | 7.3.7-r16（[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md)） |
| 藍牙把系統從 s2idle 喚醒 | 未測 | 0191 | — |
| NetworkManager、DNS | ✅ 可用 | `mediatek-wifi-unmanaged.conf`；networkmanager r3 | 7.4_rc5-r1（[docs/29](../29-Linux7.4上機測試-2026-12-07.md)） |
| USB 網路（接電腦，172.16.42.1） | ✅ 可用 | pmOS 預設 | 7.3 救援時使用（[docs/20](../20-開機黑屏-2026-12-03.md)） |
| s2idle 時 Wi-Fi 保持連線 | ⚠️ 部分（封包會喚醒系統，約 1.2 秒就醒） | — | 7.4_rc5-r0（[docs/29](../29-Linux7.4上機測試-2026-12-07.md)） |
| 網路芳鄰（SMB）掛載 | ✅ 用 kernel CIFS（NET-07）；gvfs 只有約 3 MB/s，不建議 | `CONFIG_CIFS=m`、`CONFIG_NLS_UTF8=y`（7.4_rc5-r6）；`cifs-utils`（device 7-r32 相依） | 7.4_rc5-r6：Wi-Fi 讀 NAS 29.5 MB/s，中文檔名正常（[docs/31](../31-影片硬體解碼上機-2026-12-11.md)） |

## 硬體與驅動

- **晶片**：MT6785 內建 CONNSYS（MediaTek 稱 CONNAC1 世代），RF 為 MT6631；Wi-Fi、藍牙、GPS、FM 共用同一個 conn MCU。
  上游 Linux、linux-next 都沒有這一代 CONNSYS 的驅動（[docs/02](../02-WiFi整合可行性調查.md)、[docs/10](../10-藍牙-2026-12-01.md)）。
- **DT 節點**（`arch/arm64/boot/dts/mediatek/mt6785.dtsi`，預設 disabled，由 `mt6785-xiaomi-begonia-common.dtsi` 啟用）：
  `btif@1100c000`（`mediatek,btif`）、`wifi@18000000`（`mediatek,wifi`）、`consys@18002000`（`mediatek,mt6785-consys`，
  中斷依原廠順序 BGF_EINT、WDT_EINT、conn2ap_sw_irq，`mediatek,btif = <&btif>`）。
  begonia 板級：CONNSYS EMI carveout `consys@ab000000`（conn MCU 只能存取這個位址）、`wifi-reserve-memory`、PMIC 與 A-die 電源。
- **供電**：MT6359 `ldo_vcn18`、`ldo_vcn33_1`／`ldo_vcn33_2`（WMT 開關）；CONN 電源域（scpsys／genpd）。
  實測 vcn33_1 3.3 V、vcn33_2 2.8 V，與原廠相同（[docs/17](../17-參考原廠補齊硬體-2026-12-02.md)）。
  7.3 起上游 `c991e458a4` 把 `ldo_vcn33_[12]_wifi`／`_bt` 合併成 `ldo_vcn33_[12]` 且不帶電壓範圍，begonia DT 自己補 2.8～3.5 V（[docs/18](../18-Linux7.3-rebase-2026-12-03.md)）。
- **驅動**（全部 `=m`，原始碼來自 mt6785-mainline/linux MR !2，即 `minorum/linux` @ `3a1ea769` 的 `drivers/misc/mediatek/`）：
  - `mtk-vendor-btif`（`CONFIG_MTK_WMT_FWPORT_BTIF`）：BTIF（AP 與 conn MCU 之間的 UART 式通道）。
  - `wmt_drv`（`CONFIG_MTK_WMT_FWPORT`、`CONFIG_MTK_WMT_DRV`）：WMT 核心與 STP 協定；建立 `/dev/wmtWifi`。
  - `wlan_gen4m`（`CONFIG_MTK_WLAN_GEN4M`）：Wi-Fi，建 `wlan0`、`p2p0`、`ap0`。需要 `CONFIG_CFG80211_WEXT=y`。
  - `btmtk_wmt`（`CONFIG_MTK_WMT_BT`，本專案自寫，`drivers/misc/mediatek/connectivity/bt/btmtk_wmt.c`）：藍牙 HCI。
- **韌體**：`firmware-xiaomi-begonia-connectivity`（來源 mt6785-mainline/firmware MR !1 @ `33aa9fe1`），7 個檔案裝在
  `/usr/lib/firmware/` 根目錄：`WIFI_RAM_CODE_soc1_0_2a_1.bin`、`WMT_SOC.cfg`、`soc1_0_patch_mcu_2a_1_hdr.bin`、
  `soc1_0_ram_bt_2a_1_hdr.bin`、`soc1_0_ram_mcu_2a_1_hdr.bin`、`soc1_0_ram_wifi_2a_1_hdr.bin`、`wifi.cfg`（套件內為 `.zst`）。
- **使用者空間**（`device-xiaomi-begonia` 7-r25）：
  - `/usr/libexec/mediatek-wifi`＋`mediatek-wifi.service`（OpenRC 版在 `-openrc` 子套件）：`modprobe wlan_gen4m` 後 `printf 1 > /dev/wmtWifi`。
  - `80-device-xiaomi-begonia.preset`：啟用 `mediatek-wifi.service`。
  - `modules-load.conf`：`btmtk_wmt`。
  - `/usr/lib/NetworkManager/conf.d/mediatek-wifi-unmanaged.conf`：`p2p0`、`ap0` 不管理。
  - `/usr/lib/NetworkManager/conf.d/60-begonia-wifi-powersave.conf`：wlan0 預設 `wifi.powersave=3`。
  - `depends` 含 `bootmac`（依 `androidboot.serialno` 產生藍牙／Wi-Fi 位址）。
- **kernel 藍牙設定**：`BT_RFCOMM=m`、`BT_RFCOMM_TTY=y`、`BT_BNEP=m`、`BT_BNEP_MC_FILTER=y`、`BT_BNEP_PROTO_FILTER=y`、`BT_HIDP=m`、`BT_HCIUART_H4=y`、`BT_MTK=m`；`BT_LE` 不開（照 defconfig）。

## 問題與解法

### WIFI-01 內建 Wi-Fi 沒有任何上游／Nura 實作，改用 MR !2 前移植

| 項目 | 內容 |
| --- | --- |
| 症狀 | Nura `device-xiaomi-begonia` 沒有 Wi-Fi 相依；kernel config 有 `CFG80211=m`、`MAC80211=m` 但沒有任何 Wi-Fi 晶片驅動；pmOS wiki `status_wifi = N`；`firmware-xiaomi-begonia`（`d62a654f`）只有觸控韌體。 |
| 根因 | MT6785 CONNSYS（搭配 MT6631 RF）沒有上游驅動。 |
| 解法 | 評估兩條路線：路線 A 外接 USB OTG Wi-Fi 網卡（見「試過但不採用」），路線 B 內建 Wi-Fi。採用 mt6785-mainline/linux MR !2（`begonia-conn-wifi`，`minorum/linux` @ `3a1ea769`，約 50 萬行原廠驅動前移植到 6.16）。kernel 6.16.4-r2 起使用；7.1 起廠商原始碼以固定 commit 的路徑壓縮檔（約 2.5 MB）下載，`prepare()` 複製進樹後再套補丁，pmaports 只放約 35 KB 補丁。這是 AGENTS.md「不直接搬 downstream 驅動」的**例外**，屬第三優先「移植已有的人工撰寫補丁」，長期應等上游。 |
| 補丁／套件 | 0119（7.1：0004）接線與 DT；kernel config `MTK_WMT_FWPORT`、`MTK_WMT_DRV`、`MTK_WLAN_GEN4M`、`MTK_WMT_FWPORT_BTIF`（`=m`）；6.16 時期 repo `pmaports-patches/0001-xiaomi-begonia-enable-internal-Wi-Fi-MR-2-forward-po.patch`。 |
| 上游查證 | Nura pmaports `main` `499ee5fd9c3a`；pmaports 全樹搜尋 `wmt_launcher`／`connsys`／`conninfra`／`gen4m`／`mt66xx`（只在 `device/archived` 兩台 downstream 裝置）；mt6785-mainline/linux 6.16、7.1 分支；mt6785-mainline/firmware；pmOS wiki；網路（MT6768 connsys 前移植、`buddyjojo/mt6572-connsys-modules`、2026-11 phone-devel 的 MT6878 CONNAC2 討論）；第三方 `criollojoel10/begonia-pmos-tianma`（**無授權條款**，只參考做法，沒有複製程式碼）。lore.kernel.org 自動查詢被拒（403），郵件列表**未確認**。mt76 是否支援此 SoC **未確認**（使用者決定移植完成後再談）。docs/12 清查後確認保留，列為可回饋 MR !2 的項目。 |
| 驗證 | 6.16.4-r2 實機（MIUI 12.5／Android 11 韌體）WPA2 掃描、連線、DHCP、ping 外網，重開自動重連；7.1 約 130 Mbit/s；7.4_rc5-r0 433 Mbit/s。 |
| 狀態 | 已解決（例外做法，長期待上游） |
| 原始紀錄 | [docs/02](../02-WiFi整合可行性調查.md)、[docs/03](../03-WiFi與OTG最小整合-2026-11-30.md)、[docs/06](../06-Linux7.1移植與Wi-Fi-2026-12-01.md)、[docs/12](../12-自寫機制清查-2026-12-01.md)、[docs/16](../16-交接-2026-12-02.md) |

### WIFI-02 clang 建置 MR !2：`-Werror=strict-prototypes`

| 項目 | 內容 |
| --- | --- |
| 症狀 | clang 在 5 個沒有 `(void)` 的函式宣告上觸發 `-Werror=strict-prototypes`。 |
| 根因 | MR !2 原本用 gcc 編譯；Nura kernel 用 LLVM 建置。 |
| 解法 | 維持 Nura 的 LLVM 建置，補上 `(void)`（無功能變更）。 |
| 補丁／套件 | 0120 `begonia-wifi-add-void-prototypes-for-clang`（7.1：0005；6.16：`0001-begonia-wifi-add-void-prototypes-for-clang.patch`）。 |
| 上游查證 | MR !2 原始碼。 |
| 驗證 | VM 原生 aarch64、LLVM 建置通過（17 分鐘）。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/03](../03-WiFi與OTG最小整合-2026-11-30.md)、[docs/06](../06-Linux7.1移植與Wi-Fi-2026-12-01.md) |

### WIFI-03 gen4m 需要 `CFG80211_WEXT`

| 項目 | 內容 |
| --- | --- |
| 症狀 | gen4m 呼叫 `wireless_send_event()`（文件未記錄錯誤原文）。 |
| 根因 | `wireless_send_event` 屬 Wireless Extensions，要 `CFG80211_WEXT`。 |
| 解法 | kernel config `CONFIG_CFG80211_WEXT=y`。 |
| 補丁／套件 | kernel config。 |
| 上游查證 | begonia-pmos-tianma 的做法（只參考）。 |
| 驗證 | Wi-Fi 實機可用。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/03](../03-WiFi與OTG最小整合-2026-11-30.md) |

### WIFI-04 連線韌體要放在 `/usr/lib/firmware/` 根目錄

| 項目 | 內容 |
| --- | --- |
| 症狀 | 驅動找不到放在子目錄的韌體（文件未記錄失敗訊息）。 |
| 根因 | 廠商驅動以不含路徑的檔名呼叫 `request_firmware()`。 |
| 解法 | `firmware-xiaomi-begonia` 20260618-r0 來源改為 firmware MR !1 `33aa9fe1`（含原本兩個觸控韌體，且是 Dinolek `ea59e1c1` 的超集），新增子套件 `-connectivity` 把 7 個韌體裝在根目錄；`device-xiaomi-begonia` 6-r1 起相依 `firmware-xiaomi-begonia-connectivity`。 |
| 補丁／套件 | `firmware-xiaomi-begonia`（目前 20260618-r1）`-connectivity`。 |
| 上游查證 | mt6785-mainline/firmware MR !1（Draft）；begonia-pmos-tianma。 |
| 驗證 | 套件內 7 個韌體在根目錄；Wi-Fi、藍牙韌體下載正常（藍牙 `soc1_0_ram_bt_2a_1_hdr.bin` 570 KB，RF 校正含 BT 448 bytes）。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/03](../03-WiFi與OTG最小整合-2026-11-30.md)、[docs/06](../06-Linux7.1移植與Wi-Fi-2026-12-01.md)、[docs/10](../10-藍牙-2026-12-01.md) |

### WIFI-05 Wi-Fi 啟動流程：`mediatek-wifi` 服務

| 項目 | 內容 |
| --- | --- |
| 症狀 | 廠商驅動不會自動 probe；要依序載入並寫 `/dev/wmtWifi` 才會出現 `wlan0`。 |
| 根因 | 原廠啟動方式：BTIF → WMT → gen4m → 寫 `1` 到 `/dev/wmtWifi`，conn MCU 才啟動 Wi-Fi。 |
| 解法 | 6.16（device 6-r1）：`/usr/libexec/mediatek-wifi` 依序載入 `mtk-vendor-btif`、`wmt_drv`，等 `/dev/wmtWifi`，再載入 `wlan_gen4m`、寫 `1`、等 `wlan0`。7.1（device 7-r2）簡化為 `modprobe wlan_gen4m`（相依會帶入 `wmt_drv`、`mtk-vendor-btif`）＋`printf 1 > /dev/wmtWifi`；`/dev/wmtWifi` 在模組初始化時同步建立，不需等待；不再排在 NetworkManager 前面；kernel 沒有這個模組時直接略過。`stop` 時寫 `0`。連線交給 NetworkManager。啟用方式從 7-r1 的 `.wants` 連結改為 pmaports 慣例的 `80-device-xiaomi-begonia.preset`（同 `device-powkiddy-x55`），可用 `systemctl disable` 關閉。 |
| 補丁／套件 | `device-xiaomi-begonia`：`mediatek-wifi.sh`、`mediatek-wifi.service`、`mediatek-wifi.initd`（`-openrc` 子套件）、`80-device-xiaomi-begonia.preset`。 |
| 上游查證 | begonia-pmos-tianma 的 `/dev/wmtWifi` 觸發順序（只參考）；pmaports `device-powkiddy-x55` 的 preset。 |
| 驗證 | 7.1：服務約 1.5 秒，開機約 13 秒可從 Wi-Fi 連入。 |
| 狀態 | 已解決。從 7-r1 升級的那台測試機要手動一次 `sudo systemctl preset mediatek-wifi`（preset 觸發器不處理已存在的 unit）；新安裝自動啟用。 |
| 原始紀錄 | [docs/03](../03-WiFi與OTG最小整合-2026-11-30.md)、[docs/06](../06-Linux7.1移植與Wi-Fi-2026-12-01.md) |

### WIFI-06 NetworkManager 拿 `ap0` 當用戶端，一直 `ssid-not-found`

| 項目 | 內容 |
| --- | --- |
| 症狀 | gen4m 除 `wlan0` 外還建 `wlan1`、`p2p0`、`ap0`；NetworkManager 拿 `ap0` 連線，一直 `ssid-not-found`。 |
| 根因 | 多餘的虛擬介面被 NetworkManager 管理。`wlan1` 來自 `CFG_SUPPORT_DUAL_STA`（Android 的 STA+STA 並行）。 |
| 解法 | 6-r2：照 pmaports `device-samsung-a51` 用 `[keyfile] unmanaged-devices`——NM 1.58 實機**沒有套用**。6-r3：改用 `[device-mediatek-wifi-extra]` 區段 `match-device=…` ＋ `managed=0`。7.1 起 kernel 補丁讓 gen4m 只建一個 station 介面（`KAL_AIS_NUM = 1`，gen4m 預設值），不再有 `wlan1`，設定只排除 `p2p0`、`ap0`。 |
| 補丁／套件 | 0122 `begonia-wifi-build-gen4m-with-a-single-station-inter`（7.1：0007）；device `NetworkManager-conf.d-mediatek-wifi-unmanaged.conf`（安裝為 `/usr/lib/NetworkManager/conf.d/mediatek-wifi-unmanaged.conf`；6.16 時期 repo `pmaports-patches/0002-device-xiaomi-begonia-keep-NetworkManager-off-extra-.patch`）。 |
| 上游查證 | pmaports `device-samsung-a51`；docs/12 確認是 pmOS 既有做法，保留。 |
| 驗證 | 6-r3 重開後 `ap0`、`wlan1` unmanaged，`wlan0` 自動連線。2026-12-08 手機介面為 `ap0`、`p2p0`、`usb0`、`wlan0`。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/03](../03-WiFi與OTG最小整合-2026-11-30.md)、[docs/06](../06-Linux7.1移植與Wi-Fi-2026-12-01.md)、[docs/12](../12-自寫機制清查-2026-12-01.md) |

### WIFI-07 廠商驅動跟著 kernel 版本的 API 移植（6.16 → 7.1 → 7.3 → 7.4）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 每次升 kernel，gen4m／WMT／BTIF 都有編譯錯誤。7.1：cfg80211／GPIO／syscore API 不相容，設定 tx power 遇到 NULL wdev 會 oops。7.3：`remain_on_channel`／`mgmt_tx` 簽名改變、`strncpy` 與 `alarm_start_relative` 被移除。7.4-rc5 初次試編（docs/05）：Wi-Fi／BTIF 37 個以上錯誤（18 個檔，`gl_init.c` 錯太多提早停）。 |
| 根因 | 上游 API 變更：cfg80211 回呼第二參數 `net_device` → `wireless_dev`；`add/del/get/set_key` 的 `bool pairwise` → `enum nl80211_key_type`；`set_wiphy_params`、`set/get_tx_power` 多 radio 索引；914781c72813 讓 cookie 以值傳入、`remain_on_channel` 多 `const u8 *rx_addr`；移除 `linux/of_gpio.h`、`alarm_start_relative()`、`strncpy()`、`ndo_do_ioctl`。7.4 的 `drivers/misc/Makefile` 也有一行機械式衝突。 |
| 解法 | 7.1：0121（API 移植，並擋下 NULL wdev 的 tx power 設定）。7.3：0172，gen4m 以 `CFG80211_VERSION_CODE` 條件編譯兩種簽名。7.4：0219（VM commit `04b2312f78`），照 mac80211 寫法換算 key type；`ndo_do_ioctl` 移除（7.3 上只剩 ieee802154 會呼叫，gen4m 的 hook 本來就不會被叫到）；兩處以 `KERNEL_VERSION(7, 4, 0)` 區隔，不影響 7.3。Makefile 衝突兩邊都保留。 |
| 補丁／套件 | 0121、0172、0219。 |
| 上游查證 | v7.1、v7.3、v7.4-rc5 的 cfg80211；上游 914781c72813；mac80211 的 key type 寫法。上游與 linux-next 沒有 MT6785 conn／Wi-Fi。 |
| 驗證 | 7.4：編譯 0 錯誤 0 警告；Wi-Fi 連線、長時間換鑰正常（docs/29）。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/05](../05-Linux7.4移植評估-2026-11-30.md)、[docs/06](../06-Linux7.1移植與Wi-Fi-2026-12-01.md)、[docs/18](../18-Linux7.3-rebase-2026-12-03.md)、[docs/27](../27-Linux7.4遷移評估-2026-12-06.md)、[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### WIFI-08 WMT 卸載與初始化失敗路徑（`wmt_drv`、`wmt_detect`）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 程式碼審查發現 `rmmod wmt_drv` 後可能 oops（不只初始化失敗後，正常初始化後卸載也會）；各錯誤路徑會破壞串列或留下未初始化的模組。 |
| 根因 | 1. `wmt_lib_init()` 啟動的 UTC 同步計時器（會重排 work）從未停止，`memset(gDevWmt)` 還破壞計時器串列。2. `osal_thread_stop` 後沒清指標，`osal_thread_destroy()` 再 stop 已釋放的 task（use-after-free）。3. `kthread_create` 失敗以 `== NULL` 判斷，留下 `ERR_PTR`。4. 早期失敗（例如缺 `WMT_SOC.cfg`）仍呼叫 `wmt_plat_deinit`，註銷從未註冊的 syscore op／platform driver。5. `WMT_init()` 忽略 `stp_drv_init()` 結果、在 `wmt_lib_init()` 前就 deinit、把 `ERR_PTR` 傳給 `device_destroy()`、chrdev 區段外洩。6. `wmt_detect` 在 WMT 初始化失敗時仍回傳 0。Android 從不卸載，所以原廠沒發現。 |
| 解法 | `wmt_lib_deinit()` 先 `timer_shutdown_sync()` 兩個計時器、`cancel_work_sync()` UTC、worker、assert 三個 work；stop 後指標設 NULL；改 `IS_ERR()`；只在 `wmt_plat_init()` 執行過才 deinit；每一步一個錯誤標籤，只還原已完成的部分；WMT 初始化失敗時讓模組載入失敗（沒有 wmt_launcher 可經 `/dev/wmtdetect` 重試）。採最小修改。 |
| 補丁／套件 | 0130 `begonia-wifi-fix-WMT-teardown-and-init-failure-unwin`（7.1：0014，kernel 7.1-r8）。 |
| 上游查證 | 主線與 linux-next 沒有 WMT／STP 核心，只有 MediaTek／小米 vendor 樹。kalpakprod/mt6785-linux 也修過 wmt 執行緒重複停止（`de7ff01385`，只影響 `rmmod wmt_drv`）。 |
| 驗證 | **未實測**：測試時 `rmmod wlan_gen4m` 自己先 oops（WIFI-09），沒卸到 `wmt_drv`。 |
| 狀態 | ⚠️ 已實作未驗證 |
| 原始紀錄 | [docs/11](../11-已知問題修正-2026-12-01.md)、[docs/17](../17-參考原廠補齊硬體-2026-12-02.md) |

### WIFI-09 `rmmod wlan_gen4m` oops 並卡住系統

| 項目 | 內容 |
| --- | --- |
| 症狀 | 7.1-r8：`rmmod wlan_gen4m` 時 cfg80211 `wiphy_unregister()` 先 WARN `wdev_list` 不為空，接著 `device_del()` → `klist_del()` NULL 解參考；oops 時持有 rtnl，之後的 ssh 登入也卡住，要強制重開。 |
| 根因 | 未確認。分析的疑點：gen4m 在 wiphy 已註冊後才 `set_wiphy_dev(wiphy, prDev)`，移除時又 `set_wiphy_dev(wiphy, NULL)`；`p2p0`、`ap0` 的 wdev 沒全部移除就呼叫 `wiphy_unregister()`。 |
| 解法 | 未修。作業規則：**不要卸載 `wlan_gen4m`**（正常使用、`mediatek-wifi stop` 都只寫 `/dev/wmtWifi`，不卸模組）。修正後實測需使用者在場。 |
| 補丁／套件 | — |
| 上游查證 | 無。 |
| 驗證 | 分析完成，未修。 |
| 狀態 | ❌ 未解決（迴避） |
| 原始紀錄 | [docs/11](../11-已知問題修正-2026-12-01.md)、[docs/13](../13-硬體盤點-2026-12-01.md)、[docs/14](../14-已知問題第二輪-2026-12-01.md)、[docs/16](../16-交接-2026-12-02.md) |

### WIFI-10 CONN 電源域在系統休眠時被 genpd 關掉

| 項目 | 內容 |
| --- | --- |
| 症狀 | 程式碼審查發現：系統休眠時 genpd 在 noirq 階段關掉 CONN，而 WMT 的 syscore suspend／resume 在那之後才存取 CONNSYS 暫存器。早期另記錄「CONN 電源域整段開機都開著」。 |
| 根因 | 原廠用 scpsys 的 `conn` clock 保持供電；主線 CONN 是 genpd 網域，當時只因 consys 沒啟用 runtime PM 才一直開著。 |
| 解法 | consys 裝置設為 syscore（vendor 程式在需要 store pdev 的 SoC 上本來就這樣），genpd 不把它算作已休眠，等同原廠行為。之後 WIFI-11 再加上 runtime PM，CONN 在 Wi-Fi、藍牙都關時才會關。 |
| 補丁／套件 | 0131 `begonia-wifi-keep-the-CONN-power-domain-on-across-sy`（7.1：0015，7.1-r8）。 |
| 上游查證 | 無記載。 |
| 驗證 | `systemctl suspend`（s2idle）後 Wi-Fi 仍在，見 WIFI-17 的 s2idle 測試；deep 休眠不可用，未測。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/06](../06-Linux7.1移植與Wi-Fi-2026-12-01.md)、[docs/11](../11-已知問題修正-2026-12-01.md) |

### WIFI-11 CONN 晶片斷電後無法再上電；Wi-Fi／藍牙都關時關 CONN

| 項目 | 內容 |
| --- | --- |
| 症狀 | Wi-Fi 與藍牙都關時 WMT 把 CONNSYS 整顆斷電，之後再上電讀不到 chip id（`get hwcode (chip id) fail`），Wi-Fi、藍牙都起不來，要重開機。device 7-r3 讓藍牙先載入時，bootmac 關開藍牙就會觸發。受控實驗也重現，不是競爭。 |
| 根因 | 兩層：1. 原廠以 scpsys 的 `conn` 時脈（實際是 CONN MTCMOS）開關電源；主線沒有這個時脈（NULL），「斷電」只關了 VCN18／VCN33 和重置，CONN 本身一直有電，CONNSYS 停在殘留狀態。2. 改用 runtime PM 也關不掉：genpd 讓開機時已開的電源域保持開著，直到 provider 的 `sync_state()`，而當時 sync_state 永遠等不到（`sync_state() pending due to 14012000.dither / 14021000.postmask`）。 |
| 解法 | consys 在原廠開關 `conn` 時脈的地方改用 runtime PM（get／put_sync），gen4m AXI 裝置啟用 runtime PM（probe 不碰硬體），consys 仍是 syscore；MT6785 CONN 電源域加 `MTK_SCPD_KEEP_DEFAULT_OFF`（同主線其他 SoC），不必等 sync_state。docs/11 當時**不採用**全域 `fw_devlink.sync_state=timeout` 或所有電源域 `GENPD_FLAG_NO_STAY_ON`（會一次放行 md、audio 等電源域）。 |
| 補丁／套件 | 0136 `begonia-wifi-switch-the-CONN-power-domain-through-ru`（7.1：0020）、0137 `pmdomain-mediatek-mt6785-keep-the-CONN-domain-defaul`（7.1：0021，本身即上游既有旗標），kernel 7.1-r15～r17；device 7-r5。 |
| 上游查證 | `drivers/pmdomain/mediatek/*-pm-domains.h`（MT6893、MT8189、MT8192、MT8196、MT8365 的 CONN 都設 `MTK_SCPD_KEEP_DEFAULT_OFF`，mt6785-mainline 沒有）；linux-arm-kernel「pmdomain: mediatek: Fix MT8183 hang on boot」（2026-07，未合併），討論中 MT8192 也回報 dither／postmask 卡住 sync_state。kalpakprod/mt6785-linux v0.2.0 `6f59ab36e3` 修的是開機後較晚才開 Wi-Fi 時 genpd 關 CONN 卡在 bus protection，症狀不同。 |
| 驗證 | 7.1-r17＋7-r5：藍牙先載入、bootmac 關開藍牙後 Wi-Fi 正常；關 Wi-Fi＋藍牙後 CONN genpd `off-0`，再開都正常；三種開啟順序各一輪，錯誤 0。 |
| 狀態 | 已解決。後續 dither／postmask 卡 sync_state 的問題在 7.3.7-r16 以 0184 讓顯示元件掛 genpd 解掉（device 7-r16 拿掉 `fw_devlink.sync_state=timeout`），詳見電源相關頁。 |
| 原始紀錄 | [docs/10](../10-藍牙-2026-12-01.md)、[docs/11](../11-已知問題修正-2026-12-01.md)、[docs/15](../15-dmesg清查-2026-12-01.md)、[docs/17](../17-參考原廠補齊硬體-2026-12-02.md)、[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) |

### WIFI-12 關 Wi-Fi 時掃描未結束，之後掃描都 `-EBUSY`

| 項目 | 內容 |
| --- | --- |
| 症狀 | 經 WMT 關 Wi-Fi 時若有掃描進行中，之後所有掃描都回 `-EBUSY`，Wi-Fi 連不回去。 |
| 根因 | wlan0 常駐時，寫 `0` 到 `/dev/wmtWifi` 只跑 `wlanRemove()`，不跑 `wlanStop()`；只有 `wlanStop()` 會結束未完成的 cfg80211 掃描。下次上電時 `prScanRequest` 被丟掉而沒通知 cfg80211，cfg80211 一直認為掃描在進行。 |
| 解法 | 在 `wlanRemove()` 以「中止」結束未完成的 station 掃描（同 `wlanStop()`）。P2P 掃描仍交給 `p2pStop()`（原廠註解說在此處理會出錯）。 |
| 補丁／套件 | 0138 `begonia-wifi-abort-a-pending-station-scan-when-Wi-Fi`（7.1：0022，7.1-r15～r17）。 |
| 上游查證 | 無（主線沒有 gen4m）。 |
| 驗證 | 掃描中關 Wi-Fi 再開三輪都自動重連；強制掃描兩次結果有更新，EBUSY 0 次。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/11](../11-已知問題修正-2026-12-01.md) |

### WIFI-13 換群組金鑰後外部連不進來（Drop BC replay）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 手機閒置後能對外連線，但 Mac 連不進來；手機自己送封包後恢復。dmesg 450 筆 `qmHandleRxReplay: Drop BC replay packet!`；換鑰後廣播、群播（ARP、IPv6 ND）都沒有回應，單播正常。 |
| 根因 | AP 每小時 `:05:20`（UTC）換群組金鑰（wpa_supplicant「Group rekeying completed」）。gen4m 的軟體重送偵測（`CFG_SUPPORT_REPLAY_DETECTION`）把所有群播訊框拿去和「最新安裝的群組金鑰」的 PN 比較，不看訊框實際的 key index；過渡期 AP 仍用舊金鑰送出的大 PN 被寫進新金鑰的紀錄，之後新金鑰 PN 從 0 開始，全部被當成重送丟掉。 |
| 解法 | 依訊框自己的 key index 記錄 PN（同 mac80211 的 `ieee80211_key` rx_pn）；安裝金鑰時 `nicCmdEventSetAddKey()` 本來就會重設該 index 的紀錄。 |
| 補丁／套件 | 0143 `begonia-wifi-gen4m-check-broadcast-PN-per-key-index`（7.1：0028）。 |
| 上游查證 | 主線 mt76／mac80211（每把金鑰各自的 RX PN）；網路上其他 gen4m 副本（mt7668-wifi-mod 只移動呼叫位置）；沒找到 gen4m 的相同修正。較新的 MediaTek gen4m 是否已修：**未確認**。 |
| 驗證 | 重現方法：Mac 每 30 秒送廣播 ping（手機 `sysctl net.ipv4.icmp_echo_ignore_broadcasts=0`）＋`ff02::1` ping，監看要跨過 `:05:20` UTC。7.1-r27 起換鑰前後持續有回應、`Drop BC replay` 0 筆。7.3.7-r3（2026-12-03 23:04～12-04 05:21，`local/logs/rekey73/`）833 輪、9 次換鑰全通過。7.4_rc5（2026-12-07 20:44～12-08 05:44 台灣時間，`local/logs/rekey74/`）1434 輪、9 次換鑰，無斷線、`Drop BC replay` 0、ssh 0 失敗、單播 0 失敗。 |
| 狀態 | 已解決。陷阱：早期「測 20 分鐘沒重現」是因為測試期間沒經過換鑰時刻。 |
| 原始紀錄 | [docs/13](../13-硬體盤點-2026-12-01.md)、[docs/14](../14-已知問題第二輪-2026-12-01.md)、[docs/16](../16-交接-2026-12-02.md)、[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### WIFI-14 廣播／`ff02::1` 偶發單輪漏包

| 項目 | 內容 |
| --- | --- |
| 症狀 | 長時間監看中偶爾有一輪沒回應：7.3.7-r3 `ff02::1` 7 次（17:17、18:08、18:35、18:58、19:11、21:20、22:06:45 UTC）；7.4 1434 輪中廣播 4 次、`ff02::1` 4 次（16:28～20:49 UTC 零星）。都不在換鑰附近，下一輪就恢復。 |
| 根因 | 推測是省電模式下群播緩衝（DTIM）造成的偶發漏包，**未確認**。 |
| 解法 | 不處理（低影響）。 |
| 補丁／套件 | — |
| 上游查證 | — |
| 驗證 | 與換鑰無關；7.3、7.4 同性質。 |
| 狀態 | 已判斷為正常現象 |
| 原始紀錄 | [docs/14](../14-已知問題第二輪-2026-12-01.md)、[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### WIFI-15 Wi-Fi 省電與延遲

| 項目 | 內容 |
| --- | --- |
| 症狀 | 早期 802.11 省電是關的（手機 `eyesblue` 連線設 `powersave` 0／2，docs/13 時閒置未接電約 -200 mA）。開省電後 ping 平均約 40～50 ms、最高約 110 ms。 |
| 根因 | NetworkManager 沒有全域預設時沿用驅動預設（關）。延遲來自 power_save on 時 AP 的 DTIM 緩衝，不是 7.4 退化。 |
| 解法 | device 7-r16 新增 `60-begonia-wifi-powersave.conf`：`[connection-wifi-powersave] match-device=interface-name:wlan0`、`wifi.powersave=3`；手機上的 `eyesblue` 連線改回預設。延遲維持省電，不改。需要低延遲時可 `iw dev wlan0 set power_save off`（或連線設 `802-11-wireless.powersave 2`）。 |
| 補丁／套件 | `device-xiaomi-begonia` `NetworkManager-conf.d-wifi-powersave.conf`（7-r16）。 |
| 上游查證 | 文件未列出。 |
| 驗證 | 7.4_rc5-r0：power_save on 平均 40～50 ms、最高約 110 ms；off 時 30 次平均 1.9 ms、最高 3.3 ms。rekey74 單播 RTT 中位 17 ms、p90 47、p99 75、最高 98 ms。 |
| 狀態 | 已解決（確認原因，維持省電） |
| 原始紀錄 | [docs/13](../13-硬體盤點-2026-12-01.md)、[docs/17](../17-參考原廠補齊硬體-2026-12-02.md)、[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md)、[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### WIFI-16 Wi-Fi MAC 位址：不是 bootmac 的值（pmOS 設計，不是錯誤）

| 項目 | 內容 |
| --- | --- |
| 症狀 | bootmac 把 Wi-Fi MAC 設成 `02:00:a2:f3:45:58`（日誌顯示 `WLAN MAC address configured successfully`），但連線後 `wlan0` 是 `12:52:3e:5e:3d:b6`，跨開機固定；`ip link` 的 `permaddr` 是 `00:08:22:78:94:fb`。 |
| 根因 | 早期誤判為「gen4m 不接受從使用者空間改 MAC」。2026-12-09 查明：pmOS 的 `postmarketos-base-ui-networkmanager` 安裝 `/usr/lib/NetworkManager/conf.d/50-random-mac.conf`，設定 `wifi.scan-rand-mac-address=yes` 與 `wifi.cloned-mac-address=stable`（仿 Android：掃描用隨機 MAC，每個連線用一個固定的隨機 MAC）。NetworkManager 日誌：`set-hw-addr: set MAC address to 12:2D:11:C5:CA:A6 (scanning)`，接著 `set-cloned MAC address to 12:52:3E:5E:3D:B6 (stable)`。所以 gen4m 其實接受改 MAC，連線後看到的是 NM 依連線算出的穩定位址，bootmac 的值只在 NM 接手前存在。 |
| 解法 | 不修改，沿用 pmOS 預設（隱私保護）。需要固定、可預期的 MAC 時，對該連線設 `nmcli c modify <連線> 802-11-wireless.cloned-mac-address permanent`（用驅動的 permaddr）或指定位址。出廠 MAC（nvdata：Wi-Fi `1C:CC:D6:FD:D5:76`）依使用者決定**不讀**（與藍牙同，見 BT-04；docs/26 對照 Z01R 時再次確認）。 |
| 補丁／套件 | 無。`bootmac`（device `depends`）仍負責藍牙位址；Wi-Fi 位址由 NetworkManager 決定。 |
| 上游查證 | pmaports `postmarketos-base-ui-networkmanager`（`50-random-mac.conf`）、`bootmac`；pmaports 沒有任何裝置讀原廠 nvram／nvdata。 |
| 驗證 | 2026-12-09 手機（kernel 7.4_rc5-r2）`journalctl -u NetworkManager` 兩行 `set-hw-addr` 如上；`/sys/class/net/wlan0/addr_assign_type` = 3（使用者空間設定）。 |
| 狀態 | ✅ 已釐清（pmOS 預期行為） |
| 原始紀錄 | [docs/10](../10-藍牙-2026-12-01.md)、[docs/26](../26-Z01R修正比對-2026-12-06.md)、[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### WIFI-17 s2idle 會被 Wi-Fi 封包喚醒；MT662x wakeup source 偏多

| 項目 | 內容 |
| --- | --- |
| 症狀 | s2idle 能進入並恢復，但約 1.7 秒（7.3）／1.2 秒（7.4）就被喚醒；嘗試 deep 時 `Wakeup pending. Abort CPU freeze`。發布前檢查另見 wakeup source `MT662x` 4 分鐘 172 次。 |
| 根因 | wlan0 中斷是喚醒源，網路封包會喚醒系統（設計行為）。MT662x 偏多的原因文件未記載。 |
| 解法 | 不處理。手機當伺服器長時間開著時不用 s2idle，靠 Wi-Fi 省電、cpuidle、熄屏關 MM 電源域等降低耗電（見電源相關頁）。deep 休眠不可用，`mem_sleep_default=s2idle`。 |
| 補丁／套件 | — |
| 上游查證 | — |
| 驗證 | 7.4_rc5-r0：`rtcwake -m freeze -s 15` ×3，3/3 成功、`suspend_stats` fail 0，約 1.2 秒被 Wi-Fi 喚醒。 |
| 狀態 | ⚠️ 設計行為；MT662x 次數未調查 |
| 原始紀錄 | [docs/14](../14-已知問題第二輪-2026-12-01.md)、[docs/16](../16-交接-2026-12-02.md)、[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### WIFI-18 `systemd-resolved` 每次開機 core dump

| 項目 | 內容 |
| --- | --- |
| 症狀 | resolved 262.2 每次開機在 `Assertion failed: ifindex > 0 (../src/resolve/resolved-link.c: link_new: 42)` 中止，約 390 次開機每次一個 core dump。 |
| 根因 | gen4m 啟動時在 `register_netdev()` 之前就送出 wireless event（例如初始的 media disconnect，SIOCGIWAP），`wireless_send_event()` 以 RTM_NEWLINK、`ifi_index = 0` 送出；resolved 對每個不認識的 RTM_NEWLINK 建 link，遇到 0 就 assert。 |
| 解法 | `wext_indicate_wext_event()` 在 net device 尚未註冊時不送事件。 |
| 補丁／套件 | 0200 `begonia-wlan-gen4m-do-not-send-wireless-events-for-u`（7.3.7-r16）。 |
| 上游查證 | 主線 `wireless_send_event()` 不檢查（預期呼叫者只用已註冊裝置）；systemd 只在 networkd-wait-online 擋掉這種訊息（PR 11494），resolved main 分支至今沒有檢查；mt6785-mainline 沒有 gen4m。 |
| 驗證 | r16 開機後沒有 assertion、沒有 core dump；r17 也沒有新的。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) |

### WIFI-19 WMT／STP／BTIF 日誌清理

| 項目 | 內容 |
| --- | --- |
| 症狀 | 7.1-r28 開機 warn/err 223 行，大部分來自廠商驅動：每次 Wi-Fi／藍牙上電約 90 行 `[WMT-IC][I]`、`[HIF-SDIO][I]`、`[STP]…[I]`；`wmt_conf_parse: failed to parse 'wifi_config'` 等三則；`cannot find consys pinctrl`、`get consys pinctrl fail`、`host i2s/gps sync pin not defined`；`opfunc_pwr_on: already powered on`＋assert＋`OPID(1) type(4) fail`；`WMT HIF info added`、`Read CONSYS version id`、`NULL patchinfo pointer`、`not implemented yet hifType: 0x2`；每次藍牙傳輸十幾行 BTIF DMA／時脈訊息、`Missed N kernel messages`；`wmt_lib_ps_handler: N callbacks suppressed`、`mtk_axi_interrupt: …` 每 2 秒一次；`trace_printk() being used ... DEBUG kernel` 通知。 |
| 根因 | INFO／LOUD 巨集用 `osal_warn_print`（pr_warn）；設定檔沒設的欄位在除錯輸出時被當錯誤；GPS LNA pinctrl 只有 GPS 用（未移植），SoC 本來就沒有這些腳位；`opfunc_pwr_on` 是真的競態（Wi-Fi 開啟前排入的 WMT 上電執行時，藍牙已把 WMT 開好）；正常流程用錯誤等級；BTIF 預設 log 等級是 LOUD（minorum 匯入版本，原廠 begonia-r-oss 為 INFO）；`__ratelimit()` 包 `pr_debug()`，ratelimit 本身每 2 秒印一次；驅動用了 `trace_printk()`。 |
| 解法 | 0144：BTIF 改回 INFO、改用 `pr_debug_ratelimited()`；0147：不用 `trace_printk()`；0148：新增 `osal_info_print`，INFO→pr_info、LOUD→pr_debug；0149：未設欄位改 debug；0150：consys pin 訊息改 info／debug；0151：WMT 已是 FUNC_ON 時視為成功（修競態）；0152：正常步驟改 info／debug。gen4m 的 INFO log 是 `pr_debug`，要看時用 dynamic_debug（例如 `options wlan_gen4m dyndbg=+p`）。 |
| 補丁／套件 | 0144（7.1：0029，7.1-r27）、0147～0152（7.1：0032～0037，7.1-r30）。 |
| 上游查證 | 原廠 begonia-r-oss 的 BTIF 等級；pmOS `10-postmarketos.conf`（journal 1 GB 上限，不需改）。 |
| 驗證 | 7.1-r30 warn/err 223 → 65 行，`already powered on` 不再出現。7.4_rc5 開機 warn＋err 約 20 行。 |
| 狀態 | 已解決。仍保留的 WMT 訊息見 WIFI-20、WIFI-21。 |
| 原始紀錄 | [docs/14](../14-已知問題第二輪-2026-12-01.md)、[docs/15](../15-dmesg清查-2026-12-01.md)、[docs/16](../16-交接-2026-12-02.md)、[docs/18](../18-Linux7.3-rebase-2026-12-03.md)；[docs/35](../35-發布前修正詳述-2026-12-18.md) 第 14 項 |
| 後續 | kernel 7.4_rc5-r14（0253）：STP Not Ready、晶片版本、wake lock 計數、WLAN probe 成功、關閉埠、BTIF 時脈指標等正常狀態改為 info／debug（計數為負仍警告），EMI MPU 訊息縮短；r14 開機 warning 以上剩 4 種固定訊息（未發布）。 |

### WIFI-20 WMT 開機逾時（3 行 err）與每小時 `WMT_OPID_UTC_TIME_SYNC fail`

| 項目 | 內容 |
| --- | --- |
| 症狀 | 每次開機 dmesg 固定 3 行 err（docs/29 稱「WMT 開機逾時，已知」，7.3.7-r21 與 7.4 相同）。2026-12-08 在 7.4_rc5 手機上以 `journalctl -k -p err` 讀到的原文（開機約 8.9 秒）：`[E]osal_wait_for_signal_timeout:wait completion timeout, show mtk_wmtd backtrace:`、`[E]osal_wait_for_signal_timeout:        duration:0ms, sched(x0/r0/i0)`、`[HIF-SDIO][E]wmt_lib_put_act_op(1698):opId(30) completion timeout`。另外開機後每小時一行 warn：`[HIF-SDIO][W]wmt_lib_utc_time_sync:WMT_OPID_UTC_TIME_SYNC fail(0)`（同時有 `wmtd_thread:opid (0x1e) failed, iRet(-1)`）。 |
| 根因 | 廠商 `wmt_core.h` 中 `WMT_OPID_UTC_TIME_SYNC = 30`（0x1e），所以開機那 3 行與每小時的警告是**同一個操作**：WMT 把系統時間送給 conn MCU（WIFI-08 提到的 UTC 同步計時器）。廠商 `wmt_core.c` 裡 opId 30 的處理函式只有在 `CONFIG_MTK_CONNSYS_DEDICATED_LOG_PATH` 有定義時才實作，否則直接回傳失敗；而這個選項在樹裡**沒有任何 Kconfig 項目**，所以永遠不會成立，同步每次都必定失敗。這個時間只用來給 connsys 韌體日誌加時間戳（日誌路徑也同樣沒有建），與 Wi-Fi、藍牙功能無關。 |
| 解法 | kernel 補丁 0223：`wmt_lib_utc_time_sync()` 在 `!IS_ENABLED(CONFIG_MTK_CONNSYS_DEDICATED_LOG_PATH)` 時直接回傳 0，不送這個必定失敗的操作。原本 2026-12-08 使用者決定「維持現狀、不降級」，2026-12-09 使用者要求發布前修掉，改為不送出而不是降低訊息等級。 |
| 補丁／套件 | 0223（kernel 7.4_rc5-r4；repo `pmaports-patches/linux-7.4/0028-…`）。 |
| 上游查證 | Linux 主線沒有 WMT 驅動（這是 VENDOR IMPORT 帶進來的廠商驅動，見 WIFI-01 起各節）；在廠商 `wmt_core.c`、`wmt_lib.c` 與整個 kernel 樹搜尋 `MTK_CONNSYS_DEDICATED_LOG_PATH`，只有 `#ifdef`，沒有 Kconfig 定義。原廠 begonia-r-oss 是否在 defconfig 以其他方式定義它：未確認。 |
| 驗證 | 2026-12-09 kernel r4 實機：開機後 err 等級 0 行（r2 為這 3 行），warn＋err 17 行（r2 為 20 行）；`opId(30)`／`UTC_TIME_SYNC` 不再出現。Wi-Fi 開機自動連線正常。 |
| 狀態 | ✅ 已解決（kernel 7.4_rc5-r4） |
| 原始紀錄 | [docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### WIFI-21 其他保留的 WMT／STP 訊息（`wmt_dev_rx_timeout`、STP-PSM、wakelock、STP Not Ready）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 1. `[HIF-SDIO][E]wmt_dev_rx_timeout: gRxCount != 0 (1), reset it!`：藍牙啟動時一次；7.4 長時間測試中開機後約 2.2 h、8.1 h 各一次。2. `psm_core.c, 228, (!RB_EMPTY(pOpQ))`／`RB_GET fail`／`Get op from activeQ fail, maybe disable/enable psm`：7.4 10 輪重開第 5 輪開機約 10 秒一次。3. `[WMT-PLAT][W]wmt_plat_wake_lock_ctrl:WMT-PLAT: wakelock status(1), counter(N)`：7.4 第 4 輪多出。4. `[STP] mtk_wcn_stp_psm_enable/disable:[W] STP Not Ready, Dont do Sleep/Wakeup`：開機時。 |
| 根因 | 1. `wmt_dev_rx_event_cb()` 每收一次 RX 通知加 1，`wmt_dev_rx_timeout()` 取資料後減 1；一次等待收到兩次通知就印這行並歸零，資料另外讀取（7.1 時期就有）。2. PSM 執行緒被喚醒時 active 佇列已空，取不到工作就回迴圈等待；開機時 WMT 反覆開關 PSM，屬時序訊息；7.3 是否也偶發**未確認**。3. 原因文件未記載。4. WMT 啟動過程的暫時狀態（warn 等級）。docs/16 曾列「WMT／STP `[W]` 訊息降級、psm assert」待辦，docs/23 r16 時仍未處理。 |
| 解法 | 1. **使用者決定維持現狀，不降級**。2～4. 不處理（判斷無害）。 |
| 補丁／套件 | — |
| 上游查證 | 廠商 `psm_core.c`、WMT 原始碼。 |
| 驗證 | 出現前後 Wi-Fi／藍牙無異常。 |
| 狀態 | 使用者決定不做／未解決（判斷無害） |
| 原始紀錄 | [docs/15](../15-dmesg清查-2026-12-01.md)、[docs/16](../16-交接-2026-12-02.md)、[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md)、[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### WIFI-22 WMT（connsys）溫度查詢失敗時回假值

| 項目 | 內容 |
| --- | --- |
| 症狀 | WMT 溫度查詢失敗仍回傳數值；輪詢訊息洗 log。 |
| 根因 | 廠商 WMT 失敗路徑回假值。 |
| 解法 | 查詢失敗時回錯誤、不回假值；輪詢訊息降為 debug。CONNSYS 溫度區的 DT 在 0207。 |
| 補丁／套件 | 0206 `begonia-connectivity-WMT-thermal-zone-errors-and-log`、0207（7.3.7-r18）。 |
| 上游查證 | 文件未記載。 |
| 驗證 | 7.3.7-r18 實測 connsys 41 °C。 |
| 狀態 | 已解決（溫度相關細節見[溫度頁](POWER.md)） |
| 原始紀錄 | [docs/24](../24-周邊收尾-2026-12-05.md) |

### WIFI-23 常開電源（vmodem 等）與 Wi-Fi 的關係；閒置重置曾誤歸咎 Wi-Fi

| 項目 | 內容 |
| --- | --- |
| 症狀 | 1. 7.1 開機約 30 秒 SoC 重置（最後一行 `vmodem`／`vsram_md`／`vapu`／`vrf18`／`vbif28: disabling`）。2. 7.1 後期手機閒置數十秒到數分鐘後自行重置，docs/17 實驗：擋掉 connsys 模組（`/etc/modprobe.d/debug-no-connsys.conf`）10/10 不重置、擋 `btmtk_wmt` 6 輪 4 次重置、擋 `wlan_gen4m` 10/10 不重置，因而先後歸咎 connsys、gen4m、FW own、STP PSM。 |
| 根因 | 1. 這些都**不是 Wi-Fi 的電源**：regulator late cleanup 在 30 秒關掉沒有使用者的 vmodem、vsram_md（數據機）、vapu（MT6360 BUCK1，原廠叫 VMDLA）、vrf18、vbif28；LK 讓它們帶電，關掉就約一半機率 SoC 重置。原廠 `mt6359_regulator_disable()` 會拒絕關 `use_count == 0` 的 regulator，主線不會。Wi-Fi／藍牙用的是 VCN18／VCN33，由 WMT 自己開關。2. docs/18 更正：真正原因是 DT 的看門狗 bark 中斷讓實際逾時只剩 15 秒，加上 NTP 校時調整時鐘頻率，使 systemd 每 15 秒的餵狗略晚。「不載入 Wi-Fi 就不重置」只是因為沒有網路就沒有校時。docs/18 開 `options wlan_gen4m dyndbg=+p` 跑 10 輪（6/10 重置），重置前都只有例行統計與 ARP，沒有 Wi-Fi 問題。 |
| 解法 | 1. 0118（7.1：0003）vmodem `regulator-always-on`；之後 vsram_md、vapu、vrf18、vbif28 也設為常開（[電源頁](POWER.md)）。vmodem 常開會耗電，根本作法是正確關閉並隔離 MD 電源域或把 vmodem 設為 MD 域 supply，**未做**，測試需使用者在場（失敗會每次開機重置，要進 fastboot 救）。2. 7.3.7-r1 0176 移除看門狗 bark 中斷（[看門狗頁](BOOT.md)）。docs/17 對 connsys／gen4m 的推測全部作廢；當時的除錯補丁（`9997-debug-gen4m-no-fw-own.patch`、`9998-debug-wmt-ps-param.patch`）未提交。 |
| 補丁／套件 | 0118；（電源、[看門狗頁](BOOT.md)的補丁）。 |
| 上游查證 | 主線 `mt6358.dtsi`、`mt8195-demo.dts` 的 always-on 用法；原廠 regulator 與 eccci；kalpakprod/mt6785-linux（同 SoC、同 WMT＋gen4m，v0.2.2 連續 5 天 8 小時不重開）。 |
| 驗證 | r42 全新開機 23 輪 0 重置；7.3 關校時 0/10、開校時 6/10 重置，移除 bark 後正常；7.4 連續重開＋閒置 10 輪全過、每輪 Wi-Fi 連線。 |
| 狀態 | 已解決（vmodem 耗電：未解決） |
| 原始紀錄 | [docs/06](../06-Linux7.1移植與Wi-Fi-2026-12-01.md)、[docs/11](../11-已知問題修正-2026-12-01.md)、[docs/14](../14-已知問題第二輪-2026-12-01.md)、[docs/16](../16-交接-2026-12-02.md)、[docs/17](../17-參考原廠補齊硬體-2026-12-02.md)、[docs/18](../18-Linux7.3-rebase-2026-12-03.md)、[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### BT-01 主線沒有 MT6785 藍牙驅動：自寫 `btmtk_wmt`

| 項目 | 內容 |
| --- | --- |
| 症狀 | Wi-Fi 用廠商 `wmt_drv`，但沒有 BlueZ 能用的 `hci0`。 |
| 根因 | 主線 `drivers/bluetooth` 沒有 MT66xx／CONNAC1 CONSYS 藍牙；`btmtk.h` 韌體清單只有 MT7622／7663／7668／79xx。原廠 begonia 驅動只提供 `/dev/stpbt` 字元裝置給 Android HAL。MR !2 也沒有藍牙。 |
| 解法 | 新增約 280 行的 `drivers/misc/mediatek/connectivity/bt/btmtk_wmt.c`：open 時 `mtk_wcn_wmt_func_on(WMTDRV_TYPE_BT)`、註冊 RX hook、`mtk_wcn_stp_set_bluez` 切 BlueZ 模式；TX 前置 H4 類型後經 workqueue `mtk_wcn_stp_send_data(..., BT_TASK_INDX)`；RX 用主線 `h4_recv_buf()` 重組（STP 分段也由它處理）；`set_bdaddr = btmtk_set_bdaddr`（廠商命令 0xfc1a）；WMT 整顆重置時 `hci_reset_dev()`。Kconfig `CONFIG_MTK_WMT_BT`（依賴 `MTK_WMT_DRV`、`BT_HCIUART_H4`，選 `BT_MTK`）。後續修正見 BT-02～BT-05、BT-10。 |
| 補丁／套件 | 0129 `begonia-bt-Bluetooth-HCI-driver-over-the-vendor-WMT-`（7.1：0013，kernel 7.1-r7 起）。 |
| 上游查證 | Linux mainline／linux-next `drivers/bluetooth`；主線 `btmtkuart`（不採用，見「試過但不採用」）；mt6785-mainline／minorum `begonia-conn-wifi`（無 BT）；小米 MiCode/MTK_kernel_modules `begonia-r-oss` `connectivity/bt/mt66xx/legacy/stp_chrdev_bt.c`；MediaTek conn_soc BSP 的 `MTK_BT_HCI`（frank-w/BPI-Router-Linux，MT7623／BPI-R2，**作為實作依據**）；bluebinder（不適用）；郵件列表（lore 403，未確認）。docs/12 確認保留，列為可回饋 MR !2。 |
| 驗證 | 7.1-r12 掃描、BLE 滑鼠配對成功；`btmgmt info`：manufacturer 70（MediaTek）、HCI version 9（5.0）、BR/EDR＋LE。7.4_rc5-r0 hci0 UP RUNNING。 |
| 狀態 | 已解決（自有驅動） |
| 原始紀錄 | [docs/10](../10-藍牙-2026-12-01.md)、[docs/12](../12-自寫機制清查-2026-12-01.md)、[docs/13](../13-硬體盤點-2026-12-01.md) |

### BT-02 BlueZ 看不到 hci0：Read Synchronization Train Parameters 回 unknown command

| 項目 | 內容 |
| --- | --- |
| 症狀 | 7.1-r8：`hci0` 出現但 BlueZ 看不到；核心送 0x0c77 時控制器回 unknown command（-56），初始化中止。 |
| 根因 | 控制器在 LMP features 第 2 頁宣稱支援 Synchronization Train，實際不支援。 |
| 解法 | 驅動設 `HCI_QUIRK_BROKEN_LOCAL_EXT_FEATURES_PAGE_2`（主線 btrtl 對 RTL8723CS 的同樣處理）。開機會印 `Bluetooth: hci0: broken local ext features page 2`：上游刻意用 `bt_dev_warn` 標示 quirk，要改 core 才能消失，**決定不修**。（docs/15 寫成「0014 設的 quirk」，實際是 0013。） |
| 補丁／套件 | 0129（7.1-r10 修改 0013）。 |
| 上游查證 | 主線 btrtl；藍牙 core。 |
| 驗證 | `btmgmt info` powered，Wi-Fi 同時正常。2026-12-08 7.4 開機約 10.6 秒仍印此行（預期）。 |
| 狀態 | 已解決（警告保留） |
| 原始紀錄 | [docs/10](../10-藍牙-2026-12-01.md)、[docs/15](../15-dmesg清查-2026-12-01.md)、[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) |

### BT-03 掃描收不到任何裝置（LE 事件遮罩錯）

| 項目 | 內容 |
| --- | --- |
| 症狀 | btmon 顯示 LE Set Scan Enable、Inquiry 都 Success，Inquiry Complete 正常，但沒有任何 Advertising Report／Inquiry Result；關 Wi-Fi 也一樣（不是共存問題）。 |
| 根因 | Read Local Supported Commands 回應的 octet 25～28 全 0（所有基本 LE 命令），實際都能用；核心 `hci_le_set_event_mask_sync()` 據此把 LE Set Event Mask 設成 `0x0a0fd0`，LE Advertising Report、LE Connection Complete 被遮掉。手動設全開或送 HCI Reset 回預設就收得到。 |
| 解法 | 驅動收到 0x1002 的 Command Complete 時，若 octet 25～28 全 0 而後面有 LE 命令，補上規格定義的位元（`f7 ff ff 7f`）。主線沒有對應 quirk，也沒有驅動修改 `hdev->commands`，所以限定在此 out-of-tree 驅動。 |
| 補丁／套件 | 0129（7.1-r12 修改 0013）。 |
| 上游查證 | 主線 `hci_sync.c`。曾懷疑缺 Android HAL 的射頻初始化命令，查證後不是原因（見「試過但不採用」）。 |
| 驗證 | 7.1-r12 `btmgmt find` 11 個 LE 裝置（RSSI -52～-94 dBm），Wi-Fi 同時連線；Logitech M585/M590（BLE HID）配對、綁定、信任，出現 Mouse／Keyboard 輸入裝置，15 秒 2233 個輸入事件，GATT 電量 100%。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/10](../10-藍牙-2026-12-01.md) |

### BT-04 BD 位址是韌體預設：改用 bootmac

| 項目 | 內容 |
| --- | --- |
| 症狀 | BD 位址 `00:00:46:76:63:01`（MTK nvram 預設格式 `00:00:46:xx:xx:01`，每支 begonia 相同），不是手機原本位址。 |
| 根因 | 原廠由 Android HAL 從 nvram 讀出後設定，Linux 下沒人設。 |
| 解法 | 驅動把 `00:00:46:xx:xx:01` 視為無效（設 `HCI_QUIRK_INVALID_BDADDR`），每次 open 重跑 setup（`HCI_QUIRK_NON_PERSISTENT_SETUP` 的概念）；device 7-r4 `depends` 加 `bootmac`（pmOS 依 `androidboot.serialno` 產生固定位址）。曾考慮寫服務讀 nvdata `BT_Addr`（`1C:CC:D6:F6:29:34`）再 `btmgmt public-addr`，依使用者指示改用 pmOS 原生 bootmac，不自寫服務；docs/26 對照 Z01R（用出廠位址）後仍維持 bootmac。 |
| 補丁／套件 | 0129（7.1-r14 修改 0013）；`device-xiaomi-begonia` 7-r4 起 `depends="… bootmac"`。 |
| 上游查證 | pmaports `bootmac`（多個 device 套件使用）；pmaports 沒有任何裝置讀原廠 nvram／nvdata；主線 `hci_sync.c` 的 INVALID_BDADDR／NON_PERSISTENT_SETUP。 |
| 驗證 | 7.1-r14＋7-r4：位址 `02:00:06:AA:23:C0`，掃描 12 秒 13 筆。位址改變後，之前配對的裝置要重新配對；Logitech 滑鼠每次重新進入配對模式會把自己位址最後一個位元組加一（`D9:56:3F:95:98:05` → `…:06`），屬裝置行為。冷開機不重啟 bluetoothd：BlueZ 把綁定滑鼠加入 LE 接受清單並被動掃描，滑鼠一動送 ADV_DIRECT_IND，開機約 18.6 秒自動重連；使用者回報關機 30 分鐘後再開也會自動重連。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/10](../10-藍牙-2026-12-01.md)、[docs/13](../13-硬體盤點-2026-12-01.md)、[docs/26](../26-Z01R修正比對-2026-12-06.md) |

### BT-05 藍牙先上電時 `no hif info`

| 項目 | 內容 |
| --- | --- |
| 症狀 | 藍牙比 Wi-Fi 先上電時出現 `no hif info`，藍牙起不來。 |
| 根因 | WMT 只在 `/dev/wmtWifi` 被觸發時才註冊 BTIF 為 STP 傳輸。 |
| 解法 | WMT 模組初始化時就註冊 BTIF 為 STP 傳輸。 |
| 補丁／套件 | 0135 `begonia-wifi-set-the-WMT-STP-transport-at-module-ini`（7.1：0019，7.1-r14）。 |
| 上游查證 | 主線沒有 WMT。 |
| 驗證 | 7.1-r14／r17 藍牙先載入可用。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/10](../10-藍牙-2026-12-01.md) |

### BT-06 `btmtk_wmt` 自動載入

| 項目 | 內容 |
| --- | --- |
| 症狀 | 驅動不會自動 probe。device 7-r3 用 `modules-load.conf` 讓藍牙先載入時，只有藍牙在用晶片，bootmac 關開藍牙時 WMT 把整顆晶片斷電，重新上電失敗（`get hwcode (chip id) fail`），連 Wi-Fi 也起不來。 |
| 根因 | CONN 晶片斷電後無法再上電（WIFI-11）。 |
| 解法 | device 7-r4 暫時改由 `mediatek-wifi` 在 Wi-Fi 打開後 `modprobe btmtk_wmt`；WIFI-11 修好後 device 7-r5 改回 `modules-load.conf`（pmOS 原生機制，`devicepkg-dev` 支援）。 |
| 補丁／套件 | `device-xiaomi-begonia` `modules-load.conf`（內容 `btmtk_wmt`）。 |
| 上游查證 | `devicepkg-dev` 的 `modules-load.conf` 支援；docs/12 確認保留。 |
| 驗證 | 7.1-r17＋7-r5：開機藍牙先載入、bootmac 關開藍牙，Wi-Fi 正常連線。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/10](../10-藍牙-2026-12-01.md)、[docs/11](../11-已知問題修正-2026-12-01.md)、[docs/12](../12-自寫機制清查-2026-12-01.md) |

### BT-07 kernel 沒有 RFCOMM／BNEP

| 項目 | 內容 |
| --- | --- |
| 症狀 | bluetoothd：`Unable to connect Hands-Free Voice gateway: socket(STREAM, RFCOMM): Protocol not supported`。沒有 HFP／HSP、SPP、OBEX、PAN。 |
| 根因 | kernel config 由 arm64 defconfig 衍生，只有 `BT`、`BT_HIDP`；上游 pmaports mt6785 config 也沒開（上游此 SoC 本來沒有藍牙驅動）。pmaports kconfigcheck 不要求 RFCOMM，但 244 個 kernel config 有開。 |
| 解法 | kernel 7.3.7-r2 開 `BT_RFCOMM=m`、`BT_RFCOMM_TTY=y`、`BT_BNEP=m`、`BT_BNEP_MC_FILTER=y`、`BT_BNEP_PROTO_FILTER=y`（config 與 `pmos.config` 片段）；`BT_LE` 照 defconfig 不開（BLE 滑鼠已可用）。 |
| 補丁／套件 | kernel config（VM pmaports `495a4b812a`，repo `pmaports-patches/linux-7.3/0004-…`）；7.4 config 相同。 |
| 上游查證 | arm64 defconfig、上游 pmaports（origin/main）mt6785 config、pmaports 其他 kernel config。 |
| 驗證 | 重開正常、無失敗服務；`rfcomm`、`bnep` 自動載入，bluetoothd 不再報錯；PulseAudio 耳機 card 多了 `handsfree_head_unit`。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/19](../19-音效UCM-2026-12-03.md) |

### BT-08 BR/EDR 與 A2DP 播放、與 Wi-Fi 共存

| 項目 | 內容 |
| --- | --- |
| 症狀 | docs/10、13、16 時 BR/EDR 未測（手邊沒有傳統藍牙裝置）。實測時第一次 connect 失敗：`a2dp-sink profile connect failed … Protocol not available`。 |
| 根因 | PulseAudio 預設閒置 20 秒自動結束，藍牙 MediaEndpoint 隨之註銷（測試方法問題）。 |
| 解法 | 測試時 `pulseaudio --start --exit-idle-time=-1` 並保持 ssh 連線。配對：`bluetoothctl` 中 `scan bredr`、`agent NoInputNoOutput`、`pair`／`trust`／`connect`。PulseAudio 用本專案版 `pulseaudio@begonia`＋`pulseaudio-bluez@begonia`（官方版登出時中止，見[音效頁](AUDIO.md)）。 |
| 補丁／套件 | 0129；BT-07 的 config。 |
| 上游查證 | — |
| 驗證 | 7.3.7-r2，耳機 QCY T20（`QCY AilyPods`，Class 0x240404）：Paired、Bonded、A2DP（SBC）連線，sink 音量 30% 三段測試音清楚。共存：A2DP 連播 3 分鐘、Mac 每 0.2 秒 ping、第 30 秒起 scp 100 MB：全程不斷音，scp 6.3 秒（約 127 Mbit/s），ping 984 掉 2（0.2%），平均 5.8 ms，50～613 ms 延遲只在 scp 那 6 秒。BLE 與基本共存在 7.1-r10／r12 已驗證；長時間共存壓力測試未記錄。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/10](../10-藍牙-2026-12-01.md)、[docs/13](../13-硬體盤點-2026-12-01.md)、[docs/16](../16-交接-2026-12-02.md)、[docs/19](../19-音效UCM-2026-12-03.md) |

### BT-09 藍牙通話聲音（HFP）不做

| 項目 | 內容 |
| --- | --- |
| 症狀 | 切到 HFP 後建立 16 kHz 單聲道 sink／source，btmon 看到 `Enhanced Setup Synchronous Connection`（Data Path = HCI）與 `Synchronous Connect Complete` 成功（eSCO、Air mode Transparent），但 `hciconfig` 的 sco rx／tx 一直是 0，錄音沒有樣本。 |
| 根因 | MediaTek connsys 的 SCO 語音走 BTCVSD（與 connsys 共用記憶體），不走 HCI。上游有 `sound/soc/mediatek/common/mtk-btcvsd.c`（`mediatek,mtk-btcvsd-snd`，有 binding，DT 參數可沿用原廠），但沒有 DTS 使用，也沒有 machine driver 接上它；接上後也只是獨立 ALSA PCM，PulseAudio 只支援經 HCI socket 的 SCO。 |
| 解法 | 要做就得換 PipeWire（bluez5 SCO offload）或自寫橋接，屬架構選擇。2026-12-03 先擱置；**2026-12-05 使用者決定不做**，音效後端維持 PulseAudio。A2DP 不受影響。 |
| 補丁／套件 | — |
| 上游查證 | 上游 `mtk-btcvsd.c` 與 binding、原廠 DT、PulseAudio／PipeWire 能力。 |
| 驗證 | — |
| 狀態 | 🚫 使用者決定不做 |
| 原始紀錄 | [docs/19](../19-音效UCM-2026-12-03.md)、[docs/24](../24-周邊收尾-2026-12-05.md) |

### BT-10 遠端喚醒：`Bad flag given (0x1) vs supported (0x6)`

| 項目 | 內容 |
| --- | --- |
| 症狀 | BlueZ 設 HID 裝置「可喚醒」被拒：`set_wake_allowed_complete() ... Invalid Parameters`；dmesg `Bluetooth: hci0: Bad flag given (0x1) vs supported (0x6)`。docs/16 列為「藍牙沒有遠端喚醒」。 |
| 根因 | 驅動沒有 `hdev->wakeup` 回呼，HCI core 不提供 `HCI_CONN_FLAG_REMOTE_WAKEUP`；BlueZ 在讀到支援旗標前就從 profile 設 remote wakeup。 |
| 解法 | WMT 核心已用 `enable_irq_wake()` 武裝 BTIF 喚醒中斷，控制器可喚醒 SoC；驅動照 `hci_serdev`（`hci_uart_wakeup()`）回報可喚醒。 |
| 補丁／套件 | 0191 `begonia-bt-report-the-controller-as-able-to-wake-the`（7.3.7-r16）。 |
| 上游查證 | `hci_serdev.c`、`btmtksdio.c`、`btusb.c` 都實作 `hdev->wakeup`；BlueZ master `adapter_set_device_flags()` 只在核心回報後才檢查支援旗標。 |
| 驗證 | 到場：熄屏時移動 Logitech M585/M590 滑鼠，螢幕亮起，沒有 DSI 錯誤。2026-12-08 7.4 開機 kernel log 沒有 `Bad flag`。**從系統休眠（s2idle）經藍牙喚醒未測**（提交訊息也註明）。 |
| 狀態 | 已解決（熄屏喚醒）；s2idle 喚醒未測 |
| 原始紀錄 | [docs/10](../10-藍牙-2026-12-01.md)、[docs/15](../15-dmesg清查-2026-12-01.md)、[docs/16](../16-交接-2026-12-02.md)、[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) |

### NET-01 `nm-initrd-generator.sh failed with exit status 1`

| 項目 | 內容 |
| --- | --- |
| 症狀 | 開機 journal：`nm-initrd-generator.sh failed with exit status 1`。 |
| 根因 | NetworkManager 1.58 的 generator 是 `#!/bin/bash`，Nura `extra-repos/systemd/networkmanager` 的 `-systemd` 子套件沒相依 bash，手機沒裝 bash。實際無影響（initrd unit 有 `ConditionPathExists=/run/NetworkManager/initrd/neednet`）。 |
| 解法 | docs/17 時不修；docs/23 改 networkmanager 套件，generator 改用 POSIX sh。 |
| 補丁／套件 | networkmanager r3（pmaports `86bdff45b5`）。 |
| 上游查證 | Nura extra-repos networkmanager。送回 Nura 上游：待使用者同意。 |
| 驗證 | 7.3.7-r16 後開機警告清單不含此項。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/15](../15-dmesg清查-2026-12-01.md)、[docs/17](../17-參考原廠補齊硬體-2026-12-02.md)、[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) |

### NET-02 手機 DNS：DNSSEC 驗證失敗、`apk` 解析不到；resolved 降級訊息

| 項目 | 內容 |
| --- | --- |
| 症狀 | systemd-resolved 對中華電信 DNS（168.95.x）DNSSEC 驗證失敗（`failed-auxiliary`），手機無法直接 `apk add`（當時藍牙套件只能從 VM 下載）。7.4 發布前檢查時 resolved 仍印 DNSSEC／EDNS0 降級訊息。 |
| 根因 | 手機上 NetworkManager 靜態設定的第二台 DNS 誤植為不回應的 `168.95.192.199`；resolved 對它逾時後降級成不帶 EDNS0／DO 的 UDP，DNSSEC 就失敗。發布前檢查的降級訊息判斷為區網 DNS 環境造成。 |
| 解法 | 手機設定（非套件）：`nmcli con mod eyesblue ipv4.dns "168.95.192.1 168.95.1.1"`。修好之前的變通：從 VM 下載 bluez、bluez-btmgmt、bluez-systemd、bluez-btmon、networkmanager-bluetooth、pulseaudio-bluez、sbc，以簽章過的 APKINDEX `C:` 雜湊逐一核對後才 `--allow-untrusted` 安裝。降級訊息不處理。 |
| 補丁／套件 | —（本機設定） |
| 上游查證 | `dig` 確認 HiNet 兩台都回 RRSIG。 |
| 驗證 | 手機可直接 `apk add`。注意 `nmcli dev reapply` 的瞬間第一個查詢可能失敗一次。 |
| 狀態 | 已解決（環境／本機設定） |
| 原始紀錄 | [docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)、[docs/10](../10-藍牙-2026-12-01.md)、[docs/11](../11-已知問題修正-2026-12-01.md)、[docs/14](../14-已知問題第二輪-2026-12-01.md)、[docs/16](../16-交接-2026-12-02.md)、[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### NET-03 關機時 NetworkManager `nm_dispatcher` 啟動失敗、MAC 還原 EFAULT

| 項目 | 內容 |
| --- | --- |
| 症狀 | 關機時 NetworkManager 啟動 `nm_dispatcher` 失敗（`unit is invalid`），也無法把 MAC 還原成 permanent（EFAULT）。只在關機時出現。 |
| 根因 | **未確認**。早期推測與「gen4m 不接受改 MAC」有關，但 WIFI-16 已查明 gen4m 接受 NetworkManager 改 MAC，這個推測不成立；EFAULT 的真正原因未查。 |
| 解法 | 未處理。 |
| 補丁／套件 | — |
| 上游查證 | 文件未記載。 |
| 驗證 | — |
| 狀態 | ❌ 未解決 |
| 原始紀錄 | [docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### NET-04 USB 網路（接電腦，172.16.42.1）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 需要 Wi-Fi 以外的備援連線。陷阱：1. docs/17 用 USB 網路監看時，`172.16.42.1` 送來的 ssh 主機金鑰與手機不同。2. docs/20 救援時 Mac 同時接另一台 pmOS 裝置，兩個介面都是 `172.16.42.2`，IP 衝突。 |
| 根因 | pmOS 預設 USB 網路（gadget `usb0`）位址固定，兩台 pmOS 裝置同時接同一台電腦就衝突；主機金鑰不同的原因**未確認**（可能是別的裝置）。 |
| 解法 | 手機 `user@172.16.42.1` 可 ssh，作為 Wi-Fi 之外的備援。IP 衝突時改用 begonia 介面的 IPv6 link-local 位址連線。監看閒置重置時不用 USB 網路（docs/17）。 |
| 補丁／套件 | pmOS 預設（不需另外打包）。 |
| 上游查證 | — |
| 驗證 | docs/03 SSH 正常；docs/20 r4 救援時經 link-local ssh 後 `apk add --allow-untrusted` 舊版 kernel 套件恢復。 |
| 對照 Z01R（2026-12-17） | Z01R 接 hub 開機後改接電腦拿不到 172.16.42.2：`unudhcpd@usb0` 有 `ConditionPathExistsGlob=/sys/class/udc/*`，dwc3 在 host 模式會移除 UDC，服務開機時被跳過。**begonia 不需要這個修正**：mtu3 開機就註冊 UDC，切到 host 也不移除（`mtu3_plat.c`；手機角色為 host 時 `/sys/class/udc` 仍有 `11201000.usb`、unudhcpd 執行中）。r11 接 Mac 曾取得 172.16.42.2；12-17（r13）同一次開機內實測：接著 hub 開機 → 改接 Mac，Mac 取得 172.16.42.2，ping 5/5、SSH 正常，unudhcpd 沒有重啟過。 |
| 狀態 | 已解決；主機金鑰不同：未查 |
| 原始紀錄 | [docs/03](../03-WiFi與OTG最小整合-2026-11-30.md)、[docs/16](../16-交接-2026-12-02.md)、[docs/17](../17-參考原廠補齊硬體-2026-12-02.md)、[docs/20](../20-開機黑屏-2026-12-03.md) |

### NET-05 測試副作用：休眠測試後 Wi-Fi 保持關閉

| 項目 | 內容 |
| --- | --- |
| 症狀 | 休眠測試後 Wi-Fi 沒恢復。 |
| 根因 | NetworkManager 記住了測試腳本設的「Wi-Fi 關閉」。 |
| 解法 | `nmcli radio wifi on`。 |
| 補丁／套件 | — |
| 上游查證 | — |
| 驗證 | 恢復。 |
| 狀態 | 已解決（不是 bug） |
| 原始紀錄 | [docs/14](../14-已知問題第二輪-2026-12-01.md) |

### NET-06 開機約 4 小時後 SSH 連不進去

| 項目 | 內容 |
| --- | --- |
| 症狀 | 7.1-r5 某次開機跑約 3 小時 55 分，最後有人按電源鍵後紀錄中斷、手機停在 fastboot；那段時間 SSH 連不進，但 NetworkManager 每 5 分鐘的連線檢查都有 DNS 回應（當時 Wi-Fi 省電關閉），無 panic 紀錄。 |
| 根因 | **未確認**。之後找到的閒置重置根因（看門狗 bark＋NTP，WIFI-23）是否與此有關也未確認。 |
| 解法 | 之後觀察；7.4 長時間測試（rekey74，9 小時、每約 8 分鐘 ssh）ssh 0 失敗。 |
| 補丁／套件 | — |
| 上游查證 | — |
| 驗證 | 7.4 rekey74 未再出現。 |
| 狀態 | 未重現 |
| 原始紀錄 | [docs/11](../11-已知問題修正-2026-12-01.md)、[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |


### NET-07 網路芳鄰（SMB）一律用 kernel CIFS 掛載

| 項目 | 內容 |
| --- | --- |
| 症狀 | 從檔案管理員（Thunar 的 `smb://`，經 gvfs）讀 NAS 只有 2.6～3.7 MB/s，Wi-Fi 本身 iperf3 下載有 165～276 Mbit/s。 |
| 根因 | gvfs 的 SMB 後端：同一台 NAS、同一個檔案，`smbclient`（同一套 libsmbclient）26～30 MB/s，gvfs 讀取時 CPU 幾乎閒置。上游 [gvfs issue 292](https://gitlab.gnome.org/GNOME/gvfs/-/issues/292)（大檔吞吐遠低於 smbclient／mount.cifs）未修，MR 134 草稿已關。另外 kernel 原本缺 `CONFIG_NLS_UTF8`，CIFS 掛載加 `iocharset=utf8` 會失敗（`iocharset utf8 not found`），檔名含中日文時找不到檔案。 |
| 解法 | 維護者決定（2026-12-12）：發布的套件一律走 kernel CIFS。kernel 7.4_rc5-r6 加 `CONFIG_NLS_UTF8=y`；`device-xiaomi-begonia` 7-r32 相依 `cifs-utils`（`mount.cifs`）。掛載設定（NAS 位址、帳密）是使用者個人設定，不放進套件，用 systemd 標準的 fstab automount（見下方）。 |
| gvfs 的來源 | 不是本專案的套件，也不是 pmOS `postmarketos-ui-xfce4` 的相依（pmOS 只有 GNOME、MATE、LXQt、COSMIC 的 UI 套件帶 gvfs）。測試手機上的 gvfs、gvfs-smb 等 7 個套件在 `/etc/apk/world`，是先前 AI 為了讓 Thunar 瀏覽網路芳鄰手動裝的；維護者一向用 CIFS。之後**不要再為網路芳鄰安裝 gvfs-smb**；使用者自己裝的 gvfs 可用於瀏覽、開小檔。 |
| 補丁／套件 | kernel 7.4_rc5-r6（pmaports 5aff288a18）；device 7-r32 |
| 上游查證 | pmaports 176 個 kernel 設定開 `CONFIG_CIFS`、抽查 60 個 aarch64 設定 37 個開 `CONFIG_NLS_UTF8`；沒有裝置套件預裝 `cifs-utils`（本專案的發行決定）。Alpine 的替代工具：`smb4k`（用 mount.cifs，但拖進 KDE）、`gigolo`（走 gvfs）、`autofs`（systemd automount 已涵蓋），都不採用。 |
| 驗證 | 7.4_rc5-r6：`mount -t cifs … -o iocharset=utf8`（SMB 3.1.1、rsize 4 MiB）讀 300 MB 29.5 MB/s，中文檔名正常；device 7-r32 移除 `cifs-utils` 後重裝會自動帶回。fstab automount 範例未在實機以維護者帳密驗證。Thunar 顯示規則（下方）以 tmpfs、ext4 loop 掛載代替 CIFS 實測（GLib 規則看掛載路徑與檔案系統類型，tmpfs 被視為系統內部，所以「沒有 gvfs」的情況用 ext4 測）。 |
| 狀態 | ✅ 可用；檔案管理員的 `smb://` 仍走 gvfs（慢），請改從掛載目錄開檔。 |
| 原始紀錄 | [docs/31](../31-影片硬體解碼上機-2026-12-11.md)「Wi-Fi 與 SMB 速度」 |

使用方式（以分享 `//192.168.1.10/share` 掛到 `/mnt/nas` 為例）：

```sh
# 帳密檔，只有 root 可讀
sudo sh -c 'printf "username=你的帳號\npassword=你的密碼\n" > /etc/smb-credentials-nas'
sudo chmod 600 /etc/smb-credentials-nas
sudo mkdir -p /mnt/nas

# /etc/fstab 加一行：第一次存取時才掛載，閒置 10 分鐘卸載，沒網路也不影響開機
echo '//192.168.1.10/share /mnt/nas cifs credentials=/etc/smb-credentials-nas,iocharset=utf8,uid=user,gid=user,_netdev,nofail,x-systemd.automount,x-systemd.idle-timeout=10min 0 0' | sudo tee -a /etc/fstab
sudo systemctl daemon-reload
sudo systemctl restart remote-fs.target
ls /mnt/nas
```

只讀可加 `ro`。NAS 只支援舊協定時加 `vers=2.0`（`vers=1.0` 不安全，不建議）。

**在 Thunar 裡開啟**（2026-12-12 實測，GLib 2.90.2、Thunar 4.20.8、gvfs 1.62.0）：

1. **建議：加書籤**。在 Thunar 開 `/mnt/nas`，選單「書籤 → 新增書籤」（或 Ctrl+D），之後側邊欄點書籤就會觸發 automount。
   書籤存在 `~/.config/gtk-3.0/bookmarks`，也可以直接加一行（空格後面是顯示名稱）：

   ```sh
   mkdir -p ~/.config/gtk-3.0
   echo 'file:///mnt/nas NAS' >> ~/.config/gtk-3.0/bookmarks
   ```

   書籤不需要 gvfs，掛載點放在哪裡都可以，也不會像 `smb://` 那樣走 gvfs。
2. **`x-gvfs-show` 只在裝了 gvfs 時有用**。這個 fstab 選項（以及 `x-gvfs-name=名稱`，空格寫成 `%20`）是 gvfs 的
   `gvfs-udisks2-volume-monitor` 在讀，GLib（libgio）本身不認得。發布版的 Xfce（`postmarketos-ui-xfce4`、Thunar 的相依）都**不帶 gvfs**，
   所以預設加了也沒有作用；使用者自己裝了 `gvfs` 才會在側邊欄「裝置」看到這個項目，而且尚未掛載時也會顯示、點了就掛載。
   實測：有 gvfs 時，加 `x-gvfs-show,x-gvfs-name=NAS%20test` 的 automount 項目在未掛載時就出現；沒加的不出現。
3. **沒有 gvfs 時，側邊欄只顯示 `/media`、`/run/media/使用者`、家目錄底下而且「已經掛上」的掛載點**（GLib 的判斷規則；
   `/mnt` 底下的不顯示）。automount 在第一次存取前只是 autofs（GLib 視為系統內部，不顯示），所以把掛載點改到 `/media/nas`
   也要先開過一次才會出現。因此用書籤比較可靠。

注意：側邊欄的「退出」對 fstab 掛載需要 root，一般使用者按了會失敗；閒置 10 分鐘會自動卸載，不需要手動退出。

### NET-08 部分 USB 有線網卡拿不到 IPv4（虛擬 MAC）

| 項目 | 內容 |
| --- | --- |
| 症狀 | USB 網卡（`35b5:3500`，`cdc_ether`）有連線，但 DHCP 逾時，拿不到 IPv4。 |
| 根因 | pmOS 的 `50-random-mac.conf` 設 `ethernet.cloned-mac-address=stable`，有線網卡會換成虛擬 MAC。`cdc_ether` 走 `usbnet`，改 MAC 只呼叫 `eth_mac_addr()`（只改軟體端），網卡不知道，DHCP 回覆收不到。`r8152` 會把新 MAC 寫進晶片，不受影響。補充：這顆網卡會自己記住送出封包的來源 MAC，重新列舉時還會回報成自己的 MAC，所以「永遠只收原廠 MAC」並不準確；何時記住未查清（arping 後 3 秒內就通，第一次 DHCP 卻 45 秒都沒有）。 |
| 解法 | `/usr/lib/NetworkManager/conf.d/60-begonia-ethernet-mac.conf` 設 `ethernet.cloned-mac-address=permanent`。Wi-Fi 維持 `stable`（WIFI-16）。代價：路由器會看到有線網卡的原廠 MAC。 |
| 補丁／套件 | `device-xiaomi-begonia` 7-r37（未發布），pmaports 分支 `begonia-charge` ea59e6f527；`pmaports-patches/linux-7.4/0054` |
| 上游查證 | pmaports 沒有其他 `ethernet.cloned-mac-address` 設定；7.4-rc5 的 `cdc_ether`／`usbnet` 不寫入 MAC；網路搜尋沒有相同回報。移植自 `device-asus-z01r` 的 `21-factory-ethernet-mac.conf`；begonia 的設定都放 `/usr/lib`，也不會產生 `.apk-new`。 |
| 驗證 | begonia 12-17 實接 `35b5:3500`：`permanent` 插上約 1 秒取得 IPv4，閘道與外網 ping 0% 遺失；改回 `stable` 第一次 DHCP 45 秒逾時，自動重試才取得。設定檔已在手機上，r37 套件本身未安裝。 |
| 狀態 | 已修正（未發布） |
| 原始紀錄 | [docs/35](../35-發布前修正詳述-2026-12-18.md) 第 11 項 |

### NET-09 Wi-Fi 與有線接同一個網路時，有線偶爾沒有路由

| 項目 | 內容 |
| --- | --- |
| 症狀 | 有線網卡有 IP、顯示已連線，但沒有 IPv4 路由，從該網卡 ping 外網全部遺失。流量仍走 Wi-Fi，所以手機照常能上網。 |
| 根因 | NetworkManager 記錄 `conflict detected for IP address 192.168.20.174 with host FE:B8:EF:A9:27:82`，該 MAC 就是手機自己的 `wlan0`。推測是 Linux 預設（`arp_ignore=0`）讓 `wlan0` 代答有線的 IP，被當成衝突；未以 NM 原始碼證實。 |
| 重現 | 12-17：首次實插一次；`permanent` 設定下模擬重插前 6 次中 1 次。`stable` 設定下 6 次、`wlan0 arp_ignore=1` 下 6 次都沒出現，次數太少，不能證明 `arp_ignore` 有效。 |
| 解法 | 未處理。恢復方式：重插，或 `sudo nmcli con up "Wired connection 1"`。只用有線時可關 Wi-Fi。 |
| 狀態 | 未解決（不是 NET-08 的設定造成：`cloned-mac-address` 不影響衝突偵測，但也未完整對照） |

## 試過但不採用的做法

- **路線 A：USB OTG Wi-Fi 網卡**（[docs/02](../02-WiFi整合可行性調查.md)）：在 kernel config 開主線既有的 USB Wi-Fi 驅動（`mt76` USB、`rtw88` USB、`rtl8xxxu`）並加對應 `linux-firmware` 子套件，需要外接網卡與 OTG 轉接頭。結果：沒有實作。放棄理由文件沒有明寫；docs/03 直接採用已在同硬體、同 kernel 版本實機驗證過的 MR !2（路線 B），讓手機不必外接配件就有 Wi-Fi。
- **藍牙用主線 `btmtkuart`**（[docs/10](../10-藍牙-2026-12-01.md)）：MT7622 內建 BT 把 BTIF 當 8250 UART，協定相近（WMT 命令＋STP 框）。但它要獨佔 BTIF；MT6785 的 BTIF／STP 由廠商 `wmt_drv` 共用（WMT、Wi-Fi、GPS、FM），兩者不能同時跑。改走它等於把 `wmt_drv` 換成主線式 CONSYS 核心，屬大工程。改成直接使用 `wmt_drv` 已匯出的 hook（`mtk_wcn_stp_set_bluez`、`mtk_wcn_stp_register_if_rx`、`mtk_wcn_wmt_func_on/off`、`mtk_wcn_stp_send_data`）。
- **藍牙用 bluebinder**（[docs/10](../10-藍牙-2026-12-01.md)）：需要 Android vendor userspace（Halium／Droidian），不適用。
- **補送 Android HAL 的射頻初始化命令**（[docs/10](../10-藍牙-2026-12-01.md)）：懷疑掃描收不到是缺 HAL 的命令。查原廠 HAL（MediaTek `radiomod.c`，參考 Infinix X601／MT6753 樹）的序列：0xFC1A（BD 位址）、0xFC79（Radio）、0xFC93（TX 功率偏移）、0xFC7A（睡眠）、HCI Reset，參數來自 nvdata `APCFG/APRDEB/BT_Addr`（本機 Radio `07 00 00 00 07 07`、Sleep `03 04 00 00 00 00 00`、TxPWOffset `ff ff ff`）。手動送都成功但與收不到無關（真正原因見 BT-03）。這些命令目前仍沒送；對發射功率的影響**未評估**。
- **讀 nvdata 出廠位址**（[docs/10](../10-藍牙-2026-12-01.md)、[docs/26](../26-Z01R修正比對-2026-12-06.md)）：使用者決定用 pmOS 原生 bootmac，不自寫服務。
- **NetworkManager `[keyfile] unmanaged-devices`**（device 6-r2，[docs/03](../03-WiFi與OTG最小整合-2026-11-30.md)）：NM 1.58 實機沒有套用，改用 `[device-…]` 區段。
- **`btmtk_wmt` 由 `mediatek-wifi` 在 Wi-Fi 開啟後 modprobe**（device 7-r4）：CONN 斷電問題修好後改回 `modules-load.conf`。
- **全域 `fw_devlink.sync_state=timeout`／所有電源域 `GENPD_FLAG_NO_STAY_ON`**（docs/11 時點）：會一次放行 md、audio 等電源域，改只對 CONN 加 `KEEP_DEFAULT_OFF`。（device 7-r8 後來曾採用 timeout，7-r16 又拿掉，見[電源頁](POWER.md)。）
- **閒置重置時期的 Wi-Fi 除錯**（[docs/17](../17-參考原廠補齊硬體-2026-12-02.md)、[docs/18](../18-Linux7.3-rebase-2026-12-03.md)）：擋 connsys 模組、`wmt_drv ps_enable=0` 關 STP PSM、`dbg_no_fw_own=1`（忽略 `SLEEPY_NOTIFY`、一直 driver own，4 輪 2 次重置 → 排除 FW own）、bus tracker、`clk_ignore_unused pd_ignore_unused`、開機後 kick SPM 韌體，都不是原因；結論是看門狗 bark＋NTP（WIFI-23）。除錯補丁 `9996`～`9998` 未提交。

## 未解決與待確認

- `rmmod wlan_gen4m` 的 oops（WIFI-09）未修；0130 的 WMT 卸載修正因此也未實測（WIFI-08）。
- 關機時 MAC 還原 EFAULT 與 `nm_dispatcher` 失敗（NET-03）。
- wakeup source `MT662x` 4 分鐘 172 次的原因（WIFI-17）。
- 藍牙經 s2idle 喚醒系統未測（BT-10）。
- vmodem 常開的耗電（WIFI-23）；需使用者在場。
- mt76 是否支援 MT6785 CONNSYS、相容韌體：未確認（使用者說移植完成後再談）。
- lore.kernel.org（linux-mediatek、linux-wireless、phone-devel）是否已有 MT6785 connsys／藍牙相關工作：自動查詢被拒，未確認。
- 較新 MediaTek gen4m 是否已有 0143 同樣的修正：未確認。
- STP-PSM `RB_GET fail` 在 7.3 是否也偶發：未確認。
- Android HAL 射頻命令（Radio、TX 功率偏移）沒送，對發射功率的影響未評估。
- Wi-Fi 熱點（`ap0`）與 P2P 未測。
- 回饋上游（需使用者同意）：mt6785-mainline MR !2：0120～0122、0129～0131、0135～0138、0143、0144、0147～0152 等；networkmanager 的 POSIX sh generator。

## 接手提示

- **不要 `rmmod wlan_gen4m`**：會 oops 並持有 rtnl，整機卡住要強制重開。要關 Wi-Fi 用 `nmcli radio wifi off` 或 `/usr/libexec/mediatek-wifi stop`（寫 `0` 到 `/dev/wmtWifi`）。
- **看 gen4m 的 INFO log**：它們是 `pr_debug`，用 dynamic_debug，例如 `/etc/modprobe.d/` 加 `options wlan_gen4m dyndbg=+p`。
- **重現換鑰問題**：AP 每小時 `:05:20` UTC 換群組金鑰；監看要跨過這個時刻。Mac 端每 20～30 秒送廣播 ping（手機 `sysctl -w net.ipv4.icmp_echo_ignore_broadcasts=0`）＋`ping6 ff02::1%<介面>`＋單播 ping，另外 grep `Drop BC replay`。過去紀錄在 repo `local/logs/rekey73/`、`local/logs/rekey74/`。長時間測試前先 `nmcli dev disconnect eth0` 斷開擴充座網卡，避免走錯介面。
- **Wi-Fi 延遲高不是 bug**：省電模式下 40～110 ms 正常；比對時 `iw dev wlan0 set power_save off`，測完記得開回來。
- **休眠測試**：測完若 Wi-Fi 沒回來，先 `nmcli radio wifi on`。s2idle 約 1～2 秒就會被 Wi-Fi 封包叫醒；USB 以 device 角色接電腦時 mtu3 會擋 suspend（見 [USB-STORAGE](USB-STORAGE.md)）。
- **藍牙測試**：A2DP 測試前 `pulseaudio --start --exit-idle-time=-1` 並保持 ssh 連線；耳機配對用 `bluetoothctl` 的 `scan bredr`、`agent NoInputNoOutput`。位址改變（換 bootmac、換機）後已配對裝置要重新配對。
- **升 kernel 時**：廠商驅動放在不匯出的 `VENDOR IMPORT` 提交（套件以 `minorum/linux` 壓縮檔下載後複製進樹），所以 VM 上 `git log` 的序號比套件補丁編號多 1（VENDOR IMPORT 之後的提交）。cfg80211 回呼、`ndo_*` 的 API 變動用 `KERNEL_VERSION`／`CFG80211_VERSION_CODE` 條件編譯，不影響舊版本。Image 與模組必須同版，否則 `BTF: -22` 讓 Wi-Fi 模組載不進去。
- **dmesg 預期會看到**：`broken local ext features page 2`、偶發 `wmt_dev_rx_timeout`、STP Not Ready、wakelock counter，都是已知訊息（WIFI-21、BT-02）。
- **一般使用者讀 kernel log**：手機上 `dmesg` 需要 root；`journalctl -k` 可用一般帳號讀。
- **建議下一步**：1. 修 gen4m 卸載路徑（先 `wiphy_unregister()` 前移除 `p2p0`／`ap0` 的 wdev），修好後順便驗證 0130。2. 使用者在場時測藍牙從 s2idle 喚醒。
