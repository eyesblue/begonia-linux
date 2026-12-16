# 不支援與決定不做的項目

[回移植文件索引](README.md)

本頁列出 begonia 上不支援、未驗證或使用者決定不做的功能：每項寫現況、原因、誰在何時決定，以及若之後要做該從哪裡開始。最後一節彙整全專案仍未解決、部分解決或未確認的項目。

範圍決定的兩個時間點：
- 2026-12-02（[docs/17](../17-參考原廠補齊硬體-2026-12-02.md) 開頭）：使用者決定相機、數據機、指紋、APU 不移植（需要閉源 HAL／TEE／韌體）。
- 2026-12-05（[docs/24](../24-周邊收尾-2026-12-05.md) 開頭）：使用者指示「數據機（含 PA、SAR）、相機、GPS／FM、指紋、NFC、Tianma 不用；其他先修」；光感校正不用；deep 休眠照舊不測。

## 現況一覽

| 功能 | 狀態 | 相關補丁／套件 | 最後驗證 |
| --- | --- | --- | --- |
| 數據機（行動網路、通話、SMS；含 PA、SAR） | 🚫 不做 | 0003（7.1）vmodem always-on | — |
| 相機（前後鏡頭、ISP） | 🚫 不做 | — | — |
| GPS | 🚫 不做 | — | — |
| FM 收音機 | 🚫 不做 | — | — |
| 指紋 | 🚫 不做 | — | — |
| NFC（NXP） | 🚫 不做（有驅動，`nfc0` 已註冊，未實測） | — | docs/18 確認 `nfc0` 存在 |
| APU（AI 加速器）、vendor 節點 `md_attr_node`、`vpu_core0` | 🚫 不做 | — | — |
| Tianma 面板 | ⚠️ 有 DTB 子套件，未實測 | `device-xiaomi-begonia-kernel-tianma` | 無法實測（測試機是 CSOT） |
| SMB1351 並聯充電 | ❌ 不支援（只開 I2C8）；9 V PD 已在 r9 可用（未發布） | 0214（7.3）；0241（7.4） | docs/24 r19；[docs/34](../34-分段溫度保護與9V快充-2026-12-16.md) |
| 藍牙通話聲音（HFP／SCO） | 🚫 不做 | — | docs/19 |
| 影片硬體解碼 | ✅ v0.1.2 起可用：kernel 解碼器（0225～0231）、`libva-v4l2_request`、`temp/mesa`；mpv 經 VA-API 零複製（`device-xiaomi-begonia-mpv`）。Firefox 被 RDD 沙箱擋（bug 2080696）；Parole／GStreamer 在 CPU 解 tile，1440p 掉幀 | 7.4_rc5-r5、device 7-r30／r31 | docs/21、docs/31 |
| 影片硬體編碼 | 🧪 實驗版：kernel 編碼器 H.264／HEVC 720p／1080p 可用（FFmpeg `h264_v4l2m2m`）；4K 不可用、只有 CBR；沒有 VA-API 編碼，RustDesk 等走 VA-API 的程式用不到 | 7.4_rc5-r8（0233～0237，未發布） | docs/33 |
| Waydroid | ✅ 7.4_rc5-r7 起可用（Rust binder mmap 修正）：LineageOS 20、Panfrost 繪圖、網路需啟用 `waydroid-nftrules`；測試機搭配 Plasma Mobile 驗證，不在發布映像 | 7.4_rc5-r7（補丁 0232，未發布） | docs/29、docs/32 |
| deep（suspend-to-RAM）休眠 | 🚫 不做（只用 s2idle） | `mem_sleep_default=s2idle` | docs/14、docs/29 |
| 光感絕對值校正 | 🚫 不做 | — | docs/24 |

## 硬體與驅動

| 功能 | 硬體 | 現有驅動／節點 | 原廠做法 |
| --- | --- | --- | --- |
| 數據機 | MD（MT6785 內建） | 無驅動；MD 電源域與 vmodem 由 LK 開著 | 閉源韌體／HAL |
| SAR 感測器 | ADUX1050，I2C 2 0x2c | 無驅動 | SCP 韌體 `MEMS_Driver/sar/adux1050.c` |
| 相機 | 前後鏡頭、ISP | 無驅動、無 DT | 閉源 HAL／TEE／韌體 |
| GPS、FM | connsys | 無（走 vendor WMT，未移植這兩部分） | vendor WMT |
| 指紋 | — | 無主線驅動 | 依賴 TEE |
| NFC | NXP（型號文件未記載） | 有驅動，`nfc0` 已註冊 | — |
| APU | — | 無 | 閉源韌體 |
| 第二充電晶片 | Qualcomm SMB1351，I2C8（Linux `i2c-5`）0x1d | 無驅動（上游沒有） | `drivers/power/supply/mediatek/charger_begonia/` |
| BTCVSD | connsys 藍牙語音 | 上游有 `mtk-btcvsd.c`，但沒有 DT 使用、沒有 machine driver | 原廠 DT |
| 影片編解碼 | VDEC／VENC | 解碼器 v0.1.2 起可用（0225～0231）；編碼器實驗版 7.4_rc5-r8（0233～0237，未發布）；皆為 masterxq 無韌體驅動 | VCU＋閉源 `/vendor/bin/vpud` |

## 問題與解法

### NS-01 數據機（含 PA、SAR）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 沒有行動網路、通話、SMS。I2C 2 的 0x2c（ADUX1050 SAR）沒有驅動。vmodem 為了避免重置必須常開。 |
| 根因 | 數據機需要閉源韌體／HAL。7.1 開機約 30 秒 SoC 重置的原因是 regulator late cleanup 關掉 LK 開著的 `vmodem`（主線 `mt6359` 不會拒絕關 `use_count == 0` 的 regulator），所以 0003 把 vmodem 設 always-on（同 `mt6358.dtsi`；之後 vsram_md、vaud18、vrf18、vbif28、vapu 也設常開）。SAR 的用途是靠近人體時降低數據機發射功率，數據機不用就不需要。 |
| 解法 | 不實作。0003 保留，等有 modem 驅動或 MD 電源域 supply 後再移除（docs/12）。 |
| 補丁／套件 | 0003（7.1 系列編號） |
| 上游查證 | 上游只有 ADUX1020，沒有 ADUX1050；vmodem 做法同主線 `mt6358.dtsi`。 |
| 驗證 | 不適用。 |
| 決定 | 2026-12-02 使用者決定不移植（docs/17）；2026-12-05 再確認「數據機（含 PA、SAR）不用」（docs/24）。 |
| 若要做 | 先處理 vmodem 常開耗電：正確關閉並隔離 MD 電源域，或把 vmodem 設為 MD 域的 supply；測試「vmodem 能否不常開」需使用者在場（失敗會開機重置，要進 fastboot 救）。數據機本身需要 MediaTek CCCI 與閉源 MD 韌體，主線沒有對應框架（未確認是否有社群移植）。 |
| 狀態 | 使用者決定不做；vmodem 常開耗電未解決 |
| 原始紀錄 | [docs/06](../06-Linux7.1移植與Wi-Fi-2026-12-01.md)「7.1 開機約 30 秒重置」、[docs/12](../12-自寫機制清查-2026-12-01.md)「保留」、[docs/13](../13-硬體盤點-2026-12-01.md)「沒有驅動」、[docs/14](../14-已知問題第二輪-2026-12-01.md)「數據機電源（未做）」、[docs/24](../24-周邊收尾-2026-12-05.md) 開頭與第六節 |

### NS-02 相機

| 項目 | 內容 |
| --- | --- |
| 症狀 | 前後鏡頭、ISP 無驅動、無 DT。 |
| 根因 | 需要閉源 HAL／TEE／韌體。 |
| 解法 | 不實作。ISP 電源域已由補丁 0031（7.1）加上子系統時脈，開機後可正常關閉，不會常開耗電。 |
| 補丁／套件 | — |
| 上游查證 | 文件未記載。 |
| 驗證 | 不適用。 |
| 決定 | 2026-12-02 使用者決定（docs/17）；2026-12-05 再確認（docs/24）。 |
| 若要做 | 先查主線與 linux-media 有沒有 MT6785 ISP（Camsys）與這支手機感光元件的驅動；原廠 kernel（MiCode `begonia-r-oss`）只當硬體參考。 |
| 狀態 | 使用者決定不做 |
| 原始紀錄 | [docs/13](../13-硬體盤點-2026-12-01.md)「沒有驅動」、[docs/14](../14-已知問題第二輪-2026-12-01.md)「電源域一直開著」、[docs/17](../17-參考原廠補齊硬體-2026-12-02.md) 開頭、[docs/24](../24-周邊收尾-2026-12-05.md) 開頭 |

### NS-03 GPS

| 項目 | 內容 |
| --- | --- |
| 症狀 | 沒有 GPS。 |
| 根因 | GPS 在 connsys 上，走 vendor WMT；本專案只移植了 WMT 的 Wi-Fi 與藍牙部分。 |
| 解法 | 不實作。docs/16 時列為「尚未評估」，docs/24 使用者決定不用。 |
| 補丁／套件 | — |
| 上游查證 | 文件未記載。 |
| 驗證 | 不適用。 |
| 決定 | 2026-12-05 使用者決定（docs/24）。 |
| 若要做 | 從 mt6785-mainline MR !2（Wi-Fi／藍牙／WMT 堆疊的來源）與原廠 connsys GPS 驅動著手，需要 GPS 韌體與使用者空間（gpsd 或 ModemManager 以外的介面）；dmesg 的 `host i2s/gps sync pin not defined` 也與此有關（見 [Wi-Fi 頁](CONNECTIVITY.md)）。 |
| 狀態 | 使用者決定不做 |
| 原始紀錄 | [docs/13](../13-硬體盤點-2026-12-01.md)「沒有驅動」、[docs/16](../16-交接-2026-12-02.md)「五、待辦」第 7 項、[docs/24](../24-周邊收尾-2026-12-05.md) 開頭 |

### NS-04 FM 收音機

| 項目 | 內容 |
| --- | --- |
| 症狀 | 沒有 FM。 |
| 根因 | FM 也在 connsys 上，走 vendor WMT，未移植。 |
| 解法 | 不實作。 |
| 補丁／套件 | — |
| 上游查證 | 文件未記載。 |
| 驗證 | 不適用。 |
| 決定 | 2026-12-05 使用者決定（docs/24）。 |
| 若要做 | 同 GPS，從 vendor WMT 的 FM 部分著手；音訊路徑還要接到 MT6785 AFE。 |
| 狀態 | 使用者決定不做 |
| 原始紀錄 | [docs/13](../13-硬體盤點-2026-12-01.md)、[docs/24](../24-周邊收尾-2026-12-05.md) 開頭 |

### NS-05 指紋

| 項目 | 內容 |
| --- | --- |
| 症狀 | 沒有指紋驅動。 |
| 根因 | 原廠依賴 TEE，主線沒有驅動。 |
| 解法 | 不實作。 |
| 補丁／套件 | — |
| 上游查證 | 文件未記載。 |
| 驗證 | 不適用。 |
| 決定 | 2026-12-02（docs/17）、2026-12-05（docs/24）使用者決定。 |
| 若要做 | 需要能在 TEE 外存取感測器的驅動與 libfprint 支援；先確認感測器型號與 libfprint 是否已有支援（未確認）。 |
| 狀態 | 使用者決定不做 |
| 原始紀錄 | [docs/13](../13-硬體盤點-2026-12-01.md)、[docs/17](../17-參考原廠補齊硬體-2026-12-02.md) 開頭、[docs/24](../24-周邊收尾-2026-12-05.md) 開頭 |

### NS-06 NFC

| 項目 | 內容 |
| --- | --- |
| 症狀 | `nfc0` 已註冊，但沒有實測。 |
| 根因 | 實測需要 NFC 標籤與 neard，需使用者在場。 |
| 解法 | 不實測。 |
| 補丁／套件 | — |
| 上游查證 | 文件未記載。 |
| 驗證 | docs/18 的 7.3 首次開機確認 `nfc0` 存在；功能未驗證。 |
| 決定 | 2026-12-05 使用者決定不用（docs/24）。 |
| 若要做 | 裝 neard，用 NFC 標籤測讀取；確認 NXP 晶片型號與韌體（文件未記載）。 |
| 狀態 | 使用者決定不做（有驅動、未驗證） |
| 原始紀錄 | [docs/13](../13-硬體盤點-2026-12-01.md)「有驅動但未完整驗證」、[docs/14](../14-已知問題第二輪-2026-12-01.md)「需要使用者在場」、[docs/16](../16-交接-2026-12-02.md)、[docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第八節、[docs/24](../24-周邊收尾-2026-12-05.md) 開頭 |

### NS-07 APU 與 vendor 專用節點

| 項目 | 內容 |
| --- | --- |
| 症狀 | APU（AI 加速器）未移植；DT 的 `md_attr_node`、`vpu_core0` 有節點但沒有驅動。 |
| 根因 | APU 需要閉源韌體；兩個節點是原廠專用節點。 |
| 解法 | 不實作。APU 的 `vapu`（MT6360 BUCK1）為了避免開機 30 秒重置設為 always-on（docs/15）。 |
| 補丁／套件 | — |
| 上游查證 | 無。 |
| 驗證 | 不適用。 |
| 決定 | APU：2026-12-02 使用者決定（docs/17）。`md_attr_node`、`vpu_core0`：docs/13 只列出、未評估。 |
| 若要做 | 先確認 `vpu_core0`、`md_attr_node` 是否可從 DT 移除而不影響開機（未評估）；APU 需閉源韌體，主線沒有對應驅動。 |
| 狀態 | 使用者決定不做（vendor 節點：未評估） |
| 原始紀錄 | [docs/13](../13-硬體盤點-2026-12-01.md)「沒有驅動」、[docs/17](../17-參考原廠補齊硬體-2026-12-02.md) 開頭 |

### NS-08 Tianma 面板未實測

| 項目 | 內容 |
| --- | --- |
| 症狀 | begonia 有 CSOT 與 Tianma 兩種面板，測試機是 CSOT，Tianma 版從沒在實機跑過。 |
| 根因 | 沒有 Tianma 實機。 |
| 解法 | 提供 `device-xiaomi-begonia-kernel-tianma` 子套件（與 `-kernel-csot` 擇一，選對應 DTB）。docs/23 對齊了 DT／驅動的 init 序列與時序（與原廠一致），LCD bias（0194：vboost 5.8 V、vpos／vneg 5.5 V）與 reset 脈衝（0193）也對齊原廠，但無法實測。 |
| 補丁／套件 | `device-xiaomi-begonia-kernel-tianma`；0193、0194（7.3） |
| 上游查證 | 原廠。 |
| 驗證 | 無法實測。 |
| 決定 | 2026-12-05 使用者指示 Tianma 不用（docs/24）。 |
| 若要做 | 需要 Tianma 面板的機器。換面板版本：`sudo apk add device-xiaomi-begonia-kernel-tianma`（會移除另一個並重寫 boot 分割區）；刷之前先備份 boot。救援方式見[開機頁](BOOT.md)。 |
| 狀態 | 未驗證 |
| 原始紀錄 | [docs/06](../06-Linux7.1移植與Wi-Fi-2026-12-01.md)「升級注意」、[docs/16](../16-交接-2026-12-02.md)、[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) 第六節、[docs/24](../24-周邊收尾-2026-12-05.md) 開頭 |

### NS-09 9 V 快充與 SMB1351 並聯充電

| 項目 | 內容 |
| --- | --- |
| 症狀 | 充電頭提供 5 V 3 A／9 V 3 A／12 V 2.5 A／15 V 2 A／20 V 1.5 A／PPS，手機只宣告 5 V 2 A（sink-pdos `0x220190c8`），協商到 5 V 2 A。第二顆充電晶片 SMB1351 沒有驅動。 |
| 根因 | sink-pdos 只有 5 V 2 A；真正瓶頸是 ICHG 1.8 A（原廠 2 A）。SMB1351（I2C8 0x1d，`qcom,smb1351-charger`）在原廠當副充電器並聯；上游沒有驅動（smb347 只支援 SMB345／347／358，qcom_smbb 是 PMIC 內建充電器）。 |
| 解法 | 不實作。評估：只把 sink-pdos 加 9 V 不會變快（5 V 2 A 已足以供應 1.8 A），9 V 的好處只是輸入電流小、線損與發熱低；MT6360 已設 VINOVP 14.5 V。0214（kernel 7.3.7-r19）只開 I2C8（GPIO154／155，bootloader 已設成 mode 1 SDA8／SCL8），讓晶片看得到。 |
| 補丁／套件 | 0214（7.3 系列） |
| 上游查證 | 上游 smb347、qcom_smbb；原廠 `charger_begonia`；downstream DT。 |
| 驗證 | 7.3.7-r8 快充基準（電量 77%，`local/logs/charge-pd-baseline-r8-20261204.txt`）：開始 1.61 A，數秒內 4.33 V 進入定電壓段，1.6 → 1.0 A 遞減，電池 37.6～38.1 °C。r19：`i2cdetect -r` 在 0x1d 有回應；單位元組讀多數暫存器失敗、0x3a／0x3b 讀到 0xff，存取方式待查。 |
| 後續 | 2026-12-16：7.4_rc5-r9 用 MT6360 單獨做 9 V（ICHG 2.5 A），協商已實測、低電量大電流未測；SMB1351 維持不做。見 [docs/34](../34-分段溫度保護與9V快充-2026-12-16.md) |
| 決定 | docs/24（2026-12-05）：要用 SMB1351 必須新寫驅動，屬最後手段，等確定需要並聯快充再做（文件未寫明是使用者決定或代理建議）。沒有它時充電仍由 MT6360 負責。 |
| 若要做 | (1) 提高 ICHG 到原廠 2 A，並在低電量時重測大電流段；(2) 查清 SMB1351 的暫存器存取方式（單位元組讀取失敗）；(3) 新寫 SMB1351 驅動並研究與 MT6360 並聯；(4) 之後才有必要在 sink-pdos 加 9 V。依 AGENTS.md，原廠 `charger_begonia` 只當硬體行為參考。 |
| 狀態 | 未解決（限制） |
| 原始紀錄 | [docs/09](../09-充電電流-2026-12-01.md)「之後可做」「快充基準」、[docs/13](../13-硬體盤點-2026-12-01.md)、[docs/16](../16-交接-2026-12-02.md)「六」、[docs/24](../24-周邊收尾-2026-12-05.md) 第七節 |

### NS-10 藍牙通話聲音（HFP）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 切到 HFP 後建立 16 kHz 單聲道 sink／source，btmon 看到 `Enhanced Setup Synchronous Connection`（Data Path = HCI）與 `Synchronous Connect Complete` 成功（eSCO、Air mode Transparent），但 `hciconfig` 的 sco rx／tx 一直是 0，錄音沒有樣本。A2DP 不受影響。 |
| 根因 | MediaTek connsys 的 SCO 語音走 BTCVSD（與 connsys 共用記憶體），不走 HCI。上游有 `sound/soc/mediatek/common/mtk-btcvsd.c`（`mediatek,mtk-btcvsd-snd`，有 binding）且 DT 參數可沿用原廠，但沒有任何 DTS 或 machine driver 接上；即使接上也是獨立 ALSA PCM，而 PulseAudio 只支援經 HCI socket 的 SCO，不支援 SCO 走 PCM。 |
| 解法 | 不實作，音效後端維持 PulseAudio。 |
| 補丁／套件 | — |
| 上游查證 | Linux 上游 `mtk-btcvsd.c` 與 binding、原廠 DT、PulseAudio／PipeWire 能力。 |
| 驗證 | — |
| 決定 | 2026-12-03 使用者決定先擱置（docs/19）；2026-12-05 使用者決定先不做（docs/24）。 |
| 若要做 | 屬架構選擇：換 PipeWire（bluez5 SCO offload）或自寫橋接。先在 DT 加 `mtk-btcvsd-snd` 節點（參數照原廠），確認 ALSA PCM 有樣本，再處理使用者空間。 |
| 狀態 | 使用者決定不做 |
| 原始紀錄 | [docs/13](../13-硬體盤點-2026-12-01.md)、[docs/19](../19-音效UCM-2026-12-03.md) 第五節與附「藍牙 BR/EDR 實測」、[docs/24](../24-周邊收尾-2026-12-05.md) 第十一節 |

### NS-11 影片硬體解碼

| 項目 | 內容 |
| --- | --- |
| 症狀 | Firefox 播影片時畫面合成用 GPU，但解碼在 RDD 程序以 CPU 軟體解碼（約 80% CPU）；RDD 載入 libva 但沒有 VA 驅動，沒有 `/dev/video*`。2026-12-07（7.4_rc5）mpv 約 270% CPU，連同 RustDesk 與充電，大核 90 °C、電池 44 °C（降頻正常作動）。 |
| 根因 | kernel 已編 `CONFIG_VIDEO_MEDIATEK_VCODEC=m`，但 `mt6785.dtsi` 沒有解碼器節點；上游 vcodec 解碼器只支援 mt8173（VPU 韌體）與 mt8183／8186／8188／8192／8195（SCP 韌體），沒有 mt6785，也沒有無韌體模式。原廠走 VCU，把命令轉給閉源 `/vendor/bin/vpud`，無法用於 Linux。 |
| 解法 | 2026-12-11～12 已實作（見下方「狀態」與 docs/31）。原評估：不做，獨立成另一個專案。唯一候選是 masterxq/linux 分支 7.3（Moto G60s lisbon，MT6785／Helio G95）的無韌體解碼器（2026-11-18～25）：`899552ac66` 共用（+608）、`c5c530499a` H.264／HEVC（+3403）、`6b5ef2b821` MPEG-2／VP8／VP9／MPEG-4／H.263（+5218）、`f2a7863058` MDP 轉換（+1083）、`b5517054d5` 編碼器、`9f1e04b8ec` JPEG 編碼器、`cd8a9f354a` mmsys／mutex、`3c02003dfc`、`b6702f3c9f` DT、`bcb6d9275c` binding；使用者空間是同作者的 libva-v4l2_request fork。風險：約 1.2 萬行、單一作者、一個月內寫成、未經上游審查，暫存器資料來源未寫明（未確認）。 |
| 補丁／套件 | — |
| 上游查證 | Linux 上游 `drivers/media/platform/mediatek/vcodec`；原廠 begonia-r-oss；masterxq；pmOS（無 mt6785 解碼套件，mt8183 有走 SCP 的 MR）；上游郵件列表（未找到，未確認）；2026-12-07 再搜 kalpakprod/mt6785-linux、Lenovomarchy（Yoga Tab 11，標示 missing）、pmOS wiki、mtk-mainline 其他 Helio 樹、vpud 逆向專案（無）。 |
| 驗證 | — |
| 決定 | 2026-12-07 使用者決定不做（docs/21），docs/24 記為「獨立成一個專案處理」。 |
| 若要做 | 另開 worktree（先確認空間，見 AGENTS.md），先帶 larb2（VDEC）、larb3（VENC）、larb6 節點與 VDEC 電源域時脈名稱的前置 commit（`M4U_PORT_VDEC_*` 已有），cherry-pick masterxq 的解碼器、只開解碼器，用 `v4l2-ctl`、GStreamer `v4l2slh264dec` 測 H.264，再評估 libva fork 打包。mmsys／mutex 修改與 kernel 7.3.7-r5 的顯示交接重疊，要重測開機閃爍；Firefox 只走 VA-API，RDD 沙箱能否開 `/dev/video*`、`/dev/media*` 未確認。不採用：反編譯原廠 vpud／`libvcodecdrv.so` 等約 3 MB 閉源函式庫（工程量大且有授權問題）。 |
| 狀態 | 2026-12-11 使用者改為要做；v0.1.2（2026-12-12）發布：kernel 7.4_rc5-r5 解碼器、`temp/libva-v4l2_request`、`temp/mesa`（Panfrost MTK tiled 修正）、device 7-r30／r31（mpv 預設硬解、預設播放器）。2026-12-16 `temp/libva-v4l2_request` r3 修正 Chromium 綠畫面（r2 在多支影片同播時仍全綠，已被取代）；`temp/mesa` r1 修正 Chromium 重複顯示舊畫面。兩者要一起發布；維護者 12-16 驗收 YouTube 正常，先積著、未發布。未解：Firefox RDD 沙箱、GStreamer GL 解 tile shader 上游錯誤、Parole（Xv）CPU 解 tile、10-bit HEVC 未測。 |
| 原始紀錄 | [docs/21](../21-影片硬體解碼評估-2026-12-04.md)、[docs/24](../24-周邊收尾-2026-12-05.md) 第十一節、[docs/31](../31-影片硬體解碼上機-2026-12-11.md)（kernel 解碼器、VA-API、Mesa 修正、mpv 預設、發布） |

### NS-12 Waydroid（Rust binder）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 7.4 `olddefconfig` 後 binder 消失。 |
| 根因 | 上游 7.4 移除 C binder，只剩 `ANDROID_BINDER_IPC_RUST`。 |
| 解法 | 開 `CONFIG_RUST=y`＋Rust binder；makedepends 加 `clang-libclang rust rust-bindgen rust-src rustfmt`（與 mainline 相同）。Rust binder 只提供 binderfs：沒有 `/dev/binder`，掛 binderfs 後有 binder、hwbinder、vndbinder（Waydroid 本來就用 binderfs）。 |
| 補丁／套件 | kernel 7.4_rc5-r0 起 |
| 上游查證 | pmaports `kconfigcheck.toml`（`>=7.4_rc1` aarch64 waydroid／rust 類別要求 `ANDROID_BINDER_IPC_RUST=y`）、pmOS `linux-postmarketos-mainline` 7.4_rc4。 |
| 驗證 | 2026-12-12：r6 以前 binder mmap 一律 EINVAL（上游 bindgen 對 `sched_statistics` 對齊錯誤，`CONFIG_SCHEDSTATS=n` 觸發，Rust-for-Linux issue 1269），Waydroid 無法開機；7.4_rc5-r7 移植上游修正（補丁 0232）後 Android 25 秒開機、Panfrost 繪圖、網路正常。 |
| 決定 | 不放進發布映像（測試機搭配 Plasma Mobile 驗證）；kernel 修正隨下次發布。 |
| 使用 | 裝 `waydroid waydroid-nftrules`，`waydroid init`，連結 `/usr/share/nftables.avail/51_waydroid.nft` 到 `/etc/nftables.d/`，需要 Wayland 桌面（Plasma Mobile、Phosh 等）。 |
| 狀態 | ✅ 可用（kernel r7 未發布） |
| 原始紀錄 | [docs/27](../27-Linux7.4遷移評估-2026-12-06.md)、[docs/29](../29-Linux7.4上機測試-2026-12-07.md) 第二節、[docs/32](../32-Plasma-Mobile與Waydroid-2026-12-12.md) |

### NS-13 deep 休眠（suspend-to-RAM）

| 項目 | 內容 |
| --- | --- |
| 症狀 | deep 休眠卡死、無法喚醒；只能用 s2idle。 |
| 根因 | 沒有 SPM／SSPM 驅動（SSPM mbox1 0x10460000）；詳細調查見[休眠省電頁](POWER.md)。 |
| 解法 | kernel 參數 `mem_sleep_default=s2idle`；deep 不測。原廠介面已調查（docs/17），未實作。 |
| 補丁／套件 | device `kernel-cmdline.conf` |
| 上游查證 | 見[休眠省電頁](POWER.md)。 |
| 驗證 | s2idle：7.4_rc5-r0 `rtcwake -m freeze -s 15` ×3，3/3 成功；約 1.2 s 被 Wi-Fi 喚醒（同 7.3）。 |
| 決定 | 2026-12-05 使用者指示「deep 休眠照舊不測」（docs/24）。 |
| 若要做 | 從 docs/17「deep 休眠：原廠介面」的調查結果開始；失敗會卡死，需使用者在場用按鍵救回。 |
| 狀態 | 使用者決定不做 |
| 原始紀錄 | [docs/14](../14-已知問題第二輪-2026-12-01.md)「系統休眠」、[docs/17](../17-參考原廠補齊硬體-2026-12-02.md)、[docs/24](../24-周邊收尾-2026-12-05.md) 開頭、[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### NS-14 其他使用者決定維持現狀的小項

| 項目 | 決定 | 出處 |
| --- | --- | --- |
| 光感絕對值校正（偏低 2～3 個數量級） | 2026-12-05 使用者表示不用（見 [INPUT-SENSORS.md](INPUT-SENSORS.md) SENS-07） | [docs/24](../24-周邊收尾-2026-12-05.md) 開頭 |
| 電源鍵喚醒時鍵盤區短暫閃一下 | 使用者接受，不改 kernel（見 [USERSPACE.md](USERSPACE.md) UI-07） | [docs/07](../07-console電源鍵熄屏字型-2026-12-01.md) |
| 耳機線控按鍵在場驗證 | 0210 已實作，2026-12-06 使用者決定不測 | [docs/24](../24-周邊收尾-2026-12-05.md) 第三節 |
| 拔耳機後麥克風不回內建 | 2026-12-06 使用者決定不測 | [docs/24](../24-周邊收尾-2026-12-05.md) 第五節 |
| 錄音開頭爆音 | 硬體啟動暫態，與原廠相同，不修 | [docs/24](../24-周邊收尾-2026-12-05.md) 第四節 |
| 開機時接著擴充座的 xhci 錯誤（tcpm 角色切換） | 使用者決定維持上游，不加 `role-switch-default-mode` | [docs/29](../29-Linux7.4上機測試-2026-12-07.md) |
| 拔 SD 卡托時 CMD13 警告 | 使用者決定維持上游 | [docs/29](../29-Linux7.4上機測試-2026-12-07.md) |
| 出廠 Wi-Fi MAC／藍牙位址 | 使用者決定不讀 nvdata；藍牙用 bootmac，Wi-Fi 用 NetworkManager 每連線固定的隨機 MAC（[CONNECTIVITY.md](CONNECTIVITY.md) WIFI-16） | [docs/10](../10-藍牙-2026-12-01.md)、[docs/26](../26-Z01R修正比對-2026-12-06.md) |

## 試過但不採用的做法

- **反編譯原廠 vpud／解碼函式庫**：`/vendor/bin/vpud` 只有 15 KB，解碼邏輯在 `libvcodecdrv.so`（約 1 MB）、`libvpud_vcodec.so`、`libh264dec_*`、`libHEVCdec_sa`、`libvp9dec_sa` 等約 3 MB 閉源函式庫；工程量大且有授權問題，不採用（[docs/21](../21-影片硬體解碼評估-2026-12-04.md)「補充搜尋」）。
- **只在 sink-pdos 加 9 V**：評估後不會變快，瓶頸是 ICHG（[docs/09](../09-充電電流-2026-12-01.md)）；r9 同時提高 ICHG（[docs/34](../34-分段溫度保護與9V快充-2026-12-16.md)）。

## 未解決與待確認

本頁各項的未解決部分：vmodem 常開耗電（NS-01）、vendor 節點未評估（NS-07）、Tianma 未實測（NS-08）、SMB1351 暫存器存取方式（NS-09）。全專案彙整見下節。

## 全專案未解決與待確認清單

彙整 2026-12-08 為止所有原始紀錄中，**以最新文件判斷**仍為未解決、部分解決、未驗證或未確認的項目。早期列為未解決、但後續文件已修正的（例如偶發開機黑屏、DPMS vblank 逾時、觸碰喚醒多送一個字、IOMMU direct mapping、Sony 隨身碟慢、BR/EDR 未測）不列入。「所屬頁面」寫的是主題，對應的移植文件頁見 [索引](README.md)。

| 項目 | 所屬頁面 | 原因／現況 | 出處 |
| --- | --- | --- | --- |
| 數據機、相機、GPS、FM、指紋、NFC、APU | 不支援（本頁 NS-01～07） | 使用者決定不做 | [docs/17](../17-參考原廠補齊硬體-2026-12-02.md)、[docs/24](../24-周邊收尾-2026-12-05.md) |
| vmodem（及 vsram_md 等）常開耗電、vmodem 能否不常開 | 電源／充電；本頁 NS-01 | 沒有 modem 驅動或 MD 電源域 supply；測試失敗會開機重置，需使用者在場 | [docs/06](../06-Linux7.1移植與Wi-Fi-2026-12-01.md)、[docs/11](../11-已知問題修正-2026-12-01.md)、[docs/14](../14-已知問題第二輪-2026-12-01.md) |
| 音效驅動載入時關 vrf18／vbif28 偶發重置 | 音效 | 以常開迴避，根因未確認 | [docs/16](../16-交接-2026-12-02.md)、[docs/17](../17-參考原廠補齊硬體-2026-12-02.md) |
| `md_attr_node`、`vpu_core0` vendor 節點 | 不支援（NS-07） | 未評估 | [docs/13](../13-硬體盤點-2026-12-01.md) |
| Tianma 面板 | 顯示；本頁 NS-08 | 沒有實機，無法實測 | [docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) |
| 開機畫面交接 100 輪（7.4） | 顯示／開機 | 7.4 上尚未重跑 docs/20 的 100 輪測試 | [docs/29](../29-Linux7.4上機測試-2026-12-07.md) |
| 黑屏修正的因果確認 | 顯示 | 未做（決定暫不追） | [docs/20](../20-開機黑屏-2026-12-03.md) 第四、九節 |
| r5 開機交接空檔 | 顯示 | 現象已消失，機制未解釋 | [docs/20](../20-開機黑屏-2026-12-03.md) 第八、九節 |
| `-x11` 子套件寫死 `card1` | 使用者空間（UI-12） | 前提是 simpledrm 先註冊；順序改變會 `no screens found` | [docs/20](../20-開機黑屏-2026-12-03.md) 第十節 |
| late IOMMU probe at driver bind WARN | 顯示 | docs/17 記為未解決，後續文件未再提及（未確認現況） | [docs/17](../17-參考原廠補齊硬體-2026-12-02.md) |
| 影片硬體解碼：Firefox、Parole／GStreamer | 影片（NS-11） | Firefox 被 RDD 沙箱擋（bug 2080696）；GStreamer GL 解 tile shader 上游錯誤（Mesa 有列 MTK modifier 但為 external-only，GStreamer 協商影響未確認）；Parole 走 Xv 只能 CPU 解 tile | [docs/31](../31-影片硬體解碼上機-2026-12-11.md) |
| GPU `js fault DATA_INVALID_FAULT` | 顯示／GPU | 只出現一次，glmark2 全套無法重現 | [docs/24](../24-周邊收尾-2026-12-05.md) 第八節 |
| SMB1351 驅動 | 充電；本頁 NS-09 | 上游無驅動，最後手段；9 V 快充改由 MT6360 單獨做（r9，協商已實測） | [docs/34](../34-分段溫度保護與9V快充-2026-12-16.md)、[docs/24](../24-周邊收尾-2026-12-05.md) |
| 充電待測：低電量大電流、SDP 回 500 mA、充滿顯示 100%／Full | 充電 | 待使用者在場；文件只見 93%、77% 量測 | [docs/09](../09-充電電流-2026-12-01.md)、[docs/14](../14-已知問題第二輪-2026-12-01.md) |
| 電量：大電流或剛插拔時短暫偏差；電流 scale 假設 5 mΩ | 電池 | 已知限制／假設值 | [docs/08](../08-電池電量-2026-12-01.md) |
| 關機充電畫面電量數字跳動 | 電源／關機充電 | 要準確需庫侖計（未採用），接受 | [docs/25](../25-關機充電調查-2026-12-06.md) 第七節 |
| 機身（握持）溫度溫控 | 電源／溫控 | 沒有機身溫度感測；電池溫度降頻部分彌補 | [docs/14](../14-已知問題第二輪-2026-12-01.md) |
| MT6359 PMIC 溫度依賴未合併的上游系列 | 電源／溫控 | 0211 是 Roman Vivchar mt6323 v2（未合併） | [docs/24](../24-周邊收尾-2026-12-05.md) 第一節 |
| USB 重新接上後 5 秒全系統停頓 | USB／電源 | 無法重現，維持觀察（`/var/tmp/rmon.sh`） | [docs/25](../25-關機充電調查-2026-12-06.md) 第五節 |
| udev 風暴對照第二輪是否在紀錄內 | USB | 使用者做兩輪，紀錄期間只見一輪 | [docs/29](../29-Linux7.4上機測試-2026-12-07.md) |
| USB device 模式下 mtu3 阻止 suspend | 休眠省電 | 上游設計，不處理 | [docs/14](../14-已知問題第二輪-2026-12-01.md) |
| s2idle 約 1.2～1.7 秒被 Wi-Fi 喚醒 | 休眠省電／Wi-Fi | 設計行為（限制） | [docs/14](../14-已知問題第二輪-2026-12-01.md)、[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |
| deep 休眠 | 休眠省電；本頁 NS-13 | 不可用，使用者決定不測；原廠介面調查未實作 | [docs/17](../17-參考原廠補齊硬體-2026-12-02.md)、[docs/24](../24-周邊收尾-2026-12-05.md) |
| cluster-off idle state | 休眠省電 | 開啟會重開循環，保持 disabled | [docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md)、[docs/25](../25-關機充電調查-2026-12-06.md) |
| wakeup source MT662x 偏多（4 分鐘 172 次） | 休眠省電／Wi-Fi | 原因未記載，未處理 | [docs/29](../29-Linux7.4上機測試-2026-12-07.md) |
| `rmmod wlan_gen4m` oops、卸載 Wi-Fi 模組會卡住 | Wi-Fi | 未修，迴避 | [docs/11](../11-已知問題修正-2026-12-01.md)、[docs/14](../14-已知問題第二輪-2026-12-01.md) |
| wmt_drv／wmt_detect 錯誤路徑修正、0015 CONN 電源域休眠處理 | Wi-Fi | 已實作，未驗證 | [docs/11](../11-已知問題修正-2026-12-01.md) 第 1、2 節 |
| WMT 開機逾時（3 行 err）、`wmt_dev_rx_timeout`、STP-PSM `RB_GET fail`、WMT wakelock 計數、WMT／STP `[W]` 訊息 | Wi-Fi | 既有訊息，判斷無害或記錄；7.3 是否也有 STP-PSM 未確認 | [docs/15](../15-dmesg清查-2026-12-01.md)、[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md)、[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |
| mt76 是否支援 MT6785／韌體相容性 | Wi-Fi | 延後評估 | [docs/06](../06-Linux7.1移植與Wi-Fi-2026-12-01.md)、[docs/16](../16-交接-2026-12-02.md) |
| 關機時 NetworkManager `nm_dispatcher` 啟動失敗、MAC 還原 EFAULT | Wi-Fi／網路 | 只在關機時出現，原因未確認 | [docs/29](../29-Linux7.4上機測試-2026-12-07.md) |
| 藍牙 `set_wake_allowed_complete() … Invalid Parameters`／`Bad flag given` | 藍牙 | docs/15 記為未解決，後續文件未再提及（未確認現況） | [docs/10](../10-藍牙-2026-12-01.md)、[docs/15](../15-dmesg清查-2026-12-01.md) |
| 藍牙 STP 分段、長時間共存壓力 | 藍牙 | BLE、基本共存已測，長時間壓力未記錄 | [docs/10](../10-藍牙-2026-12-01.md) |
| 藍牙 HFP | 不支援（NS-10） | SCO 走 BTCVSD，使用者決定不做 | [docs/19](../19-音效UCM-2026-12-03.md)、[docs/24](../24-周邊收尾-2026-12-05.md) |
| 耳機線控按鍵 | 音效 | 0210 已實作，未在場驗證（使用者決定不測） | [docs/24](../24-周邊收尾-2026-12-05.md) 第三節 |
| 拔耳機後麥克風不回內建 | 音效 | 使用者決定不測 | [docs/19](../19-音效UCM-2026-12-03.md)、[docs/24](../24-周邊收尾-2026-12-05.md) |
| 喇叭保護、I2S0 回授未使用 | 音效 | 以限增益代替保護 | [docs/17](../17-參考原廠補齊硬體-2026-12-02.md)、[docs/19](../19-音效UCM-2026-12-03.md) |
| PulseAudio 登出中止修正 | 音效 | `temp/pulseaudio` r99 已裝，實際登出／關機未驗證 | [docs/24](../24-周邊收尾-2026-12-05.md) 第十節 |
| 本機 seat session 下的音效實際使用 | 音效 | docs/19 記為待測（docs/29 在場有用 PulseAudio 播放，是否在 seat session 未明寫） | [docs/19](../19-音效UCM-2026-12-03.md) 第五節 |
| 光感絕對值未校正、TSL2591 中斷腳未知 | 感測器（SENS-07） | 校正使用者決定不做；中斷腳未確認 | [docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) |
| 磁力計約 260 µT 固定偏移、無自動校正；iio-sensor-proxy No compass | 感測器（SENS-01、09） | 機內磁鐵；iio-sensor-proxy 只支援 HID 指南針 | [docs/13](../13-硬體盤點-2026-12-01.md)、[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |
| AK09916 是否也沒有 fuse ROM | 感測器（SENS-08） | 未確認 | [docs/24](../24-周邊收尾-2026-12-05.md) |
| I2C 2 的 0x38 晶片 | 感測器（SENS-10） | 讀取無回應，未識別（可能是 tmd2750 替代料位置） | [docs/24](../24-周邊收尾-2026-12-05.md) 第六節 |
| Xfce 自動旋轉沒有鎖定開關 | 使用者空間（UI-14） | 未實作 | [docs/26](../26-Z01R修正比對-2026-12-06.md) |
| Xfce 熄屏時背光是否關閉 | 使用者空間（UI-13） | 文件無明確結論 | [docs/20](../20-開機黑屏-2026-12-03.md) 第十節 |
| `console-unblank-watch` 自寫輪詢 | 使用者空間（UI-08） | 待 buffybox 上游支援 unblank 重畫 | [docs/12](../12-自寫機制清查-2026-12-01.md) |
| onboard 修正的重現方式 | 使用者空間（UI-15） | 沒有用舊版對照確認 | [docs/24](../24-周邊收尾-2026-12-05.md) 第九節 |
| `/boot` fsck 欄位 | 使用者空間（UI-10）／建置 | 需改 pmbootstrap | [docs/12](../12-自寫機制清查-2026-12-01.md) |
| Waydroid | 可用，不在發布映像（NS-12） | kernel 7.4_rc5-r7 修正 Rust binder 後實機驗證；r7 未發布 | [docs/32](../32-Plasma-Mobile與Waydroid-2026-12-12.md) |
| 7.3 套件未同步 0220／0221／0222 | 建置／kernel | 只在 7.3 kernel 樹，7.3 不再是主線開發目標 | [docs/29](../29-Linux7.4上機測試-2026-12-07.md) |
| `mode-recovery` 未加入 reboot-mode | 開機 | 刻意不做，待確認 | [docs/04](../04-從Linux重開進fastboot調查-2026-11-30.md) |
| reboot-mode 改用 nvmem 的方案 | 開機 | 未確認的未來選項 | [docs/27](../27-Linux7.4遷移評估-2026-12-06.md) |
| LK 不支援 `fastboot boot` | 開機 | bootloader 限制，以備份因應 | [docs/04](../04-從Linux重開進fastboot調查-2026-11-30.md)、[docs/15](../15-dmesg清查-2026-12-01.md) |
| LK 每次都傳 `androidboot.bootreason=lk_crash` | 開機 | LK 行為，不可靠 | [docs/13](../13-硬體盤點-2026-12-01.md)、[docs/25](../25-關機充電調查-2026-12-06.md) |
| EL2 timer PPI 12（`VHE-capable CPU without EL2 virtual timer interrupt`） | 開機 | 試過退回；是否單獨可行未確認（原廠也沒有） | [docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md)、[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |
| mtk-socinfo 沒有 MT6785 資料 | 開機 | 只消除錯誤訊息，`/sys/devices/soc0` 仍不存在；需 G90T efuse 識別值 | [docs/15](../15-dmesg清查-2026-12-01.md)、[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) |
| UFS inline crypto | 儲存 | kernel r4（0224）起不宣告，錯誤訊息已消失；要真的啟用需改用原廠 SMC 0x82000270 並驗證加解密，未做（[USB-STORAGE.md](USB-STORAGE.md) STOR-03） | [docs/15](../15-dmesg清查-2026-12-01.md)、[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |
| 序列轉接器 | USB | 未測 | [docs/03](../03-WiFi與OTG最小整合-2026-11-30.md) |
| 開機約 4 小時後 SSH 連不進去、停在 fastboot | 開機／穩定度 | docs/11 未解決；docs/18 之後查出閒置重置根因（看門狗 bark 中斷），是否同一問題文件未明寫（未確認） | [docs/11](../11-已知問題修正-2026-12-01.md)、[docs/18](../18-Linux7.3-rebase-2026-12-03.md) |
| journal 累積 729 MB | 使用者空間／系統 | docs/11 記為尚未清理；pmOS 上限 1 GB 不需改（docs/14）；後續清理結果未記載 | [docs/11](../11-已知問題修正-2026-12-01.md)、[docs/14](../14-已知問題第二輪-2026-12-01.md) |
| USB 網路 172.16.42.1 主機金鑰不同 | 建置環境／連線 | 未查 | [docs/17](../17-參考原廠補齊硬體-2026-12-02.md) |
| 上游郵件列表搜尋可能漏掉 | 全部 | lore 回 403；主旨用字不同的系列可能漏掉 | [docs/08](../08-電池電量-2026-12-01.md)、[docs/12](../12-自寫機制清查-2026-12-01.md) |
| 回饋上游（所有提交都未推送） | 全部 | 對外動作需使用者同意：mt6785-mainline MR !2（Wi-Fi／藍牙／WMT）、Linux（auxadc、0011／0016、0009／0012、accdet、TFA9874、AFE、mtk_wdt、mtk_iommu、ti-lmu 固定 id、rtc reboot-mode）、pmaports（buffyboard unit、buffybox 子套件）、buffybox（kill、熄屏觸控、unblank 重畫） | [docs/12](../12-自寫機制清查-2026-12-01.md)、[docs/16](../16-交接-2026-12-02.md) |

## 接手提示

- 「使用者決定不做」的項目不要主動開工；若要重新評估，先向使用者確認範圍（docs/17、docs/24 的決定）。
- 要做硬體相關的新功能前，依 AGENTS.md 先查 Linux 上游、mt6785-mainline、pmOS；原廠 kernel 只當硬體行為參考。
- 涉及數據機電源（vmodem）、cluster-off、deep 休眠的實驗都可能讓手機開機重置或卡死，需使用者在場、先備份 boot 分割區，並準備好 fastboot 救援。
- 影片硬解已在 v0.1.2 發布；`temp/mesa`、`temp/libva-v4l2_request` 是 fork，Alpine 更新 Mesa 時要重新套修正重編（見 RELEASE.md「修補過的官方套件」）。
- 上表「後續文件未再提及（未確認現況）」的項目，接手時先在實機重查一次 dmesg／行為，再決定要不要處理。
