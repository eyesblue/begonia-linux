# USB、OTG、擴充座與儲存

[回移植文件索引](README.md)

本頁整理 USB（device 模式、OTG host、Type-C 角色、擴充座、USB 省電）與儲存（UFS 系統碟、內建 SD 卡槽、`/boot`）的移植歷程。
補丁編號以目前的 kernel 套件 `linux-postmarketos-mediatek-mt6785` **7.4_rc5-r3** 為準（`device/testing/linux-postmarketos-mediatek-mt6785/`），
並附註原始紀錄裡的 7.1／7.3 編號。7.1 系列補丁在 7.1-r21 重排過。

| 7.4 補丁 | 原始紀錄編號 | 內容 |
| --- | --- | --- |
| `0046`～`0051`、`0100` | mt6785-mainline 既有 | UFS binding、驅動、DT、begonia 啟用 |
| `0058`、`0059`、`0061`～`0064`、`0107` | mt6785-mainline 既有 | xhci／mtu3 binding、`tcpci_mt6360` 修正、USB DT、begonia 啟用 |
| `0075`、`0076`、`0108` | mt6785-mainline 既有 | MMC binding、DT、begonia 啟用 |
| `0157-arm64-dts-mediatek-mt6785-xiaomi-begonia-pull-the-SD.patch` | 7.1：0042（7.1-r37） | SD 卡偵測腳改下拉 |
| `0173-arm64-dts-mediatek-mt6785-xiaomi-begonia-UFS-has-one.patch` | 7.3：kernel 提交 `bd70f42dc1`（7.3.7-r0） | UFS 每方向 1 lane |
| `0185-scsi-ufs-mediatek-do-not-set-PA_TXHSADAPTTYPE-on-pre.patch` | 7.3：0185（7.3.7-r16） | UFS `dme-set` 失敗訊息 |
| `0187-usb-mtu3-xhci-mtk-treat-the-vbus-supply-as-optional.patch` | 7.3：0187（7.3.7-r16） | vbus supply 改選用 |
| `0190-mmc-mtk-sd-do-not-warn-about-command-timeouts-while-.patch` | 7.3：0190（7.3.7-r16） | 空槽探測逾時改 debug |

## 現況一覽

| 功能 | 狀態 | 相關補丁／套件 | 最後驗證 |
| --- | --- | --- | --- |
| USB device 模式（充電、USB 網路 `usb0`） | ✅ 可用 | mtu3；pmOS 預設 USB 網路 | 7.4_rc5（2026-12-08 開機 `gadget (high-speed) pullup D+`） |
| OTG host（hub、隨身碟、讀卡機、鍵盤、滑鼠） | ✅ 可用（只有 USB 2.0） | xhci-mtk、mtu3 dual role、`tcpci_mt6360` | 7.4_rc5-r0 在場（[docs/29](../29-Linux7.4上機測試-2026-12-07.md)） |
| Type-C 資料／電源角色切換（DR_SWAP） | ✅ 可用 | tcpm、`tcpci_mt6360` | 7.4 擴充座時序分析（[docs/29](../29-Linux7.4上機測試-2026-12-07.md)） |
| USB-C 擴充座（供電＋hub＋網卡＋儲存＋滑鼠） | ✅ 可用（開機時接著會多 1～3 行 xhci 錯誤） | — | 7.4_rc5-r0（[docs/29](../29-Linux7.4上機測試-2026-12-07.md)） |
| RTL8153 USB 網卡 | ✅ 可用 | `USB_RTL8152` | 7.4_rc5-r0：100 Mbps、0% 遺失 |
| 序列轉接器（CH341、FTDI、PL2303、CP210X） | 未測 | kernel config | — |
| DP Alt Mode／OTG 影像輸出 | ❌ 不支援（硬體） | — | [docs/03](../03-WiFi與OTG最小整合-2026-11-30.md) |
| USB 控制器 runtime PM | ✅ 可用 | 0187；device `60-begonia-usb-runtime-pm.rules` | 7.3.7-r16 在場（[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md)） |
| UFS 系統碟 | ✅ 可用（HS-G3、1 lane；不宣告 inline crypto，0224） | 0046～0051、0100、0173、0185 | 7.4_rc5（rootfs 在 UFS） |
| 內建 SD 卡槽 | ✅ 可用 | 0157、0190 | 7.4_rc5-r0：UHS-I SDR104、直讀 80 MB/s |
| `/boot` 開機前 fsck | ⚠️ 部分（只在手機本機 fstab 改，安裝時產生的 fstab 仍是 `0 0`） | — | [docs/17](../17-參考原廠補齊硬體-2026-12-02.md) |

## 硬體與驅動

- **USB 控制器**：`ssusb: usb@11201000`（mtu3，`dr_mode: 3`、`drd: auto`，`max_speed: high-speed`，硬體 USB 2.0）內含 `xhci: usb@0`
  （執行時為 `xhci-mtk 11200000.usb`，`mediatek,mt6785-xhci`）。DT 沒有 `role-switch-default-mode`，預設 host。
- **Type-C**：MT6360 PMIC 內的 TCPC（`compatible = "mediatek,mt6360-tcpc"`，`usb-c-connector` 子節點），驅動 `tcpci_mt6360`＋上游 tcpm；
  VBUS 由 TCPC 控制。log 在 `/sys/kernel/debug/usb/tcpm-mt6360-tcpc.5.auto/log`。
- **kernel config（OTG 周邊）**：`USB_MTU3_DUAL_ROLE`、`USB_XHCI_MTK`、`TYPEC_MT6360`、AX88179／AX8817X／RTL8152、CDC Ethernet／NCM、CDC ACM、
  CP210X、USB 儲存、HID 是 Nura 原本就有；docs/03 加 `USB_NET_CDC_EEM`、`USB_SERIAL_CH341`、`USB_SERIAL_FTDI_SIO`、`USB_SERIAL_PL2303`。
- **UFS**：`ufshci@11270000`（`mediatek,mt6785-ufshci`）＋`ufs-phy@11fa0000`（`mediatek,mt6785-ufsphy`）；legacy IP（版本 `0x20160706`）、HS-G3、
  每方向 1 lane；DT `lanes-per-direction = <1>`、`mediatek,ufs-disable-mcq`；供電接 vcc（vemc）／vccq2／va09。
  rootfs 是 UFS 上 userdata 分割區（`sdc46`）裡的映像，掛成 `loop0p1`（`/boot`）、`loop0p2`（`/`）。
- **SD 卡槽**：`mmc1: mmc@11240000`（執行時名稱 `mtk-msdc 11240000.mmc`，卡片出現為 `mmc0`）；`cd-gpios = <&pio 8 GPIO_ACTIVE_HIGH>`，
  腳位偏壓下拉（0157）。SD 的偵測開關反映的是 SIM／SD 卡托，不是卡片本身。`mmc0: mmc@11230000` 在此機未使用。
- **device 套件**：`60-begonia-usb-runtime-pm.rules`（mtu3、xhci-mtk 的 `power/control=auto`）。

## 問題與解法

### USB-01 USB device 模式與 USB 網路；device 模式擋住系統休眠

| 項目 | 內容 |
| --- | --- |
| 症狀 | 1. 需要接電腦時的備援連線。2. USB 以 device 角色連線（接電腦）時 `systemctl suspend` 中止。 |
| 根因 | 1. pmOS 預設提供 USB 網路（gadget `usb0`，手機 `172.16.42.1`）。2. `mtu3` 在 device 模式下 suspend 回 `-EBUSY`，屬主線設計。 |
| 解法 | 1. 直接沿用 pmOS 預設（細節與陷阱見 [CONNECTIVITY NET-04](CONNECTIVITY.md)）。2. 不處理；測休眠時暫時把 usb-role 寫 `none`（實際變成 host）。 |
| 補丁／套件 | pmOS 預設 |
| 上游查證 | 主線 mtu3 行為。 |
| 驗證 | USB 網路 SSH 正常（docs/03、docs/20 救援）；改 role 後可進 s2idle（docs/14）。 |
| 狀態 | 已解決；device 模式擋休眠：上游設計，不處理 |
| 原始紀錄 | [docs/03](../03-WiFi與OTG最小整合-2026-11-30.md)、[docs/14](../14-已知問題第二輪-2026-12-01.md)、[docs/16](../16-交接-2026-12-02.md) |

### USB-02 OTG 周邊驅動補齊與實測

| 項目 | 內容 |
| --- | --- |
| 症狀 | 部分 OTG 周邊驅動沒開。 |
| 根因 | Nura config 沒開 `USB_NET_CDC_EEM`、`USB_SERIAL_CH341`／`FTDI_SIO`／`PL2303`。 |
| 解法 | kernel config 加上述選項（6.16.4-r2 起）。 |
| 補丁／套件 | kernel config。 |
| 上游查證 | Nura kernel config。 |
| 驗證 | 6.16：USB 鍵盤（HID）、USB-C Hub（VIA 2109:2817＋Genesys 05e3:0608）、RTL8153（DHCP、ping）、讀卡機 Genesys 05e3:0749＋SD（讀 36.2 MB/s；寫 100 MB 10.0 MB/s，cmp／SHA256 一致）、Sony 隨身碟 exFAT。7.1-r3、7.1-r21（docs/09 充電補丁 0011 動到 OTG 所在驅動後的回歸：typec data role host、power role sink）、7.3（docs/23：兩層 hub、RTL8153 上傳 312／下載 353 Mb/s，同時 Wi-Fi 324／262 Mb/s，讀卡機直讀 33.5 MB/s）、7.4_rc5-r0（Sony 隨身碟、Genesys 讀卡機唯讀掛載讀檔 38／30 MB/s）都通過。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/03](../03-WiFi與OTG最小整合-2026-11-30.md)、[docs/06](../06-Linux7.1移植與Wi-Fi-2026-12-01.md)、[docs/09](../09-充電電流-2026-12-01.md)、[docs/13](../13-硬體盤點-2026-12-01.md)、[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md)、[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### USB-03 OTG 只有 USB 2.0；Billboard（DP Alt Mode）與影像輸出不支援

| 項目 | 內容 |
| --- | --- |
| 症狀 | USB-C Hub 只跑 USB 2.0 high-speed；hub 的 Billboard 裝置（DP Alt Mode）不支援。 |
| 根因 | 手機本身是 USB 2.0（mtu3 `max_speed: high-speed`）；硬體不支援 OTG 影像輸出。 |
| 解法 | 不在範圍。 |
| 補丁／套件 | — |
| 上游查證 | — |
| 驗證 | 實測。 |
| 狀態 | ❌ 硬體限制 |
| 原始紀錄 | [docs/03](../03-WiFi與OTG最小整合-2026-11-30.md) |

### USB-04 RTL8153 網卡缺 `rtl_nic/rtl8153a-4.fw`

| 項目 | 內容 |
| --- | --- |
| 症狀 | 缺 `rtl_nic/rtl8153a-4.fw` 修補檔（訊息原文未記錄）。 |
| 根因 | 沒裝 `linux-firmware-rtl_nic`。 |
| 解法 | 不影響使用，未納入；需要時 `apk add linux-firmware-rtl_nic`。 |
| 補丁／套件 | —（Alpine 既有 `linux-firmware-rtl_nic`） |
| 上游查證 | Alpine `linux-firmware-rtl_nic`。 |
| 驗證 | 不裝韌體也能 DHCP、ping；7.4 擴充座 eth0 自動連線 100 Mbps、0% 遺失。 |
| 狀態 | 使用者決定不做（不影響使用） |
| 原始紀錄 | [docs/03](../03-WiFi與OTG最小整合-2026-11-30.md)、[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### USB-05 Sony 隨身碟很慢

| 項目 | 內容 |
| --- | --- |
| 症狀 | Sony 隨身碟（054c:06b1）直讀只有 2.2 MB/s（docs/03）、1.6～3.1 MB/s（docs/23）。 |
| 根因 | 推測是隨身碟本身慢（同匯流排讀卡機正常、沒有錯誤），**未確認**。 |
| 解法 | 不處理。 |
| 補丁／套件 | — |
| 上游查證 | — |
| 驗證 | 同路徑讀卡機 33～36 MB/s；7.4 在場測試唯讀讀檔 38 MB/s（測法不同，未直接比較）。 |
| 狀態 | 未確認（判斷為裝置本身） |
| 原始紀錄 | [docs/03](../03-WiFi與OTG最小整合-2026-11-30.md)、[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md)、[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### USB-06 序列轉接器未測

| 項目 | 內容 |
| --- | --- |
| 症狀 | CH341／FTDI／PL2303／CP210X 沒實測。 |
| 根因 | 手邊沒有裝置。 |
| 解法 | 驅動已啟用。 |
| 補丁／套件 | kernel config |
| 上游查證 | — |
| 驗證 | 未測。 |
| 狀態 | 未測 |
| 原始紀錄 | [docs/03](../03-WiFi與OTG最小整合-2026-11-30.md) |

### USB-07 `supply vbus not found`；vbus 改為選用

| 項目 | 內容 |
| --- | --- |
| 症狀 | 每次開機兩個控制器都印 `supply vbus not found, using dummy regulator`。 |
| 根因 | mtu3、xhci-mtk 用 `devm_regulator_get()` 要 vbus；begonia 的 VBUS 由 MT6360 TCPC 經 tcpm 切換，DT 沒描述 vbus-supply。mtu3 的 `ssusb_set_vbus()` 本來就寫「vbus is optional」，但 NULL 檢查是死碼。docs/15 判斷「VBUS 由 TCPC 控制，不宜直接接」：把 tcpm 控制的 OTG regulator 給控制器，會讓手機當 sink 時 VBUS 仍被打開。 |
| 解法 | 改用 `devm_regulator_get_optional()`，沒描述時保持 NULL；xhci-mtk 把 vbus 從和 vusb33 一起的 regulator bulk 拆出來（vusb33 仍必要）。 |
| 補丁／套件 | 0187 `usb-mtu3-xhci-mtk-treat-the-vbus-supply-as-optional`（7.3.7-r16）。 |
| 上游查證 | torvalds/linux master 的 `mtu3_plat.c`、`xhci-mtk.c` 此處未改。 |
| 驗證 | 7.3.7-r16 開機警告清單不含此項；2026-12-08 7.4 開機 log 也沒有。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/15](../15-dmesg清查-2026-12-01.md)、[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) |

### USB-08 USB 控制器 runtime PM

| 項目 | 內容 |
| --- | --- |
| 症狀 | 沒接任何 USB 裝置時控制器（與 SSUSB 電源）不進 runtime suspend，多耗電。 |
| 根因 | mtu3、xhci-mtk 在 probe 時 `pm_runtime_forbid()`，把 runtime PM 交給使用者空間決定。 |
| 解法 | device 套件 udev 規則把兩個控制器設成 `power/control=auto`；控制器保留插線、插裝置的喚醒來源。 |
| 補丁／套件 | `device-xiaomi-begonia` 7-r16 `60-begonia-usb-runtime-pm.rules`；搭配 0187。 |
| 上游查證 | 文件未列出（屬 pmOS 常見的 udev 規則做法）。 |
| 驗證 | 7.3.7-r16 到場：充電線插拔（拔線 D- 下拉、插回 D+ 上拉、`usb0` 恢復）；OTG 拔掉後 xhci-mtk、mtu3 都進 suspended，插回充電線 mtu3 被喚醒、`usb0` 恢復。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/13](../13-硬體盤點-2026-12-01.md)、[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) |

### USB-09 Type-C 角色與 PD 角色切換

| 項目 | 內容 |
| --- | --- |
| 症狀 | 需確認接充電器、接電腦、接 OTG 裝置、接擴充座時的資料／電源角色。 |
| 根因 | — |
| 解法 | 用上游 tcpm＋`tcpci_mt6360`（mt6785-mainline 已有 0062「Set alert mask on probe」、0063「optional vbus supply」）。資料角色由 tcpm 透過 usb-role 切換 mtu3：接充電器／電腦為 device（`pullup D+`），接 OTG 裝置為 host。擴充座（自帶供電）時手機是 power sink、data host，對方會送 DR_SWAP 讓手機轉 host。9 V PD 快充沒做（見[充電頁](POWER.md)）。 |
| 補丁／套件 | 0061～0064（mt6785-mainline） |
| 上游查證 | 上游 tcpm、tcpci。 |
| 驗證 | 7.1-r21：typec data role host、power role sink（hub 自帶供電）；7.4 擴充座 tcpm log：sink 接上 → DR_SWAP → host，全部裝置辨識成功。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/09](../09-充電電流-2026-12-01.md)、[docs/25](../25-關機充電調查-2026-12-06.md)、[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### USB-10 開機時接著擴充座的 xhci 錯誤

| 項目 | 內容 |
| --- | --- |
| 症狀 | 開機時就接著擴充座，dmesg 多 1～3 行 `xhci-mtk: ERROR: unexpected setup address/context command completion code 0x11`、`device not accepting address`／`hub failed to enable device`（VIA Billboard 1-1.5 或滑鼠 1-1.3.3），最後所有裝置都正常辨識；非充電模式開機也會出現。 |
| 根因 | 依 dmesg 與 tcpm log：0.66 s 擴充座持續供電，mtu3 依預設角色（DT 沒有 `role-switch-default-mode`，即 host）讓 xhci 開始辨識；2.28 s tcpm 以 sink 接上，依 Type-C 規範先要求 usb-role device，mtu3 切到裝置（`gadget pullup D+`），辨識被中斷 → 0x11、擴充座斷線；2.60 s 擴充座仍保留上次開機的 PD 合約（手機為 DFP），沒送 Source_Capabilities，tcpm 軟重置後收到對方也是 UFP，`Data role mismatch, initiating error recovery` → port reset，斷電約 1 s；3.62 s 重新接上；4.61 s 擴充座發 DR_SWAP，手機轉 host（`pullup D-`），全部一次辨識成功。上游 tcpm 依規範處理；上游 tcpm／tcpci 沒有關機時重置 port 的處理。 |
| 解法 | 可行修法是 DT 加 `role-switch-default-mode = "peripheral"`，讓 tcpm 決定前不先當 host；但上游 MediaTek DT 只有設 `"host"` 的例子，且要再驗證不接線時的 runtime PM、接電腦、OTG。**使用者決定維持上游，不修改。** |
| 補丁／套件 | — |
| 上游查證 | 上游 `tcpm.c`、tcpci、上游 MediaTek DT 的 `role-switch-default-mode` 用例。 |
| 驗證 | 時序分析。7.4 在場測試擴充座（VIA Labs hub＋讀卡機＋RTL8153＋Logitech 滑鼠＋Sony 隨身碟）：經擴充座充電；eth0 自動連線 100 Mbps、0% 遺失；兩個儲存各約 34 MB/s；滑鼠移動、三鍵、滾輪都有事件。關機充電（device 7-r25）也接擴充座供電通過。 |
| 狀態 | 🚫 使用者決定不做（功能正常） |
| 原始紀錄 | [docs/25](../25-關機充電調查-2026-12-06.md)、[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### USB-11 插拔擴充座的 udev 事件量（對照 Z01R「USB 插入 udev 風暴」）

| 項目 | 內容 |
| --- | --- |
| 症狀 | ZenFone（Z01R）回報關機不正確導致插 USB 時 udev 風暴，需確認 begonia 有沒有。 |
| 根因 | Z01R 報告的四項（q6v5 remoteproc shutdown-ack、rmtfs `-s` 重複啟動數據機、停 MSS 風險、PAS／MSS 沒有 `.shutdown`）都是高通專屬；begonia `/sys/class/remoteproc` 是空的，沒有 rmtfs、q6v5／sysmon。MediaTek 對應的 connsys（WMT）關機時同樣不另停，由 PMIC 斷電。 |
| 解法 | 不處理。 |
| 補丁／套件 | — |
| 上游查證 | Z01R 報告（`dsp-shutdown-report-for-redmi-20261208.md`）。 |
| 驗證 | 上次關機 journal 卸載 /boot、/tmp、swap、`Syncing filesystems` 順序正常；10 輪重開與多次關機充電開機後 Wi-Fi／藍牙正常；閒置 15 秒只有 1 個 uevent。device 7-r25 `udevadm monitor -k -u`（紀錄 `/var/log/udevplug.txt`）：拔出 33 個、插回 58 個 kernel uevent 後停止，udev 處理 92 筆，無逾時、worker 被殺或 kernel error。使用者插拔兩輪，但紀錄期間只有一輪，第二輪是否在紀錄之後**未確認**。 |
| 狀態 | 已解決（確認沒有 udev 風暴） |
| 原始紀錄 | [docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### USB-12 USB 重新接上後 5 秒全系統停頓

| 項目 | 內容 |
| --- | --- |
| 症狀 | 2026-12-06 11:28 UTC，另一個工作階段（ZenFone OTG 測試）一次 USB 重新接上（`pullup D-` → `D+`）約 7 秒後：panfrost 連續 `gpu sched timeout`（約 5 秒）、`thermal_zone12` 讀取 -110、UFS `uic cmd 0x2 completion timeout` 後 device reset、xhci-mtk `HC died`，之後恢復。 |
| 根因 | **未確認**。型態類似 r16 前 DSI 中斷迴圈餓死 CPU0（0195），但沒有 DSI 訊息。 |
| 解法 | 未處理，維持觀察。快照工具 `/var/tmp/rmon.sh`（每 0.2 秒記 `/proc/interrupts`、CPU、充電與 USB 角色並 `dmesg -w`），要用 `systemd-run --unit=rmon sh /var/tmp/rmon.sh` 啟動（ssh 結束會被殺）。 |
| 補丁／套件 | — |
| 上游查證 | 文件未記載。 |
| 驗證 | 2026-12-06 20:28 使用者在場、7.3.7-r20、接 Mac，拔線約 3 秒再插、間隔約 15 秒，5 輪 0 次停頓，沒有超過 1 秒的中斷，dmesg 只有 pullup；紀錄 repo `local/logs/usb-stall/rmon-usb5.tgz`。原事件當時另一工作階段把輸入限流鎖在 500 mA、接的可能是 ZenFone，條件不同。 |
| 狀態 | ❌ 未解決（無法重現） |
| 原始紀錄 | [docs/25](../25-關機充電調查-2026-12-06.md) |

### STOR-01 UFS lane 數不符，rootfs 找不到（7.3）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 7.3 首次開機：`Tx lane mismatch [config,reported] [2,1]`、`link startup failed -67`，rootfs 找不到，initramfs 進 debug shell。 |
| 根因 | 上游 e72323f3b0（7.2）「scsi: ufs: core: Configure only active lanes during link」在 lane 數與 DT 不符時讓 link startup 失敗。DT 沒寫時預設 2，begonia 實際只連 1 條（7.1 `power_info`：HS-G3、1 lane）。 |
| 解法 | DT 加 `lanes-per-direction = <1>`。 |
| 補丁／套件 | 0173 `arm64-dts-mediatek-mt6785-xiaomi-begonia-UFS-has-one`（7.3 kernel 提交 `bd70f42dc1`，7.3.7-r0）。 |
| 上游查證 | 上游 e72323f3b0；kalpak rosemary `16116edfbc` 同樣做法。 |
| 驗證 | 7.3、7.4 UFS rootfs 正常。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/18](../18-Linux7.3-rebase-2026-12-03.md) |

### STOR-02 UFS `dme-set … failed`

| 項目 | 內容 |
| --- | --- |
| 症狀 | 每次開機 `ufshcd-mtk 11270000.ufshci: dme-set: attr-id 0x15d4 val 0x3 failed 0 retries`。 |
| 根因 | `ufs_mtk_pre_pwr_change()` 一律寫 `PA_TXHSADAPTTYPE`（0x15d4），在 `hw_ver.major < 3` 的主控寫 `PA_NO_ADAPT`；這個屬性 UniPro 1.8（HS-G4）才有，MT6785（legacy IP、HS-G3）拒絕。呼叫端忽略失敗，所以無害但寫法錯。 |
| 解法 | 這類主控不寫此屬性（原廠 `ufs-mtk.c` 也只在 HS-G4 設 adapt type）。 |
| 補丁／套件 | 0185 `scsi-ufs-mediatek-do-not-set-PA_TXHSADAPTTYPE-on-pre`（7.3.7-r16）。 |
| 上游查證 | torvalds/linux master `ufs-mediatek.c` 此處未改；ufs-qcom 以控制器版本限制同樣的寫入。 |
| 驗證 | r16 後警告清單不含此項。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/15](../15-dmesg清查-2026-12-01.md)、[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) |

### STOR-03 UFS 其他開機訊息：`mphy_rst`、`ti,syscon-reset`、vreg、crypto

| 項目 | 內容 |
| --- | --- |
| 症狀 | 開機（2026-12-08，7.4）：`Failed to get reset control mphy_rst: -2`、`find ti,syscon-reset fail`、`ufshcd_populate_vreg: Unable to find vdd-hba-supply regulator, assuming enabled`、`… Unable to find vccq-supply regulator`、`unable to find vcc-max-microamp`／`vccq2-max-microamp`、`ufs_mtk_crypto_enable: crypto enable failed, err: 18446744073709551614`（即 -2）。 |
| 根因 | `mphy_rst`：DT 沒寫；原廠 `ufs-mtk-platform.h` 為 infracfg_ao 0x140 bit 9，但原廠 `SW_RST_TARGET_ALL` 不含 MPHY，平常不重置它。`ti,syscon-reset`：原廠沒有此機制，上游 MediaTek DT 也都沒有。vreg：原廠註解 MT67xx 只有 VCC（vemc）可控，VCCQ2 為外部 LDO，VCCQ 不用；已接 vcc／vccq2／va09。crypto：上游 `ufs_mtk_crypto_enable()` 以 SiP 呼叫 `MTK_SIP_UFS_CONTROL`（0x82000276）BIT(2) 開啟，但 MT6785 的 ATF 是舊介面：小米原廠 begonia-r-oss `drivers/scsi/ufs/ufs-mtk.c` 用 `MTK_SIP_KERNEL_HW_FDE_UFS_CTL`（0x82000270），(1<<2) 才是開 crypto，所以上游呼叫一定回 -2，主機控制器的 crypto 能力保持關閉。 |
| 解法 | `mphy_rst` **刻意不補**：主線驅動有 mphy_rst 時每次主機重置都會重置 MPHY，風險在系統碟。`syscon-reset`、vreg：不需要。crypto：kernel 補丁 0224 在 `ufs_mtk_drv_data` 加 `no_crypto_sip`，MT6785 設為 true，`ufs_mtk_init()` 不宣告 `UFSHCD_CAP_CRYPTO`，就不會呼叫失敗的 SMC。不改用原廠 0x82000270：要在系統碟上驗證加解密，資料風險高，而發布版沒有用到 inline crypto（沒有 fscrypt 硬體加密）。 |
| 補丁／套件 | crypto：0224（kernel 7.4_rc5-r4；repo `pmaports-patches/linux-7.4/0028-…`）。 |
| 上游查證 | 原廠 `ufs-mtk-platform.h` 與程式註解、主線 ufs-mediatek 行為、上游 MediaTek DT；crypto：主線 `drivers/ufs/host/ufs-mediatek.c`、原廠 begonia-r-oss `ufs-mtk.c` 與 `mtk_secure_api.h`。上游的裝置重置（0x276 BIT(1)）在原廠是 0x270 (1<<5)，begonia 上是否真的有作用：未確認（開機正常，沒有出錯訊息）。 |
| 驗證 | 開機與系統碟正常。2026-12-09 kernel r4：`caps: 0x102`（不含 crypto），`crypto enable failed` 不再出現，UFS 正常掛載開機。 |
| 狀態 | 已解決（mphy_rst 等不處理）；crypto：✅ 已解決（不宣告） |
| 原始紀錄 | [docs/15](../15-dmesg清查-2026-12-01.md)、[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### STOR-04 內建 SD 卡偵測極性（空槽誤判有卡）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 空槽時 GPIO8（cd-gpios，active high）讀 `hi`，核心以為有卡，每次開機與恢復跑一輪 CMD8／CMD55 逾時；7.1-r36 插拔時多次中斷抖動。 |
| 根因 | 原廠 `cust_mt6785_msdc.dtsi`：`cd-gpios = <&pio 8 0>`、`cd_level = MSDC_CD_HIGH`；`ComboA/sd.c`：`card_inserted = (cd_level == gpio level)`。極性與主線一致，差在主線 DT 對 GPIO8 開 `bias-pull-up`，蓋過空槽時的低電位。 |
| 解法 | `mmc1_pins_detect` 改 `bias-pull-down`。 |
| 補丁／套件 | 0157 `arm64-dts-mediatek-mt6785-xiaomi-begonia-pull-the-SD`（7.1：0042，7.1-r37）。 |
| 上游查證 | 原廠 `cust_mt6785_msdc.dtsi`、`ComboA/sd.c`。 |
| 驗證 | 7.1-r37 插卡 `mmc0: new UHS-I speed SDR104 SDHC card`，29.7 GiB，直讀 82.9 MB/s（`dd iflag=direct`）；有卡開機直接認到；拔卡 GPIO8 變 `lo`、cd 中斷 1 次、`mmc0: card aaaa removed`；空槽不再掃描。7.4_rc5-r0：32 GB SDHC，卡偵測中斷 2 次，SDR104（1.8 V、192 MHz），直讀 80 MB/s（7.3 為 77.6）。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/17](../17-參考原廠補齊硬體-2026-12-02.md)、[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md)、[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### STOR-05 有卡托但沒卡時的 CMD8／CMD55 逾時訊息

| 項目 | 內容 |
| --- | --- |
| 症狀 | 卡托插著但沒卡時，每次開機約 20 行 `mtk-msdc 11240000.mmc: msdc_track_cmd_data: cmd=55 arg=00000000; host->error=0x…`（docs/15 記為 `cmd=8/55 … error=0x2`，當時判斷正常、不修）。 |
| 根因 | 偵測開關反映的是卡托而非卡片；核心在 400、300、200、100 kHz 各用 CMD8、CMD55 等探測，沒人回應時每次都被 `msdc_track_cmd_data()` 以 warning 記錄。卡片尚未初始化時的逾時是探測的正常結果，核心本來就會自己報告初始化失敗。 |
| 解法 | 卡片尚未初始化時的命令逾時改用 debug 等級；卡片初始化後的錯誤照舊記錄。 |
| 補丁／套件 | 0190 `mmc-mtk-sd-do-not-warn-about-command-timeouts-while-`（7.3.7-r16）。 |
| 上游查證 | torvalds/linux master `mtk-sd.c` 未改；sdhci 對初始化逾時只用 debug 等級。 |
| 驗證 | 7.3.7-r16 到場：空槽沒有錯誤訊息；有卡 UHS-I SDR104 直讀 77.6 MB/s；拔出、空卡托都通過。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/15](../15-dmesg清查-2026-12-01.md)、[docs/18](../18-Linux7.3-rebase-2026-12-03.md)、[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) |

### STOR-06 拔 SD 卡托時的 CMD13 警告

| 項目 | 內容 |
| --- | --- |
| 症狀 | 有卡時拔卡托，`mtk-msdc … msdc_track_cmd_data: cmd=13 … host->error=0x00000002` 出現 4 次，接著 `mmc0: card aaaa removed`。7.3、7.1-r37 相同。 |
| 根因 | 卡托開關觸發後，核心用 CMD13 確認卡片還在不在（`_mmc_detect_card_removed`），逾時就判定移除；卡片已初始化，所以 0190 不會降級，上游以 `dev_warn` 記錄。屬正常行為。 |
| 解法 | **使用者決定維持上游行為，不擴充 0190。** |
| 補丁／套件 | — |
| 上游查證 | v7.4-rc5 與 ulfh/mmc `next`（2026-11-30）的 `msdc_track_cmd_data()`；lore 無法自動查詢，是否有人提過補丁**未確認**。 |
| 驗證 | 7.4 在場 SD 卡槽測試時觀察。 |
| 狀態 | 🚫 使用者決定不做 |
| 原始紀錄 | [docs/17](../17-參考原廠補齊硬體-2026-12-02.md)、[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### STOR-07 `/boot` 每次開機 `mounting unchecked fs`

| 項目 | 內容 |
| --- | --- |
| 症狀 | `EXT4-fs (loop0p1): mounting unchecked fs`，前 12 次開機都有（docs/15 寫成 `loop0p2`，docs/17 確認是 `/boot` 的 `loop0p1`）；關機 journal 顯示 `Unmounted /boot.` 正常。 |
| 根因 | initramfs 3.12.8 不再掛 `/boot`，改由 systemd 依 fstab 掛；pmbootstrap `pmb/install/_install.py` 的 `create_fstab()` 產生的 `/boot` 一律 `0 0`，從不 fsck。ext4 驅動讀寫掛載時清 VALID、卸載只還原成掛載前狀態，所以以前某次非正常重置（例如 deep 休眠卡死後強制重開）留下的 not clean 永遠保持。 |
| 解法 | 手機上：`umount /boot; e2fsck -f -p /dev/loop0p1`（rc=1，錯誤已修正）；`/etc/fstab` 的 `/boot` 改 `0 2`（原檔 `/etc/fstab.orig-20261202`，副本 repo `rootfs-local/etc/fstab`），讓 `systemd-fsck@` 在掛載前檢查。docs/12：fstab 由 pmbootstrap 安裝時產生，device 套件無法提供，要改 pmbootstrap，**未做**。 |
| 補丁／套件 | —（手機本機設定） |
| 上游查證 | pmbootstrap `create_fstab()`；上游是否已修**未確認**；回饋上游需使用者同意。 |
| 驗證 | 重新掛載不再出現警告；2026-12-08 手機 fstab 為 `… /boot ext2 nodev,nosuid,noexec 0 2`。 |
| 狀態 | ⚠️ 手機已修；新安裝的映像仍是 `0 0`（待 pmbootstrap） |
| 原始紀錄 | [docs/12](../12-自寫機制清查-2026-12-01.md)、[docs/15](../15-dmesg清查-2026-12-01.md)、[docs/17](../17-參考原廠補齊硬體-2026-12-02.md) |

### STOR-08 SD 卡留在卡托裡開機

| 項目 | 內容 |
| --- | --- |
| 症狀 | 擔心插著 SD 卡開機時，initramfs 會從錯的裝置找 rootfs。 |
| 根因 | — |
| 解法 | 不需處理：initramfs 依 `pmos_root_uuid`／`pmos_boot_uuid` 找分割區，SD 卡上沒有 pmOS 的 UUID。 |
| 補丁／套件 | — |
| 上游查證 | — |
| 驗證 | 7.4_rc5-r0 在場：根目錄仍是 UFS `sdc46` 上的 `loop0p2`（測試用 SD 卡是 Android 合併儲存格式，沒有 pmOS UUID）。卡上若剛好有另一份 pmOS 映像會怎樣：**未測**。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### USB-13 控制器休眠時插入 OTG 裝置認不到

| 項目 | 內容 |
| --- | --- |
| 症狀 | 沒插任何裝置一陣子後插入 OTG：手機有供電（SRC_READY、data_role host），但一直沒有 USB 裝置。v0.1.3 也有同樣設定，應該也會發生（未在 v0.1.3 上重測）。 |
| 根因 | USB-08 的 udev 規則讓 mtu3、xhci-mtk 進入 runtime suspend。MT6785 的 host 沒有喚醒中斷，休眠時的連線事件叫不醒它（PORTSC 讀到 0）。12-17 只把 `usb1` 的 `power/control` 寫 `on`，2 秒內全部列舉，確認根因。 |
| 解法 | 0246：角色開關要求 host 時喚醒 xHCI 並保持運作，要求取消或改為 device 才放開；沒插東西時照樣休眠。 |
| 補丁／套件 | kernel 7.4_rc5-r11 的 0246（未發布） |
| 驗證 | 12-17 r11：未接 PD、控制器已休眠約 70 秒時插入，約 3 秒後開始列舉、共約 8 秒裝置到齊；接上 PD 後換成 9 V 充電，USB 不斷線。先接 PD 再插也正常。拔除後約 4 秒恢復休眠。 |
| 上游查證 | usb-next（2026-12-15）的 mtu3、xhci-mtk 沒有相關處理，自寫最小修改。 |
| 原始紀錄 | [docs/35](../35-發布前修正詳述-2026-12-18.md) 第 10 項 |
| 狀態 | 已修正（未發布） |

### USB-14 擴充座插著開機，USB 控制器當掉（HC died）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 開機約 8 秒角色被切成 device，約 18 秒 `xHCI host controller not responding, assume dead`，擴充座裝置全部消失；Type-C 仍顯示 host。 |
| 根因 | pmOS 預設的 `/usr/lib/usb-signaller/usb-signaller.toml` 有 `default_mode="developer_mode"`，usb-signaller 啟動時強制寫 device，蓋掉 tcpm 的選擇。 |
| 解法 | `/etc/usb-signaller/usb-signaller.toml` 只留 `[main]`（不設 `default_mode`），角色就跟著 Type-C。 |
| 補丁／套件 | device 7-r38（pmaports `begonia-charge` 01989322b9，repo 補丁 0056，未發布）安裝 `/etc/usb-signaller/usb-signaller.toml`。 |
| 驗證 | 12-17 擴充座插著重開一次：角色維持 host、裝置都在、沒有 HC died。接 Mac 自動切成 device，`usb0` 取得 172.16.42.1、Mac 取得 172.16.42.2，可以 ping 與 SSH。以上用手動放置的設定測得；12-17 裝 7-r38 後（接 5 V 充電器）usb-signaller 讀到該檔且不設預設模式，12-18 以 7-r38＋kernel r14 重測：接著供電 hub 重開機 6 次，host 角色、網卡、9 V 都正常，`HC died`／`Data role mismatch` 0 次（第 1 次網卡重新辨識一次，之後 5 次未再現，原因未明）；同一次開機改接 Mac，Mac 取得 172.16.42.2，ping 與 SSH 正常。 |
| 上游查證 | usb-signaller [#43](https://codeberg.org/DylanVanAssche/usb-signaller/issues/43)：作者維持 `default_mode` 的行為並建議拿掉它，回報者在 OnePlus 6 驗證可行。 |
| 原始紀錄 | [docs/35](../35-發布前修正詳述-2026-12-18.md) 第 13 項 |
| 狀態 | 已修正，套件版實機驗證通過（未發布） |

### USB-15 接著供電中的 hub 重開機，USB 無限斷線重連

| 項目 | 內容 |
| --- | --- |
| 症狀 | 2026-12-17（kernel r12）接著有 PD 供電的 hub（`214b:7260`＋`35b5:3500` 網卡）重開機：約每 1.8 秒重置一次接頭，19:17 到 19:45 hub 離線為止約 28 分鐘都沒停；前 2 分鐘 USB 斷線 25 次，之後 hub 不再列舉。重開前同一個 hub 正常。 |
| 根因 | tcpm log 每輪都是 `Data role mismatch, initiating error recovery`。hub 一直有電，仍保留重開前的資料角色（手機是 DFP）；手機重開後從 UFP 開始，角色對不上。規範要求 error recovery 把 CC 放開，但 connector 節點沒有 `self-powered`，tcpm 的 `PORT_RESET` 維持 Rd（log `cc:=2`），hub 不知道要重來。USB-10 的 VIA 擴充座同樣遇到一次 mismatch，但重置一輪後就恢復，所以當時沒發現。 |
| 解法 | 0251：begonia connector 加 `self-powered;`，`PORT_RESET` 改用 `TYPEC_CC_OPEN`。要留意：開機時也會放開 CC；協商逾時後改走 hard reset，充電器與接電腦要回歸測試。 |
| 補丁／套件 | kernel 7.4_rc5-r13（未發布），pmaports `begonia-charge` 08eb756355；`pmaports-patches/linux-7.4/0055` |
| 驗證 | 12-17 r13：同一個供電 hub 接著重開機 3 次，USB 斷線 0、mismatch 0、HC died 0；hub 與網卡都在，9 V 充電、有線外網 ping 0% 遺失，taint 0、無失敗服務。tcpm 開機重置一次（`cc:=0`）後 hub 重新協商。執行中插入同一個 hub 也正常（PD 9 V、DR_SWAP）。從 hub 改接 Mac（PD）：自動切 device、5 V 2 A、沒有 hard reset、USB 網路正常。充電器回歸（電量約 92%）：PD（PPS）充電器約 0.6 秒協商到 9 V 2 A；5 V 充電器辨識為 DCP、上限 1.5 A；拔除都回到 500 mA。兩者都沒有 hard reset，taint 0。低電量大電流未在 r13 重測。 |
| 狀態 | 已修正，實機與回歸測試通過（未發布） |
| 原始紀錄 | [docs/35](../35-發布前修正詳述-2026-12-18.md) 第 12 項 |

## 試過但不採用的做法

- **DT `role-switch-default-mode = "peripheral"`**（USB-10）：可消除開機接擴充座時的 xhci 錯誤，但上游 MediaTek DT 沒有這種用例，且要重新驗證 runtime PM、接電腦、OTG；使用者決定維持上游。
- **把 tcpm 控制的 OTG regulator 接成控制器的 vbus-supply**（USB-07）：控制器持有參考會讓手機當 sink 時 VBUS 仍開著，改成 vbus 選用。
- **UFS 補 `mphy_rst`**（STOR-03）：主線會在每次主機重置時重置 MPHY，原廠平常不重置它，系統碟風險高，不補。
- **把 CMD13 警告也降級**（STOR-06）：使用者決定維持上游。

## 未解決與待確認

- USB 重新接上後的 5 秒全系統停頓（USB-12），無法重現。
- `/boot` 的 fsck 欄位要改 pmbootstrap 才能進發布映像（STOR-07）；需使用者同意回饋上游。
- UFS inline crypto 要真的啟用，得改用原廠 SMC 0x82000270 並在系統碟上驗證加解密，未做（STOR-03）。
- 序列轉接器未測；Sony 隨身碟慢的原因未確認。
- 插拔擴充座 udev 紀錄的第二輪是否在紀錄範圍內未確認（USB-11）。
- device 模式下 mtu3 擋休眠屬上游設計，未處理。

## 接手提示

- **測 OTG／擴充座**：`lsusb -t` 看拓樸（全是 480M）；Type-C 角色看 `/sys/class/typec/port0/{data_role,power_role}` 與 `/sys/kernel/debug/usb/tcpm-mt6360-tcpc.5.auto/log`（需 root）。開機時接著擴充座出現 1～3 行 `completion code 0x11` 是已知現象（USB-10），裝置最後都會認到。
- **長時間網路測試**：擴充座的 eth0 會被 NetworkManager 自動連上，測 Wi-Fi 前先 `nmcli dev disconnect eth0`。
- **測休眠時**：接電腦（device 角色）會擋 suspend；拔線或把 usb-role 寫 `none`。
- **runtime PM 檢查**：`cat /sys/bus/platform/devices/11201000.usb/power/runtime_status`（以及 xhci 的 `11200000.usb`），沒接線時應為 `suspended`。
- **SD 卡速度**：用 `dd if=/dev/mmcblk0 of=/dev/null bs=4M count=… iflag=direct`；預期 SDR104 約 80 MB/s。拔卡托時 4 行 CMD13 警告是預期的（STOR-06）；空卡托不應再有 CMD8／CMD55 警告，有的話檢查 0157、0190 是否還在。
- **追 5 秒停頓**：用 `systemd-run --unit=rmon sh /var/tmp/rmon.sh` 背景記錄（不要從 ssh 直接跑），重現時看 `/proc/interrupts` 是否有某個中斷暴增。
- **升 kernel 時注意 UFS**：上游若再改 lane／power mode 協商，先看 `ufshcd-mtk` 的 link startup 訊息；rootfs 找不到時 initramfs 會進 debug shell，用 USB 網路或刷回備份 boot 救。
- **建議下一步**：把 `/boot` `0 2` 回饋 pmbootstrap（需使用者同意）；有機會時用 rmon 再嘗試重現 USB-12。
