# 電池、充電、溫控與省電

[回移植文件索引](README.md)

本頁涵蓋電量計（BAT）、充電（CHG）、溫度與溫控（THERM）、電源管理與省電（PM）。
目前版本：kernel `linux-postmarketos-mediatek-mt6785` 7.4_rc5-r3、`device-xiaomi-begonia` 7-r25。

補丁編號注意：kernel 7.1 系列的補丁編號在 7.1-r21 重排過（0008 改為 backport 上游
`3032c3811a8b`，原本自有部分縮成新的 0009），所以 docs/08～11 寫的 0009 以後編號與後來的不一定相同。
7.3 系列從 0176 起接續編號；`pmaports-patches/linux-7.3/00NN` 是 pmaports 匯出檔的另一套流水號，
與 kernel 補丁編號無關。以下提到編號時都註明是哪個系列。

## 現況一覽

| 功能 | 狀態 | 相關補丁／套件 | 最後驗證 |
| --- | --- | --- | --- |
| 電量百分比、電壓、電流（`fuel-gauge`） | ✅ 可用 | 上游 `3032c3811a8b`（AUXADC scale）、自有 PTIM 修正、`generic-adc-battery`＋`adc-battery-helper`（7.1 系列 0009／0010／0012） | 7.4_rc5-r0 回歸：91%、Charging |
| 充滿顯示 100% | ✅ 可用 | 7.1 系列 0012 | 7.4_rc5-r8、r9：Full、100% |
| 充電電流跟隨充電器（AICR／ICHG） | ✅ 可用 | 7.1 系列 0011、0016 | 7.1-r9；7.3.7-r8 量到 1.61 A |
| 接電腦 USB（SDP）回 500 mA | ✅ 可用（低電量大電流仍未測） | 7.1 系列 0011 | 7.4_rc5-r8、r9 |
| 9 V PD 快充 | ✅ 可用（最高 2.35 A；未發布） | 7.4 系列 0241、0242 | 7.4_rc5-r9：3/3 協商到 9 V 2 A |
| SMB1351 副充電晶片 | ❌ 不支援（只開 I2C8） | 7.3 系列 0214 | 7.3.7-r19 `i2cdetect` 0x1d 有回應 |
| 電池溫度 | ✅ 可用 | 7.3 系列 0179 | 7.3.7-r6 39.8 °C |
| 電池溫度分段降流與停充 | ✅ 可用（未發布） | 7.3 系列 0180、0181；7.4 系列 0239～0241 | 7.4_rc5-r9 兩側跨門檻與恢復 |
| 晶片溫度 LVTS（8 區）與降頻 | ✅ 可用 | 7.1 系列 0024、0026、0139 | 7.3.7-r5 負載實測 |
| 電池溫度 45 °C 降頻 | ✅ 可用 | 7.3 系列 0182 | 7.3.7-r8 負載實測 |
| AP／PA／背光 NTC、充電晶片、CONNSYS、PMIC 溫度區 | ✅ 可用（共 19 區） | 7.3 系列 0203～0207、0211～0213 | 7.4_rc5-r0 回歸：19 區 |
| 機身（握持）溫度溫控 | ❌ 沒有感測器接線 | — | — |
| regulator 30 秒清理不造成重置 | ✅ 可用 | 7.1 系列 0003、0040、0041、0047、0050、0055 | 7.1-r42 23 輪；7.4_rc5-r0 10 輪重開 |
| 數據機電源 vmodem 關閉 | ❌ 仍常開（耗電未量） | 7.1 系列 0003 | — |
| 未使用的電源域開機後關閉（genpd sync_state） | ✅ 可用 | 7.1 系列 0021、0031；7.3 系列 0184；device 7-r16 拿掉 `fw_devlink.sync_state=timeout` | 7.3.7-r16 |
| cpuidle（PSCI cpu-off） | ✅ 可用 | 7.3 系列 0199 | 7.3.7-r16 |
| cpuidle cluster-off | 🚫 不做（開啟會重開循環） | 7.3 系列 0199（DT 內 disabled） | 2026-12-06 |
| s2idle | ✅ 可用（約 1.2 秒被 Wi-Fi 喚醒） | device 7-r9 `mem_sleep_default=s2idle` | 7.4_rc5-r0 3/3 |
| deep（suspend-to-RAM） | 🚫 不做（主線沒有 SPM／SSPM） | — | — |
| 熄屏省電（MM 電源域關閉、周邊 runtime PM、Wi-Fi 省電） | ✅ 可用 | 7.3 系列 0184、0187、0192、0197、0198；device 7-r16 | 7.3.7-r16 |
| 藍牙喚醒系統 | ✅ 可用 | 7.3 系列 0191 | 7.3.7-r16 到場 |

## 硬體與驅動

- **PMIC MT6359**（經 pwrap）：buck／LDO、AUXADC（`mt6359-auxadc`，含 `bat_adc`、`batt_temp`（BATON NTC）、
  PTIM 電壓 IMP3、電流 FGADC_R_CON0、ACCDET 通道）、RTC、音效 codec、accdet。沒有主線電量計驅動。
- **充電／Type-C 晶片 MT6360**（i2c，dmesg 中 `i2c-4`）：`mt6360_charger`（`mt6360-chg`）、`tcpci_mt6360`
  （`tcpm-source-psy`）、`mt6360-adc`（`CONFIG_MEDIATEK_MT6360_ADC`，`ts`、`temp_jc` 通道）、regulator
  （BUCK1 在我們 DT 叫 `vapu`，原廠叫 `VMDLA`）。
- **第二顆充電 IC Qualcomm SMB1351**：I2C8、位址 0x1d（Linux 編號 `i2c-5`，GPIO154／155），原廠
  `qcom,smb1351-charger`，驅動在原廠 `drivers/power/supply/mediatek/charger_begonia/`。主線沒有驅動。
- **電池**：Li-poly 4500 mAh，三家供應商（依 bat_id）25 °C OCV 曲線相差 ≤10 mV，共用一張；
  NTC 10k 接在 MT6359 BATON（24 kΩ 上拉到 2.8 V），**不在** MT6360 的 TS 腳。感測電阻假設 5 mΩ（原廠 `r-fg-value = 5`）。
- **電量計**：主線 `generic-adc-battery`（`/sys/class/power_supply/fuel-gauge`）接主線 `adc-battery-helper`
  （Hans de Goede，ug3105／intel_dc_ti 使用），DT 節點 `simple-battery`＋`adc-battery`。
- **溫度**：SoC LVTS（mt6785-mainline 已有驅動資料，自補 DT 與修正）；MT6785 AUXADC（相容 `mt6765`）上的
  AP／PA／背光 NTC（100 kΩ `ncp03wf104`、390 kΩ 上拉到 1.8 V）；MT6360 TEMP_JC；WMT 回報的 CONNSYS 溫度；
  MT6359 PMIC 晶片與 vcore／vproc／vgpu buck 溫度。共 19 個 thermal zone。
- **電源域**：`mtk-power-controller`（mt6785-mainline `pmdomain: mediatek: Add support for MT6785`）。
- **休眠**：原廠 suspend 靠 SPM 韌體（分割區 `spmfw`）＋SSPM（`sspm_1/2`），LK 已載入，DT reserved-memory
  有 `SPM-reserved`、`SSPM-reserved`；主線沒有核心端支援。原廠 ATF 提供 PSCI 1.1 CPU_SUSPEND（原始 StateID 格式，不支援 OSI）。

## 問題與解法

### BAT-01 沒有電池電量（缺 battery 類型 power supply）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 只有 `mt6360-chg` 與 `tcpm-source-psy`，沒有 battery 類型 power supply：沒有電量百分比、電壓、電流、充放電狀態。 |
| 根因 | 主線 `drivers/power/supply` 沒有 MT6359 電量計驅動。 |
| 解法 | 「上游框架最小版」：主線 `generic-adc-battery` 讀 MT6359 AUXADC 的電壓與 PTIM 電流，接主線 `adc-battery-helper` 由 OCV 推估電量。7.1-r5 新增 0008（AUXADC 修正，見 BAT-02／03）、0009（`generic-adc-battery` 同時有 `voltage` 與 `current` 通道時改用 helper，提供 `capacity`、`voltage_ocv`、依電流方向的 `status`；只有電壓通道的舊用法（樹內唯一使用者 imx6ull-uti260b）不變）、0010（begonia DT `simple-battery` 與 `adc-battery` 節點，`power-supplies` 指向 MT6360）。config `CONFIG_GENERIC_ADC_BATTERY=m`（自動選 `ADC_BATTERY_HELPER`）。 |
| 補丁／套件 | kernel 7.1-r5 0008～0010（匯出 `pmaports-patches/linux-7.1/0004-*`）；7.4 樹提交 `09d8653ec0`（generic-adc-battery helper）、`c729a0dd2b`（DT）。7.4 rebase 時 `generic-adc-battery.c` 改用 `devm_kzalloc_obj()`（docs/27）。 |
| 上游查證 | Linux mainline／linux-next `drivers/power/supply`（無 MT6359 電量計）；mt6785-mainline `battery-downstream` 分支（Dinolek，2025-08，基於 6.16）；docs/12 確認上游沒有相同的 0009。**不採用** downstream 電量計：該分支 19 個 commit、約 2.7 萬行 `mtk_battery*`／`mt6359-gauge`，還 revert 核心 `irq_to_desc` export；使用者選上游框架最小版，只從該分支取資料（OCV 表 `battery0_profile_t1`、0% 3.40 V、5 mΩ、電流換算式）。 |
| 驗證 | 7.1-r5：`fuel-gauge` 出現 Li-poly、4500 mAh、`capacity`、`voltage_now`、`voltage_ocv`、`current_now`、`status`；待機 92%、OCV 4.281 V。7.4_rc5-r0 回歸 91%、Charging。 |
| 狀態 | 已解決（0009 可提給 linux-pm，需同時改 `adc-battery.yaml`；對外送出需使用者同意） |
| 原始紀錄 | [docs/08](../08-電池電量-2026-12-01.md)；[docs/12](../12-自寫機制清查-2026-12-01.md)；[docs/27](../27-Linux7.4遷移評估-2026-12-06.md) |

### BAT-02 MT6359 AUXADC scale 錯誤

| 項目 | 內容 |
| --- | --- |
| 症狀 | `bat_adc` raw 22266 × scale 6300 不是 mV（實際約 4281 mV）。 |
| 根因 | 主線 `mt6359-auxadc` scale 少除 2^位元數；樹內沒有 DT 用這些通道，所以沒人發現（截至 2026-12-01 linux-next 仍錯）。 |
| 解法 | 7.1-r5 自寫 0008：scale = VREF × 分壓比 ÷ 2^realbits。7.1-r21 起改 backport 上游 iio.git testing `3032c3811a8b`「iio: adc: mt6359-auxadc: fix scale calculation」（標 stable，內容與我們的逐字相同）。 |
| 補丁／套件 | 7.1-r21 起的 0008（上游 backport）；7.4 樹 `c511f1915a`。 |
| 上游查證 | linux-next `drivers/iio/adc/mt6359-auxadc.c`；jic23/iio.git `testing`（lore 被 403 擋，改用 ratatoskr.run 查到）。 |
| 驗證 | `bat_adc` 與 `batt_v` 換算一致（約 4.26 V）；r21 改上游版後實機正常。 |
| 狀態 | 已解決（已改用上游） |
| 原始紀錄 | [docs/08](../08-電池電量-2026-12-01.md)；[docs/12](../12-自寫機制清查-2026-12-01.md) |

### BAT-03 PTIM 電池電壓旗標位元與電流換算

| 項目 | 內容 |
| --- | --- |
| 症狀 | PTIM 電壓（IMP3）與 `bat_adc` 不一致；電流（FGADC_R_CON0）無法換算。 |
| 根因 | IMP3 的 bit 15 是旗標不是資料；電流是有號 16 位元，scale 要依感測電阻換算。 |
| 解法 | 電壓遮成 15 位元；電流改有號 16 位元、scale 0.610352 mA（原廠 `mt6359-gauge.c`：raw × 61.0352 µV ÷ R_sense，R_sense 取 5 mΩ）。上游 `3032c3811a8b` 不含這部分，7.1-r21 起留在自有小補丁（新 0009）。 |
| 補丁／套件 | 7.1 系列新 0009；7.4 樹 `1920f4a3c0`「iio: adc: mt6359-auxadc: fix MT6359 battery impedance readings」。 |
| 上游查證 | iio.git testing（無此修正）；原廠 `mt6359-gauge.c` 換算式。 |
| 驗證 | `batt_v` 與 `bat_adc` 一致；8 核滿載電流 −1.19～−1.28 A，方向正確。 |
| 狀態 | 已解決（自有補丁，列為可回饋 Linux）。5 mΩ 感測電阻是原廠預設值，板上實際值未實測確認。 |
| 原始紀錄 | [docs/08](../08-電池電量-2026-12-01.md)；[docs/12](../12-自寫機制清查-2026-12-01.md) |

### BAT-04 電池 DT 參數與內阻初值

| 項目 | 內容 |
| --- | --- |
| 症狀 | helper 需要 OCV 表、容量、內阻、充電電壓；且 `adc-battery-helper` 只接受目前平均值 2/3～4/3 之間的新內阻量測，初值錯會永遠收斂不了。 |
| 根因 | 板級資料；helper 的離群值過濾設計。 |
| 解法 | 7.1 系列 0010：`simple-battery` 4500 mAh、25 °C OCV 表（三家電池共用）、0% 取 3.40 V（可用約 4386 mAh）、內阻 220 mΩ、充電電壓 4.35 V（= MT6360 目前 `constant_charge_voltage`；helper 以 OCV > 4.312 V 判定充滿）。內阻由實測得出：8 核滿載電流 −13 → −1433 mA、電壓 4276 → 3966 mV，得 218 mΩ（含 PCB 與接點），取 220 mΩ。 |
| 補丁／套件 | 7.1 系列 0010；7.4 樹 `c729a0dd2b`。 |
| 上游查證 | Dinolek `battery-downstream` 分支 DT（資料來源）。 |
| 驗證 | helper 線上校正：226／170／188 mΩ 被採用，593 mΩ 被丟棄。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/08](../08-電池電量-2026-12-01.md)；[docs/35](../35-發布前修正詳述-2026-12-18.md) 第 8 項 |
| 後續 | kernel 7.4_rc5-r11（0245）：線上學習的內阻在幾小時內由 220 漂到約 65 mΩ，9 V 快充時 12 分鐘 59% → 88%；改為以設計內阻 220 mΩ 的 2/3～4/3 過濾讀值、平均不低於設計值。r11 反算 226～229 mΩ。長時間放電未測（未發布）。 |

### BAT-05 充滿後一直顯示 92%、Not charging

| 項目 | 內容 |
| --- | --- |
| 症狀 | 充電器在 4.35 V、截止電流後回報 `Full`，但 `fuel-gauge` 顯示 92%、`Not charging`。 |
| 根因 | 電池靜置 OCV 約 4.28 V，`adc-battery-helper` 要 OCV > 4.312 V 才算滿。 |
| 解法 | 7.1-r6 0012：`adc-battery-helper` 沒有 charged GPIO 時，先看供電端（充電器）是否回報 `Full`，再退回 OCV 判斷。（原廠小米用 pseudo-100，把 92～98% 顯示成 100%。） |
| 補丁／套件 | 7.1 系列 0012；7.4 樹 `3430e4b8a3`。 |
| 上游查證 | 上游無相同補丁（docs/12）；原廠 pseudo-100 做法只作參考。 |
| 驗證 | 待測步驟「充到 Full 應顯示 100%」文件中**沒有結果**。 |
| 狀態 | 部分解決（已實作，未驗證） |
| 原始紀錄 | [docs/09](../09-充電電流-2026-12-01.md)；[docs/12](../12-自寫機制清查-2026-12-01.md) |

### BAT-06 大電流或剛插拔充電器時電量短暫偏差

| 項目 | 內容 |
| --- | --- |
| 症狀 | 8 核滿載 60 秒，電量暫時掉到 84%（實際只用掉約 0.5%），停止負載後回到 88%。 |
| 根因 | 沒有庫侖計，電量由 OCV 推估；大電流時極化讓 OCV 推估偏低。helper 用 8 筆移動平均平滑。也沒有溫度補償（只用 25 °C 曲線）。 |
| 解法 | 無（已知限制）。 |
| 補丁／套件 | — |
| 上游查證 | — |
| 驗證 | 7.1-r5 實測如上。 |
| 狀態 | 未解決（已知限制） |
| 原始紀錄 | [docs/08](../08-電池電量-2026-12-01.md) |

### BAT-07 電池溫度（batt_temp 未接）

| 項目 | 內容 |
| --- | --- |
| 症狀 | `power_supply` 沒有 `temp`；`batt_temp` 通道只是 NTC 電壓。充電不會依電池溫度降流或停止。 |
| 根因 | MT6359 AUXADC 有 `batt_temp`、MT6360 ADC 有 `ts`／`temp_jc`，但都沒接到 power supply。 |
| 解法 | kernel 7.3.7-r6 補丁 0179：MT6359 BATON 的 NTC 電壓以上游 `generic-adc-thermal`（`thermal-generic-adc`）換算；對照表由原廠 10k NTC 表與 24 kΩ／2.8 V 上拉算出（原廠 `volttotemp()`：R = 24k × V ÷ (2.8 V − V)）；接到 `adc-battery` 的 `temperature` 通道；新增 `battery-thermal` zone（hot 50 °C、critical 60 °C 關機）。`CONFIG_GENERIC_ADC_THERMAL` 原本就是 `=m`。 |
| 補丁／套件 | 7.3 系列 0179（`pmaports-patches/linux-7.3/0007`）；7.4 樹 `dc9f682d9c`。 |
| 上游查證 | Linux 7.3 `thermal-generic-adc`、`generic-adc-battery`；原廠 `begonia-r-oss` `mtk_battery_table.h`、`mtk_battery.c` `volttotemp()`。 |
| 驗證 | 開機後 `fuel-gauge` temp 39.8 °C、`battery-thermal` 39.9 °C（CPU 48.5 °C），原廠公式對 raw 值算出相同。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/08](../08-電池電量-2026-12-01.md)；[docs/14](../14-已知問題第二輪-2026-12-01.md) |

### CHG-01 輸入上限（AICR）與充電電流（ICHG）停在 500 mA

| 項目 | 內容 |
| --- | --- |
| 症狀 | `tcpm-source-psy` `current_max` 2000000（PD 5 V 2 A），但 `mt6360-chg` `input_current_limit` 與 `constant_charge_current` 都是 500000，BC1.2 判為 SDP。 |
| 根因 | 主線 `mt6360_charger` 只有可寫 sysfs，沒有依充電器類型或 PD 調整的邏輯；數值是 LK 留下的。 |
| 解法 | kernel 7.1-r6 0011：AICR = max(BC1.2 上限（DCP／CDP 1.5 A，其他 500 mA）, tcpm `CURRENT_MAX`)，上限 3.25 A；拔除回 500 mA；tcpm 變化、BC1.2 變化、拔插、probe 時重算；probe 時套用 monitored-battery 的 ICHG、CV、截止電流。DT：`constant-charge-current-max-microamp` 1.8 A、`charge-term-current-microamp` 200 mA，充電器節點加 `monitored-battery`。**偏離上游**：不用 `power-supplies` supplier 連結，改用 `power_supply_reg_notifier` 監聽同一顆 MT6360 的 tcpc（以 compatible 找兄弟節點），因為 tcpc 的 `vbus-supply` 就是充電器的 OTG 升壓；若充電器等 tcpm 而 defer，`tcpci_mt6360` 用 `devm_regulator_get_optional` 拿不到就略過，OTG 供電會悄悄失效（循環依賴）。偏離點寫在 commit message。dt-schema 警告由 7.1-r8 0016（`mt6360_charger.yaml` 補 `monitored-battery`）處理。 |
| 補丁／套件 | 7.1 系列 0011、0016；7.4 樹 `4c27578a56`、`67dd12fe5b`。 |
| 上游查證 | 主線 `bq24190`／`bq25890`／`bq257xx`（在 `external_power_changed` 讀供電端 `CURRENT_MAX`，同策略）；simple-battery `constant-charge-*`、`charge-term-current-microamp`（同 bq256xx）；原廠小米 begonia-q-oss（`mt6360.dtsi` ICHG 2 A、CV 4.35 V、IEOC 200 mA；`mt6785.dts` 5 V 1.8 A、PD 3 A、CV 4.39 V）。docs/12：若送上游應考慮改走 supplier 連結並解決 probe 順序。 |
| 驗證 | 7.1-r9：`constant_charge_current` 1800000、`constant_charge_voltage` 4350000、`input_current_limit` 2000000。OTG 回歸（7.1-r21）：typec host／sink，hub、隨身碟、讀卡機、RTL8153 都正常。7.3.7-r8 基準：開始 1.61 A、數秒內 4.33 V 進定電壓段、1.6 → 1.0 A 遞減（`local/logs/charge-pd-baseline-r8-20261204.txt`）。 |
| 狀態 | 已解決（SDP 與低電量大電流未測，見 CHG-04） |
| 原始紀錄 | [docs/09](../09-充電電流-2026-12-01.md)；[docs/11](../11-已知問題修正-2026-12-01.md)；[docs/12](../12-自寫機制清查-2026-12-01.md)；[docs/35](../35-發布前修正詳述-2026-12-18.md) 第 9 項 |
| 後續 | 資料線不接 MT6360，BC1.2 一律 SDPNSTD，一般 5 V 充電器只有 500 mA；kernel 7.4_rc5-r12（0247～0250）改由 USB 控制器以 PHY 檢查 D+／D- 短路辨識 DCP，上限 1.5 A；電腦不誤判（未發布）。r9 的 0242：有 PD 協商時只用協商電流。 |

### CHG-02 7.1-r8：ICHG 沒套用（battery_info 為 NULL）

| 項目 | 內容 |
| --- | --- |
| 症狀 | r8 裝機後 AICR 2 A 正確，ICHG 仍是 500 mA。 |
| 根因 | 電源核心只替 `POWER_SUPPLY_TYPE_BATTERY` 自動填 `psy->battery_info`，充電器拿到 NULL，0011 直接略過。 |
| 解法 | 7.1-r9：0011 改成自行呼叫 `power_supply_get_battery_info()`（同主線 bq256xx）。 |
| 補丁／套件 | 7.1 系列 0011（r9 版） |
| 上游查證 | 主線 bq256xx。 |
| 驗證 | r9 ICHG 1800000、CV 4350000、AICR 2000000（當時 93%、已在定電壓段，實際約 0.22 A）。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/09](../09-充電電流-2026-12-01.md)；[docs/11](../11-已知問題修正-2026-12-01.md) |

### CHG-03 電池溫度 0～50 °C 範圍外停充

| 項目 | 內容 |
| --- | --- |
| 症狀 | 不會依電池溫度停充。 |
| 根因 | 上游沒有通用的軟體 JEITA：電源核心只註冊沒有 trip 的 thermal zone；bq24190／bq25890／smb347／max77650 靠晶片自己的熱敏電阻輸入；charger-manager 需要充電 regulator。begonia 的 NTC 在 MT6359，MT6360 硬體 JEITA 看不到；原廠是軟體做（原始碼不含 mtk_charger）。 |
| 解法 | 使用者同意自寫。kernel 7.3.7-r7 補丁 0180：`mt6360_charger` 加選用的 `battery-temp` IIO 通道，依 monitored-battery 標準屬性 `alert-celsius` 每 10 秒判斷，範圍外清 CHG_EN（CHG_CTRL2 bit0，同 rt9467 的 F_CHG_EN），回到範圍內 3 °C 才重開；回報 health Overheat／Cold、status Not charging；binding 一併更新。0181：begonia `alert-celsius = <0 50>`（MediaTek 預設範圍，原廠實際值未取得）。 |
| 補丁／套件 | 7.3 系列 0180、0181（`pmaports-patches/linux-7.3/0008`）；7.4 樹 `63bdf45bdf`。 |
| 上游查證 | power supply core、bq24190／bq25890／smb347／max77650、charger-manager、rt9467、simple-battery `alert-celsius`。 |
| 驗證 | 正常時 health Good、CHG_CTRL2 0x1b；暫改已安裝 dtb 為 `<0 35>`（電池 39 °C）開機即停充：Overheat、CTRL2 0x1a、電流 +209 mA → −14 mA；還原後恢復充電。**未測**：運行中跨門檻、遲滯恢復、低溫側。 |
| 後續 | 7.4_rc5-r9 加上分段降流、降壓，門檻改用原廠值（原廠原始碼其實有，在 `charger_begonia/`）；跨門檻、恢復、低溫側都已實測，見 [docs/34](../34-分段溫度保護與9V快充-2026-12-16.md) |
| 狀態 | 已解決（r9 未發布） |
| 原始紀錄 | [docs/14](../14-已知問題第二輪-2026-12-01.md) |

### CHG-04 充電待測項目（SDP、低電量大電流、Full 顯示 100%）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 待測：低電量（<90%）時 `fuel-gauge/current_now` 應 > +0.5 A；改插電腦 USB（SDP）AICR 應回 500000；充到 Full 應顯示 100%。 |
| 根因 | 需要使用者在場與特定電量。 |
| 解法 | — |
| 補丁／套件 | 7.1 系列 0011、0012 |
| 上游查證 | — |
| 驗證 | 文件中只有 7.1-r9（93%）與 7.3.7-r8（77%）的量測；SDP 回歸與 100% 顯示沒有紀錄。 |
| 後續 | 7.4_rc5-r8、r9：SDP 為 500 mA、充滿為 Full／100%，兩項通過。低電量大電流待測。見 [docs/34](../34-分段溫度保護與9V快充-2026-12-16.md) |
| 狀態 | 部分解決（剩低電量大電流） |
| 原始紀錄 | [docs/09](../09-充電電流-2026-12-01.md)；[docs/13](../13-硬體盤點-2026-12-01.md)；[docs/16](../16-交接-2026-12-02.md) |

### CHG-05 9 V PD（18 W）快充未做

| 項目 | 內容 |
| --- | --- |
| 症狀 | 充電頭提供 5 V 3 A／9 V 3 A／12 V 2.5 A／15 V 2 A／20 V 1.5 A／PPS，手機只宣告 5 V 2 A（sink-pdos `0x220190c8`），協商到 5 V 2 A。 |
| 根因 | DT 的 sink-pdos 只有 5 V 2 A；但真正瓶頸是 ICHG 1.8 A。原廠另用 SMB1351 並聯（見 CHG-06）。 |
| 解法 | 未實作。評估：只把 sink-pdos 加 9 V 不會變快（5 V 2 A 已足夠供應 ICHG 1.8 A）；要更快需提高 ICHG（原廠 2 A）並研究 SMB1351 並聯。9 V 的好處只有輸入電流小、線損與發熱低。MT6360 已設 VINOVP 14.5 V。 |
| 補丁／套件 | — |
| 上游查證 | 原廠 DT。 |
| 驗證 | 7.3.7-r8（77%）3 分鐘紀錄見 CHG-01；電池 37.6～38.1 °C、health Good。 |
| 後續 | 7.4_rc5-r9：sink-pdos 加 9 V 2 A，同時 ICHG 提高到 2.5 A（原廠單用 MT6360 的值），輸入不超過 PD 協商電流；9 V 協商、拔插、滿載供電已實測。見 [docs/34](../34-分段溫度保護與9V快充-2026-12-16.md) |
| 狀態 | 已實作並實測（9 V 2 A 協商、拔插、滿載供電、56% 起充最高 2.35 A；未發布） |
| 原始紀錄 | [docs/09](../09-充電電流-2026-12-01.md)；[docs/16](../16-交接-2026-12-02.md)；[docs/35](../35-發布前修正詳述-2026-12-18.md) 第 6 項 |

### CHG-06 第二顆充電晶片 SMB1351 不支援

| 項目 | 內容 |
| --- | --- |
| 症狀 | 並聯快充晶片不運作。 |
| 根因 | 上游沒有 SMB1351 驅動：`smb347` 只支援 SMB345／347／358；`qcom_smbb` 是 PMIC 內建充電器。原廠驅動在 `charger_begonia/`。 |
| 解法 | kernel 7.3.7-r19 補丁 0214 只開 I2C8（GPIO154／155，bootloader 已設為 mode 1 SDA8／SCL8）。要用就得新寫驅動，屬「最後選擇」，等確定需要並聯快充再做。沒有它時充電仍完全由 MT6360 負責。 |
| 補丁／套件 | 7.3 系列 0214；7.4 樹 `c8ad6d7bcf`。 |
| 上游查證 | 上游 `smb347`、`qcom_smbb`；原廠 `charger_begonia`。 |
| 驗證 | r19：`i2cdetect -r` 在 `i2c-5` 0x1d 有回應；單位元組讀多數暫存器失敗，0x3a／0x3b 讀到 0xff，暫存器存取方式待查。 |
| 狀態 | 不支援（只開匯流排，驅動未做） |
| 原始紀錄 | [docs/24](../24-周邊收尾-2026-12-05.md)；[docs/13](../13-硬體盤點-2026-12-01.md)；[docs/09](../09-充電電流-2026-12-01.md) |

### THERM-01 LVTS 溫度感測

| 項目 | 內容 |
| --- | --- |
| 症狀 | 原本沒有溫度感測；r19 zone 建立但讀值 `-ENODATA`；r20 讀值時 oops，之後讀溫度的行程卡在 D 狀態。 |
| 根因 | mt6785-mainline 已有 LVTS 的 MT6785 資料、binding 標頭、infracfg 重置，但沒有 DT 節點。r19：MT6785 資料缺 rebase 後新增的 conn／init 命令表。r20：缺 `.ops`，`lvts_get_temp` 換算時 NULL 解參考，oops 時持有 zone 鎖。 |
| 解法 | 7.1 系列 0024（DT 節點）＋0026。校正值位置由原廠 `mtk_lvts_tc.c` 反推：黃金溫度 0x1B0、count_r 在 0x1C8／0x1CC 與 0x93C～0x950，三個 nvmem cell 串接後對上驅動偏移（0、4…32），黃金溫度實讀 0x3C（60）。r21 補 `.ops = &lvts_platform_ops_mt7988`、`.num_cal_offsets = LVTS_NUM_CAL_OFFSETS_MT7988`；初始化命令沿用既有 `mt7987_init_cmds`／`default_conn_cmds`。 |
| 補丁／套件 | 7.1 系列 0024、0026；7.4 樹 `a3be646ea0`（efuse、LVTS、溫度區）、`97dc6d5956`（補完 MT6785 資料）。7.4 rebase 時 `mt6785.dtsi` 有連帶衝突，機械式處理（docs/27）。 |
| 上游查證 | mt6785-mainline LVTS（`3f4807a02c`、`611bb5a930`）；原廠 `mtk_lvts_tc.c`（寫入值對照一致）。 |
| 驗證 | 7.1-r21 8 個 zone 開機 43～47 °C，無 oops。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/13](../13-硬體盤點-2026-12-01.md)；[docs/27](../27-Linux7.4遷移評估-2026-12-06.md) |

### THERM-02 LVTS trip 與 cooling device（晶片溫度降頻）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 需要溫控設定。 |
| 根因 | — |
| 解法 | LVTS 8 個區（7.1 系列 0139），trip 85 °C passive／95 °C hot／100 °C critical，step_wise；大核、小核 cpufreq 與 GPU devfreq 綁 cooling device，數值與主線 mt8186／mt8192／mt8195 相同。 |
| 補丁／套件 | 7.1 系列 0139 |
| 上游查證 | 主線 mt8186／mt8192／mt8195 DT。Z01R 的「CPU 溫度門檻 udev 規則」不需要帶入（DT 已有溫度區與降頻，docs/26）。 |
| 驗證 | 7.3.7-r5，XFCE＋RustDesk＋Firefox 5 分鐘：大核 79～90 °C 由降頻壓在 85 °C 上下（1.92～2.05 GHz，cdev 0～4/15）；小核 77～82 °C 未降頻；GPU 72～75 °C（`local/logs/thermal-xfce-20261204.txt`）。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/14](../14-已知問題第二輪-2026-12-01.md)；[docs/26](../26-Z01R修正比對-2026-12-06.md) |

### THERM-03 電池溫度高時不降頻（45 °C passive trip）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 一般使用（Firefox＋RustDesk）電池 10 分鐘內升到 45～48 °C，但 LVTS 要 85 °C 才降頻。 |
| 根因 | trip 只看晶片溫度；沒有機身溫度感測（THERM-07）。 |
| 解法 | kernel 7.3.7-r8 補丁 0182：仿上游 `sc8280xp-lenovo-thinkpad-x13s.dts` 的 skin-temp zone，在 `battery-thermal` 加 45 °C passive trip（遲滯 2 °C，passive polling 1 秒、平常 2 秒），綁全部 CPU 與 GPU，當作機身溫度上限。 |
| 補丁／套件 | 7.3 系列 0182（`pmaports-patches/linux-7.3/0009`）；7.4 樹 `f72d7a4373`。 |
| 上游查證 | `sc8280xp-lenovo-thinkpad-x13s` skin-temp-thermal、`mt6785.dtsi` LVTS cooling-maps、`sc7180-trogdor` charger-thermal。 |
| 驗證 | trip passive 45／hot 50／critical 60；45.5 °C 時 state 1（大核 2.05 → 1.986 GHz）。負載（`local/logs/thermal-battery-throttle-r8-20261204.txt`）：接電 8 分鐘電池 43～44 °C；拔電 10 分鐘在 44～46.2 °C 來回，state 最深 14～16（大核 0.84 GHz），CPU 由 80～90 °C 降到約 65 °C，使用者表示影片不卡；停播 4 分鐘後回到 0。NTC 小幅雜訊讓 state 跳動。boot 備份 `local/backups/boot-7.3.7-r8-20261204.img`。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/14](../14-已知問題第二輪-2026-12-01.md) |

### THERM-04 MT6785 AUXADC 與 AP／PA／背光 NTC 溫度區

| 項目 | 內容 |
| --- | --- |
| 症狀 | 板上 NTC（AP、PA、背光）讀不到溫度，沒有對應 thermal zone。 |
| 根因 | 上游 MT6785 缺 AUXADC binding 與節點；DT 未描述這些 NTC。 |
| 解法 | kernel 7.3.7-r18：0203／0204 MT6785 AUXADC（binding＋節點，相容 `mt6765`）；0207 新增五個 zone：`ap-ntc-thermal`（AUXADC ch0）、`pa-ntc-thermal`（ch1）、`bl-ntc-thermal`（ch2）、`charger-thermal`、`connsys-thermal`。NTC 100 kΩ（`ncp03wf104`）、上拉 390 kΩ／1.8 V。hot trip：NTC 80 °C、CONNSYS 84 °C、充電晶片 110 °C。`CONFIG_SENSORS_NTC_THERMISTOR=m`。 |
| 補丁／套件 | 7.3 系列 0203、0204、0207（`pmaports-patches/linux-7.3/0016`）；7.4 樹 `e4aaacffae`、`5beb7e81fd`、`82629e5765`。 |
| 上游查證 | 上游 mt6765 AUXADC 相容字串；上游 `ncpXXwf104` 表與原廠 NCP15WF104 表相同，直接用上游表。 |
| 驗證 | r18：ap 41.1、pa 38.3、bl 36.3、charger 42、connsys 41 °C。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/24](../24-周邊收尾-2026-12-05.md) |

### THERM-05 MT6360 ADC 與充電晶片溫度（TEMP_JC）換算

| 項目 | 內容 |
| --- | --- |
| 症狀 | 原本沒有 MT6360 ADC；`charger-thermal` 需要正確的 TEMP_JC。 |
| 根因 | config 沒開；上游 `mt6360-adc` TEMP_JC 的 scale／offset 與原廠公式不同。 |
| 解法 | 開 `CONFIG_MEDIATEK_MT6360_ADC`（docs/13）；7.3.7-r18 補丁 0205 改照原廠公式 `(raw×105−8000)/100` °C，zone 用 `generic-adc-thermal`。關機充電的 initramfs 需要 `thermal-generic-adc` 與 `mt6360_adc`，否則 thermal-sensor-charger 會 defer（device 7-r21、7-r25）。 |
| 補丁／套件 | 7.3 系列 0205；7.4 樹 `a34c7e34f6`；device 7-r21、7-r25。 |
| 上游查證 | 主線 `mt6360-adc`；原廠公式。 |
| 驗證 | r18 實測 42 °C；device 7-r25 一般重開 `running`，沒有 deferred 警告。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/13](../13-硬體盤點-2026-12-01.md)；[docs/24](../24-周邊收尾-2026-12-05.md)；[docs/25](../25-關機充電調查-2026-12-06.md) |

### THERM-06 CONNSYS（WMT）溫度與 MT6359 PMIC 溫度

| 項目 | 內容 |
| --- | --- |
| 症狀 | WMT 溫度查詢失敗時仍回傳數值、輪詢訊息洗 log；PMIC 晶片與 vcore／vproc／vgpu buck 溫度讀不到。 |
| 根因 | vendor WMT 失敗路徑回假值；上游沒有 MT6359 PMIC 溫度驅動。 |
| 解法 | 0206：WMT 查詢失敗回錯誤、不回假值，輪詢訊息降為 debug。0211 照郵件列表原文收入 Roman Vivchar 的 mt6323 PMIC thermal 系列 v2（2026-05，`mtk_pmic_thermal.c`，未合併）；0212 在其上加 MT6359（不另寫一支）；0213 新增 `pmic`、`pmic-vcore`、`pmic-vproc`、`pmic-vgpu` 四個 zone，hot trip 105 °C。校正 efuse 已鏡射到 AUXADC_DIG_3_ELR8～12（0x11e8～0x11f0），走 PMIC regmap，不需 nvmem；公式、預設值、係數（chip 1681、buck 1863）照原廠 `mt6785/src/mtk_pmic_efuse.c`。0211 原文缺 `MODULE_IMPORT_NS("IIO_CONSUMER")` 導致 modpost 失敗，需補上。 |
| 補丁／套件 | 7.3 系列 0206（7.3.7-r18）、0211～0213（7.3.7-r19，`pmaports-patches/linux-7.3/0017`）；7.4 樹 `a58f951f0f`、`3890334936`、`bd600ac216`、`99dbe2ab74`。 |
| 上游查證 | 上游（無 PMIC 溫度驅動）；郵件列表 Roman Vivchar mt6323 v2（唯一候選，依賴未合併系列）；原廠 `mtk_pmic_efuse.c`。 |
| 驗證 | efuse 手算 chip 43.5、vcore 44.4、vproc 43.8、vgpu 43.3 °C（對照 LVTS 43～45 °C）；r19 開機 1 分鐘 pmic 48.3、vcore 48.1、vproc 48.1、vgpu 47.6 °C，同時 LVTS cpu-little0 48.7 °C；connsys 41 °C。 |
| 狀態 | 已解決（PMIC 溫度依賴未合併的上游系列） |
| 原始紀錄 | [docs/24](../24-周邊收尾-2026-12-05.md) |

### THERM-07 沒有機身（握持）溫度溫控

| 項目 | 內容 |
| --- | --- |
| 症狀 | 所有 trip 都是晶片或電池溫度；閒置溫度未量。 |
| 根因 | 沒有機身溫度感測接線。 |
| 解法 | 以電池溫度 45 °C 降頻（THERM-03）部分彌補。 |
| 補丁／套件 | — |
| 上游查證 | — |
| 驗證 | — |
| 狀態 | 未解決 |
| 原始紀錄 | [docs/14](../14-已知問題第二輪-2026-12-01.md) |

### PM-01 開機約 30 秒重置：regulator late cleanup 關掉 vmodem（含被推翻的二分結論）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 7.1 開機約 30 秒 SoC 重置；開機約 31.7 秒最後一行是 `xxx: disabling`，pstore 沒有紀錄。 |
| 根因 | LK 開著數據機；regulator late cleanup（開機 30 秒）把沒有使用者的 `vmodem` 關掉。原廠 `drivers/regulator/mt6359-regulator.c` 的 `mt6359_regulator_disable()` 在 `use_count == 0` 時拒絕關閉，數據機電源由 eccci（`md_sys1_platform.c` `vmd1_pmic_setting_on()`）直接寫 PMIC，Android 從不關這些電源；主線驅動沒有這個限制。 |
| 解法 | 7.1 系列 0003：`&mt6359_vmodem_buck_reg { regulator-always-on; }`（同主線 `mt6358.dtsi`）。**當時（docs/06）以自動 fastboot 測試二分，結論是「只需保留 vmodem，vsram_md、vapu、vaud18、vbif28、vrf18 都可關」——這個結論後來被推翻**：樣本太少，vapu（PM-02）、vsram_md（PM-03）、vaud18／vrf18／vbif28（PM-04、PM-05）陸續被證實也會造成重置或功能中斷。最終常開清單見下方「常開清單」。 |
| 補丁／套件 | 7.1 系列 0003（7.1-r4 起）；7.4 樹 `5d29abbe4d`。 |
| 上游查證 | 主線 `mt6358.dtsi`（vmodem 常開）；原廠 regulator 驅動與 eccci。docs/12 決定保留 0003，有 modem 驅動或 MD 電源域 supply 後再移除。 |
| 驗證 | 7.1-r2 連續 5 小時 49 分無重置；7.1-r42 全新開機 23 輪 0 次重置。 |
| 狀態 | 已解決（耗電另見 PM-06） |
| 原始紀錄 | [docs/06](../06-Linux7.1移植與Wi-Fi-2026-12-01.md)；[docs/12](../12-自寫機制清查-2026-12-01.md)；[docs/15](../15-dmesg清查-2026-12-01.md)；[docs/16](../16-交接-2026-12-02.md) |

**常開清單（7.4_rc5-r3 的 `mt6785-xiaomi-begonia-common.dtsi`，2026-12-08 在 VM `wt-74` 唯讀確認）**

| regulator | 晶片 | 加入時機 | 原因 |
| --- | --- | --- | --- |
| `vmodem` | MT6359 buck | 7.1 系列 0003 | LK 開著數據機，關掉即重置 |
| `vapu`（BUCK1，原廠 `VMDLA`） | MT6360 | 7.1-r35 0040 | APU 電源，LK 開著、Linux 無驅動，關掉約一半機率重置 |
| `vsram_md` | MT6359 LDO | 7.1-r36 0041 | 數據機 SRAM，關掉大部分機率重置 |
| `vaud18` | MT6359 LDO | 7.1-r39 0047 | codec 只以 DAPM supply 名稱取用，31.7 秒會被關 |
| `vrf18` | MT6359 LDO | 7.1-r40 0050 | 音效驅動載入時被關會偶發重置 |
| `vbif28` | MT6359 LDO | 7.1-r42 0055 | 同上 |

另外 DT 裡本來就常開的還有 MT6359 `vcore`、`vproc_b`、`vproc_l`、`vsram_core`，MT6360 `vmddr`、`vdram2`，以及背光 `backlight_vboost`（來自 mt6785-mainline／Dinolek DT，不是本專案為了重置問題加的）。7.1-r42 起 31.7 秒時 MT6359 已沒有會被關的 LDO，與原廠行為一致。

### PM-02 開機約 30 秒重開：`vapu: disabling`（0040）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 手機閒置一陣子後自己重開；7.1-r30 四次開機停在 31.7 秒，最後一行是 regulator late cleanup 的 `vapu: disabling`，沒有正常關機、pstore 無 oops／panic。 |
| 根因 | MT6360 BUCK1 在我們 DT 叫 `vapu`，原廠叫 `VMDLA`（APU 電源）且 `regulator-always-on`；LK 讓 APU 帶電，Linux 沒有 APU 驅動，30 秒後被當未使用關掉，約一半機率 SoC 重置。 |
| 解法 | 7.1-r35 0040：buck1 加 `regulator-always-on`。 |
| 補丁／套件 | 7.1 系列 0040；7.4 樹 `0287258dd3`。 |
| 上游查證 | 原廠 begonia DT。 |
| 驗證 | r35 連續重開 5 次、每次超過 60 秒，不再出現 `vapu: disabling`——但之後仍重開（PM-03）。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/15](../15-dmesg清查-2026-12-01.md) |

### PM-03 開機約 30 秒重開：`vsram_md: disabling`（0041）與「至少 10 輪」規則

| 項目 | 內容 |
| --- | --- |
| 症狀 | r35 後仍在開機約 30 秒重開（連續四次），最後一行 `vsram_md: disabling`；之前 vapu 那幾次 vsram_md 也是前一行剛被關。r35 只測 5 輪，剛好沒碰到。 |
| 根因 | 同 PM-01：原廠不關 `use_count == 0` 的 regulator，主線會關。 |
| 解法 | 7.1-r36 0041：`vsram_md` 加 `regulator-always-on`（同主線 `mt8195-demo.dts`）。不採用核心參數 `regulator_ignore_unused`（核心文件標為除錯用途）。作業規則：偶發問題至少連續重開 10 輪才下結論。 |
| 補丁／套件 | 7.1 系列 0041；7.4 樹 `93513a007d`。 |
| 上游查證 | 原廠 kernel regulator 與 eccci；主線 `mt8195-demo.dts`。 |
| 驗證 | r36 連續重開 10 次全部正常（每次超過 60 秒、vsram_md／vapu 不再被關、無 vblank 逾時），電源鍵關開螢幕正常。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/15](../15-dmesg清查-2026-12-01.md)；[docs/16](../16-交接-2026-12-02.md) |

### PM-04 vaud18 在 31.7 秒被關（0047）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 有音效驅動後，`vaud18` 在開機 31.7 秒被 late cleanup 關掉。 |
| 根因 | MT6359 codec 只以 DAPM supply 名稱取用，binding 沒有 supply 屬性，regulator 框架看不到使用者。 |
| 解法 | 7.1-r39 0047：vaud18 常開。 |
| 補丁／套件 | 7.1 系列 0047；7.4 樹 `8f7aa734ec`。 |
| 上游查證 | 主線 mt8395-genio 同作法。 |
| 驗證 | 文件未單獨記載；之後音效功能正常（見 [AUDIO.md](AUDIO.md)）。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/17](../17-參考原廠補齊硬體-2026-12-02.md) |

### PM-05 開機自動載入音效時偶發重置（vrf18／vbif28）

| 項目 | 內容 |
| --- | --- |
| 症狀 | r39 移除暫時的音效黑名單後，5 次撐過 31.7 秒的開機中 2 次在 `vrf18: disabling` 後立刻重置（下一次開機約 7 秒後開始，不是看門狗），pstore 空；r41 10 輪中第 8 輪在 `vbif28: disabling` 後重置。 |
| 根因 | **未確認**。只知道音效驅動載入時，late cleanup 關掉任何一個沒人用的 MT6359 LDO 都可能讓手機重置；手動在 31.7 秒後才載入音效、或 r37 沒有音效驅動時 10 輪都沒問題。曾觀察到「重置的開機 MTKAIF 第三通道相位是 0 或 1」，r42 23 輪（-1 出現 15 次、0 出現 8 次都沒重置）證明是巧合，假設推翻。 |
| 解法 | 0050（r40）vrf18 常開；0055（r42）vbif28 常開。31.7 秒時不再關任何 LDO，與原廠一致。 |
| 補丁／套件 | 7.1 系列 0050、0055；7.4 樹 `973f8c6a82`、`b0f888bca0`。 |
| 上游查證 | 原廠 regulator 驅動行為。 |
| 驗證 | r41 warn／err 38～42 行（原本 60）；r42 全新開機 23 輪 0 次重置。 |
| 狀態 | 已解決（以常開迴避，根因未明） |
| 原始紀錄 | [docs/17](../17-參考原廠補齊硬體-2026-12-02.md)；[docs/16](../16-交接-2026-12-02.md) |

### PM-06 vmodem 常開的耗電

| 項目 | 內容 |
| --- | --- |
| 症狀 | 早期實機量到 `md` 電源域 on、`vmodem` on、`vsram_md` off，數據機邏輯可能在沒有 SRAM 電源下漏電（之後 vsram_md 也常開）。7.1-r29 起 MD 電源域開機後會關（PM-07），但 vmodem 仍常開。 |
| 根因 | Linux 沒有 modem 驅動，也沒有把 vmodem 設成 MD 電源域的 supply。 |
| 解法 | 未做。根本作法是正確關閉並隔離 MD 電源域，或把 vmodem 設為 MD 域的 supply。測試「vmodem 能否不常開」需要使用者在場：失敗會每次開機都重置，要進 fastboot 救。 |
| 補丁／套件 | 7.1 系列 0003（現況） |
| 上游查證 | 無。 |
| 驗證 | 耗電未量。 |
| 狀態 | 未解決 |
| 原始紀錄 | [docs/06](../06-Linux7.1移植與Wi-Fi-2026-12-01.md)；[docs/11](../11-已知問題修正-2026-12-01.md)；[docs/14](../14-已知問題第二輪-2026-12-01.md)；[docs/16](../16-交接-2026-12-02.md) |

### PM-07 genpd sync_state 卡住，未使用的電源域一直開著（docs/11 與 docs/15 決定不一的經過）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 開機印 `sync_state() pending due to 14012000.dither / 14021000.postmask`；md、audio、cam、isp、venc、vdec、mfg 電源域開機後一直開著，多耗電；CONN 也因此關不掉。 |
| 根因 | genpd 讓開機時已開的電源域保持開著，直到 provider 的 `sync_state()`；而 sync_state 要等所有 consumer 綁上驅動，顯示的 dither、postmask 節點沒有自己的驅動，所以永遠等不到。 |
| 解法 | 決定經過三個階段（以較新為準）：<br>1. **docs/11（kernel 7.1-r15～r17）**：只對 CONN 加 `MTK_SCPD_KEEP_DEFAULT_OFF`（0021，同主線 MT6893／MT8189／MT8192／MT8196／MT8365）。明確**不採用**全域 `fw_devlink.sync_state=timeout` 或所有電源域 `GENPD_FLAG_NO_STAY_ON`，理由是會一次放行 md、audio 等電源域，風險高。<br>2. **device 7-r8（同日稍晚，docs/13、14、15 記載）**：改為在 `kernel-cmdline.conf` 加 `fw_devlink.sync_state=timeout`（核心內建機制，deferred probe 逾時後強制 sync_state；約 17 秒印 `mtk-power-controller …: Timed out. Forcing sync_state()`，docs/15 列為「刻意設定、不修」）。commit message（`pmaports-patches/linux-7.1/0018-device-xiaomi-begonia-let-genpd-sync_state-time-out-.patch`）寫的理由：這是核心為此設計的機制、上游對這兩個節點的討論沒有定論，且 7.1-r29 實測所有電源域關掉後顯示、GPU、Wi-Fi、藍牙都正常。docs/11 擔心的風險由實測消除，但 docs/11、docs/15 本身都沒寫改變決定的理由。同時 7.1 系列 0031 補 ISP／VDEC／VENC 子系統時脈（PM-08）。<br>3. **device 7-r16（docs/23，最終）**：7.3 系列補丁 0184 讓 aal／ccorr／color／gamma／dsi／mutex 啟用 runtime PM，dither、postmask 以只開 runtime PM 的 stub 驅動接上 genpd，所有顯示元件都有驅動，sync_state 能自然完成；因此 device 7-r16 **拿掉** `fw_devlink.sync_state=timeout`。<br>**現況**：cmdline 沒有 `fw_devlink.sync_state=timeout`；CONN 仍保留 `KEEP_DEFAULT_OFF`（0021）。 |
| 補丁／套件 | 7.1 系列 0021（7.4 樹 `80866b2b0f`）、0031；device 7-r8（加 timeout）、7-r16（拿掉，`pmaports-patches/linux-7.3/0013-device-xiaomi-begonia-USB-runtime-PM-Wi-Fi-power-save.patch`）；7.3 系列 0184。 |
| 上游查證 | `drivers/pmdomain/mediatek/*-pm-domains.h`；linux-arm-kernel「pmdomain: mediatek: Fix MT8183 hang on boot」（2026-07，Dmitry Osipenko，AngeloGioacchino Reviewed-by，未合併；討論中 MT8192 也回報 dither／postmask 卡住 sync_state）；核心 `fw_devlink.sync_state` 參數。 |
| 驗證 | 7.1-r29＋device 7-r8：md、audio、cam、isp、vdec、venc、mfg_core0～3 開機後都 off；仍開的是 mm（顯示）、conn、mfg／mfg_async。7.3.7-r16＋device 7-r16：開機訊息不再有 sync_state 逾時；熄屏時 MM 電源域也會關（PM-12）。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/11](../11-已知問題修正-2026-12-01.md)；[docs/13](../13-硬體盤點-2026-12-01.md)；[docs/14](../14-已知問題第二輪-2026-12-01.md)；[docs/15](../15-dmesg清查-2026-12-01.md)；[docs/16](../16-交接-2026-12-02.md)；[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) |

### PM-08 ISP、VDEC、VENC 電源域關不掉（匯流排保護 ack 逾時）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 強制 sync_state 後 ISP、VDEC、VENC 仍開著。kprobe（`_genpd_power_off`、`scpsys_bus_protect_set`）顯示關閉第一步匯流排保護等 ack 逾時（-110）。 |
| 根因 | 這三個電源域的 larb／main／GALS 時脈沒人持有，被 `clk_disable_unused` 關掉，匯流排保護無法完成。 |
| 解法 | 7.1 系列 0031：比照主線 mt8183／mt8192，在電源域節點加子系統時脈（`isp-N`、`vdec-N`、`venc-N`）。 |
| 補丁／套件 | 7.1 系列 0031 |
| 上游查證 | 主線 mt8183／mt8192 DT。 |
| 驗證 | 7.1-r29：上述電源域開機後都 off；顯示、GPU、Wi-Fi、藍牙正常。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/14](../14-已知問題第二輪-2026-12-01.md) |

### PM-09 CPU idle：沒有 cpuidle 驅動 → PSCI cpu-off

| 項目 | 內容 |
| --- | --- |
| 症狀 | `current_driver` 為 none，CPU 閒置只執行 WFI。 |
| 根因 | MT6785 DT 沒有 idle-states。 |
| 解法 | 7.3 系列 0199：PSCI CPU idle states（PSCI 1.1，原始 StateID 格式，不支援 OSI），採上游最接近的 mt8186.dtsi 扁平寫法。參數取自原廠 MCDI：cpu-off `0x00010001`（docs/23：進入 50 µs、離開 100 µs；最小停留小核 1600 µs、大核 1400 µs）；cluster-off `0x01010001`（100／200／12500）寫入但 `status = "disabled"`（PM-10）。local-timer-stop 的廣播計時器是 `mtk-clkevt`（timer@10017000）。 |
| 補丁／套件 | 7.3 系列 0199（7.3.7-r16，`pmaports-patches/linux-7.3/0012`）；7.4 樹 `d8ea777619`。 |
| 上游查證 | mt8183／mt8186／mt8192／mt8195 dtsi idle-states；masterxq/linux 7.3 與 Dinolek/mt6785-mainline（都沒有 MT6785 idle states）；原廠 begonia-r-oss `mt6785.dts`、`cpuidle-mtk_acao.c`、`base/power/{cpuidle_v3,mcdi}`。 |
| 驗證 | `driver=psci_idle`；閒置 10 分鐘 ping 300 次 0% 掉包、沒有重開；cpu0 在 cpu-off 約 89%、cpu6 約 80%；DPMS 10 輪正常。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/13](../13-硬體盤點-2026-12-01.md)；[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) |

### PM-10 cluster-off idle state 開啟會重開循環

| 項目 | 內容 |
| --- | --- |
| 症狀 | 把 `/cpus/idle-states/cluster-off-l`、`cluster-off-b` 改為 `okay`（`arm,psci-suspend-param = 0x01010001`，與上游 mt8183 同寫法）後，「Redmi 開機畫面 → 黑屏 → Redmi 開機畫面…」重開循環，3 分鐘無網路；ramoops 救回後是空的。 |
| 根因 | 判斷為原廠在這顆 SoC 用 MCDI／SPM 做 cluster 關電，不走 PSCI idle state；原廠 TF-A 對 0x01010001 的 cluster 層級 CPU_SUSPEND 看起來不支援或處理錯。未確認。ramoops 為空的原因也未確認（推測在 ramoops 初始化前就重置，或 LK 清掉）。 |
| 解法 | 維持 disabled，不再列為待辦。深入需在 kernel 加早期除錯並多次請使用者 fastboot 救回，成本高、收益只有閒置功耗。 |
| 補丁／套件 | 7.3 系列 0199（DT 內 disabled） |
| 上游查證 | 上游 mt8183 寫法；上游沒有 MT6785 cluster idle 實作。 |
| 驗證 | 2026-12-06 使用者在場：不重編 kernel，在手機上 `fdtput` 改 status，`mkinitfs` 重建並自動刷 boot。刷前備份 `local/backups/boot-r20-pre-clusteroff.img`（64 MiB，前段 sha256 `50ff3768…` 與 `/boot/boot.img` 相同）。救回：fastboot 刷備份；之後還原 `/boot/dtbs/mediatek/mt6785-xiaomi-begonia-csot.dtb` 並重跑 mkinitfs，boot.img sha256 回到 `50ff3768…`。 |
| 狀態 | 放棄 |
| 原始紀錄 | [docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md)；[docs/24](../24-周邊收尾-2026-12-05.md)；[docs/25](../25-關機充電調查-2026-12-06.md) |

### PM-11 系統休眠：deep 卡死 → 預設 s2idle

| 項目 | 內容 |
| --- | --- |
| 症狀 | 關 Wi-Fi 後 `rtcwake -m mem -s 20`，手機沒回來，RTC 鬧鐘、電源鍵都喚不醒，只能長按電源鍵強制重開；journal 停在休眠開始，pstore console 沒有休眠訊息。s2idle 可進可出，但約 1.2～1.7 秒就被 wlan0 中斷（網路封包）喚醒；USB 以 device 角色連線時 `mtu3` suspend 回 -EBUSY 中止休眠（主線設計）。 |
| 根因 | MediaTek suspend-to-RAM 要原廠核心啟動 SPM 韌體並與 SSPM 配合，主線沒有這部分。s2idle 被喚醒屬 Wi-Fi 喚醒源的設計行為。 |
| 解法 | device 7-r9 核心參數 `mem_sleep_default=s2idle`，`systemctl suspend` 走 s2idle 不會卡死；`/sys/power/mem_sleep` 仍可手動選 deep（**不要測**）。使用者決定 deep 照舊不測。 |
| 補丁／套件 | device 7-r9（`pmaports-patches/linux-7.1/0021-device-xiaomi-begonia-default-to-s2idle-7-r9.patch`） |
| 上游查證 | 主線沒有 SSPM／tinysys IPI 或 SPM 睡眠驅動；Chromebook（MT8183／8192／8186）的 SPM 睡眠在 TF-A，核心只走 PSCI SYSTEM_SUSPEND；mt6785-mainline 7.1 沒有 suspend 工作；pmOS wiki MT6768、MT6765 標 suspend 不可用。 |
| 驗證 | 7.4_rc5-r0：`rtcwake -m freeze -s 15` ×3，3/3 成功、`suspend_stats` fail 0，約 1.2 秒被 Wi-Fi 喚醒（同 7.3）。測 mtu3 時可暫時把 usb-role 寫 `none`。 |
| 狀態 | 部分解決（s2idle 可用；deep 不做） |
| 原始紀錄 | [docs/14](../14-已知問題第二輪-2026-12-01.md)；[docs/16](../16-交接-2026-12-02.md)；[docs/17](../17-參考原廠補齊硬體-2026-12-02.md)；[docs/24](../24-周邊收尾-2026-12-05.md)；[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

**deep 的原廠介面（調查結果，未實作，給之後想做的人）**：韌體都在（`spmfw`、`sspm_1/2`，LK 已載入），缺核心端。
原廠流程：開機 `SPM_ARGS`（SMC 0xC200022A）子命令 `SPMFW_IDX_KICK`（0）；睡眠前 `SPM_SUSPEND_ARGS`（0xC2000220）帶
pcm_flags、pcm_flags1、timer、resource，前後 `SPM_ARGS(PCM_WDT)`；進睡眠用標準 PSCI **CPU_SUSPEND** power_state
`0x01010005`（DT idle state `suspend`），不是 SYSTEM_SUSPEND；SSPM 走 mbox1（0x10460000／ctrl 0x10461000）送
`IPI_ID_SPM_SUSPEND`（7），cmd SPM_SUSPEND／SPM_RESUME。建議順序：(1) 小驅動只下 KICK＋SUSPEND_ARGS，仍走
SYSTEM_SUSPEND 測 RTC 喚醒；(2) 不行再改走 CPU_SUSPEND 0x01010005（偏離上游，要記錄）；(3) 最後才做 SSPM mailbox。
每次失敗要長按電源鍵，需使用者在場。來源：原廠 `begonia-r-oss` `mtk_secure_api.h`（[docs/17](../17-參考原廠補齊硬體-2026-12-02.md)）。
SPM 的 idle state `0x01010002`～`0x01010005` 需要先設好 SPM／SSPM，因此 0199 沒有描述（[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md)；docs/23 原文只寫「不能加」，原因見 0199 提交訊息）。

### PM-12 熄屏與周邊省電（runtime PM、Wi-Fi 省電）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 長時間開機（當伺服器）時整機休眠不適用（網路服務會停）；docs/13 時點：Wi-Fi power save 關、cpuidle 無深層狀態、熄屏時 MM 電源域不關（`still busy`）、感測器常開、USB 控制器不進 runtime suspend；閒置未接電約 -200 mA（螢幕狀態未確認）。 |
| 根因 | genpd 只有在所有掛上的裝置都 suspend 時才關電源域，沒有 runtime PM 的裝置被當成「使用中」；stk3310、bmi160 驅動沒有 runtime PM；mtu3／xhci-mtk 把 vbus 當成必要。 |
| 解法 | 使用者要求「全部完成，到場只做測試」，kernel 7.3.7-r16（補丁 0183～0200）＋device 7-r16：<br>• 0184：顯示元件 runtime PM＋dither／postmask stub，熄屏時 MM 電源域可關（顯示相關細節見[顯示頁](DISPLAY.md)）。<br>• 0197 stk3310 runtime PM（只在讀取時開對應量測，自動 suspend 2 秒）；0198 bmi160 runtime PM（自動 suspend 2 秒）。<br>• 0187 vbus 改為選用；device `60-begonia-usb-runtime-pm.rules` 把兩個 USB 控制器設成 `power/control=auto`。<br>• device `60-begonia-wifi-powersave.conf`：wlan0 `wifi.powersave=3`。<br>• 0192 GPU 只留原廠 16 個 OPP（270～900 MHz）。<br>• 0199 cpuidle（PM-09）。 |
| 補丁／套件 | 7.3 系列 0184、0187、0192、0197、0198、0199（`pmaports-patches/linux-7.3/0012`）；device 7-r16（`pmaports-patches/linux-7.3/0013`）；7.4 樹 `a35fdfecf6`、`7c9a7af7af`。 |
| 上游查證 | 0183～0200 的提交訊息各自記錄查過的上游（docs/23 未列出）；0199 見 PM-09。 |
| 驗證 | 10 輪 DPMS 熄屏時 MM 電源域關閉、`still busy` 與逾時 0；到場：距離感測、充電線插拔、OTG 拔除後 xhci-mtk／mtu3 進 suspended、插回充電線 mtu3 被喚醒、usb0 恢復。Wi-Fi 省電的代價：ping 平均 40～50 ms、最高約 110 ms（`power_save off` 時平均 1.9 ms，docs/29）。 |
| 狀態 | 已解決（整機實際耗電未量） |
| 原始紀錄 | [docs/13](../13-硬體盤點-2026-12-01.md)；[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md)；[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### PM-13 wakeup source：藍牙可喚醒、MT662x 次數偏多

| 項目 | 內容 |
| --- | --- |
| 症狀 | 藍牙裝置原本不能喚醒系統（docs/16「藍牙無遠端喚醒」）；7.4_rc5-r1 事件量檢查時 wakeup source MT662x 偏多（4 分鐘 172 次）。 |
| 根因 | WMT 沒有回報控制器可喚醒；MT662x 偏多的原因文件未記載。 |
| 解法 | 7.3 系列 0191：WMT 回報控制器可喚醒系統。MT662x 次數未處理。 |
| 補丁／套件 | 7.3 系列 0191；7.4 樹 `baa255666e`。 |
| 上游查證 | 文件未列出。 |
| 驗證 | 到場：藍牙滑鼠（Logitech M585／M590）在熄屏時移動，螢幕亮起，沒有 DSI 錯誤。 |
| 狀態 | 部分解決（MT662x 次數只記錄未處理） |
| 原始紀錄 | [docs/16](../16-交接-2026-12-02.md)；[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md)；[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### PM-14 發布前的中斷與事件量檢查

| 項目 | 內容 |
| --- | --- |
| 症狀 | （檢查項目）確認發布版閒置時沒有異常中斷、事件或重複錯誤。 |
| 根因 | — |
| 解法 | 2026-12-08，kernel 7.4_rc5-r1、device 7-r25，開機後閒置取樣 60 秒（lightdm greeter、螢幕亮）。基準：arch_timer 約 650～850/s（8 核合計）；Function call IPI 約 250～320/s、Timer broadcast 約 145/s、systimer（timer@10017000）約 110/s；wlan0 約 6/s、panfrost 約 6/s、ufshcd 約 2/s、i2c-4（mt6360）約 0.6/s；softirq RCU 410/s、SCHED 250/s、TIMER 110/s；context switch 約 5,500/s；30 秒 udev kernel 事件 1 個；wakeup source 只有 MT662x 偏多。kernel 長時間紀錄（boot -1，3 小時，開機 300 秒後）只有 WMT 開關 Wi-Fi 與關機訊息。大部分使用者空間負載來自 `/usr/local` 的使用者自裝工具（`rustdesk-focus-fix` 每秒 2 次 `loginctl`＋`xdotool`、RustDesk flatpak 約 3% CPU、`nura-console` 每約 6 秒探測 sshd、ttyd），不屬 pmaports、發布版不含，不處理。同次檢查發現的觸控 `slot N out of range` 由 7.4_rc5-r2 0222 修正（見[觸控頁](INPUT-SENSORS.md)）。 |
| 補丁／套件 | — |
| 上游查證 | — |
| 驗證 | 見上。 |
| 狀態 | 已完成（記錄基準；MT662x 偏多未處理） |
| 原始紀錄 | [docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

## 試過但不採用的做法

- **移植 downstream 電量計（mt6785-mainline `battery-downstream`）**：約 2.7 萬行，還動到核心 export；改用上游 `generic-adc-battery`＋`adc-battery-helper`，只取資料（BAT-01）。
- **充電器用 `power-supplies` supplier 連結**：會和 tcpc 的 `vbus-supply`（充電器 OTG 升壓）形成循環依賴，OTG 悄悄失效；改用 notifier（CHG-01）。
- **只把 sink-pdos 加 9 V**：瓶頸在 ICHG 1.8 A，不會變快（CHG-05）；r9 因此同時提高 ICHG。
- **regulator 二分「只需保留 vmodem」**（docs/06）：樣本不足，結論被推翻（PM-01～05）。
- **`regulator_ignore_unused` 核心參數**：核心文件標為除錯用途，改為逐一在 DT 設常開（PM-03）。
- **全域 `fw_devlink.sync_state=timeout`**：docs/11 時不採用 → device 7-r8 採用 → device 7-r16 因 0184 不再需要而拿掉（PM-07）。所有電源域 `GENPD_FLAG_NO_STAY_ON` 始終未採用。
- **cluster-off idle state**：開啟即重開循環（PM-10）。
- **SPM idle states 0x01010002～5**：需要 SPM／SSPM 先設定，不加（PM-11）。
- **開機後 kick SPM 韌體**（7.1-r48 除錯補丁 `9996-debug-spm-kick.patch`，`mtk-spm-kick-dbg` 模組；SMC ARGS 0xC200022A、FIRMWARE_STATUS 0xC2000221，參考 kalpakprod `mtk-spm-mt6785.c`）：當時用來排查閒置自行重置；kick 後狀態 1 → 2、手機正常，但每次開機 kick 仍 10 輪 6 次重置 → 與重置無關，移除。（重置真正原因是看門狗 bark 中斷，見[開機／穩定度頁](BOOT.md)。）
- **關機充電模式進 s2idle**：插充電器時省電不是重點，且電源鍵與拔線能否喚醒 s2idle 都沒驗證過，失敗會卡住；只關背光＋輪詢（[docs/25](../25-關機充電調查-2026-12-06.md)，關機充電細節見其所屬頁面）。
- **Z01R 的 CPU 溫度門檻 udev 規則**：DT 已有溫度區與降頻，不需要（[docs/26](../26-Z01R修正比對-2026-12-06.md)）。

## 未解決與待確認

- 快充時電量百分比跳太快：`adc-battery-helper` 學到的內阻偏低，未修正。大電流與發熱已實測（CHG-04、CHG-05，步驟見 [docs/34](../34-分段溫度保護與9V快充-2026-12-16.md)）。
- 睡眠中降到 1.0 A、讀不到溫度時停充：程式已做，沒有直接量到（CHG-03）。
- 5 mΩ 感測電阻是假設值；沒有溫度補償的電量；原廠電池 `alert-celsius` 實際值未取得。
- vmodem 常開的耗電未量，能否關閉未測（PM-06）。
- vrf18／vbif28 被關為何會重置：根因未確認（PM-05）。
- cluster-off 失敗的真正原因、ramoops 為空的原因：未確認（PM-10）。
- deep 休眠：使用者決定不做；介面調查結果保留在 PM-11。
- wakeup source MT662x 偏多（4 分鐘 172 次）原因未查（PM-13）。
- 整機閒置／熄屏耗電沒有量測數字；機身溫度沒有感測器（THERM-07）。
- SMB1351 讀不到暫存器，應是 SUSP 腳（GPIO21）為低、晶片停用；驅動未做（CHG-06）。
- 0009、0011／0016、0012、AUXADC PTIM 修正都列為可回饋上游，尚未送出（需使用者同意）。
- 0211（MT6359 PMIC 溫度）依賴未合併的郵件列表系列，上游改版時要跟著更新。

## 接手提示

- **regulator late cleanup 的規則**：原廠 regulator 驅動不關 `use_count == 0` 的電源，主線會在開機約 30 秒（log 時間約 31.7 秒）關掉。凡是 LK 開著、Linux 沒驅動或驅動不經 regulator 框架取用的電源，都要在 DT 設 `regulator-always-on`，否則會偶發 SoC 重置（不是看門狗，pstore 空）。症狀判讀：重置前最後一行是 `xxx: disabling`。
- **偶發重置至少連續重開 10 輪才下結論**（vsram_md 就是 5 輪漏掉的），音效相關則以 23 輪驗證。
- **不要測 deep**：`mem_sleep_default=s2idle` 已設，手動寫 `/sys/power/mem_sleep` 選 deep 會卡死，要長按電源鍵。
- **不要隨手打開 cluster-off**：會重開循環，救回要 fastboot 刷備份。要做實驗先備份 boot（參考 PM-10 的流程）。
- s2idle 測試：`rtcwake -m freeze -s 15`；USB 以 device 角色接電腦時 mtu3 會擋休眠；Wi-Fi 封包約 1～2 秒就會喚醒，測試後若 Wi-Fi 沒恢復，可能是 NetworkManager 記住了腳本設的關閉，用 `nmcli radio wifi on`。
- 電量相關 sysfs：`/sys/class/power_supply/fuel-gauge`（capacity、voltage_ocv、current_now、temp、status）、`mt6360-chg`（input_current_limit、constant_charge_current、health）。停充檢查：health Overheat／Cold、CHG_CTRL2 bit0。
- 測停充可以只改已安裝的 dtb（`/boot/dtbs/mediatek/` 下）把 `alert-celsius` 範圍縮小，不必重編 kernel；改完記得還原。
- 溫度：`/sys/class/thermal/thermal_zone*`，目前應有 19 區；`battery-thermal` 的 passive trip 45 °C 會讓 CPU／GPU 降頻，NTC 雜訊會讓 state 跳動屬正常。
- 事件量基準見 PM-14，發布前或大改後可用同樣方法（閒置 60 秒取樣 `/proc/interrupts`、softirq、context switch、`udevadm monitor`、wakeup source）比對。注意排除 `/usr/local` 的使用者自裝工具。
- 建議的下一步（依收益）：修正電量計的內阻學習；量測閒置與熄屏耗電。
