# 觸控、按鍵與感測器

[回移植文件索引](README.md)

本頁涵蓋觸控（TOUCH）、實體按鍵與震動（KEY）、感測器與其他小型周邊（SENS：加速度／陀螺儀、光感、距離、磁力計、紅外線、LED、溫度讀值）。
Console／Xfce 上「按鍵按下後做什麼」（keyd 腳本與 buffyboard 的互動）的使用者空間部分另見 [使用者空間：Console、UI 與服務](USERSPACE.md)。

目前版本：kernel `linux-postmarketos-mediatek-mt6785` 7.4_rc5-r3、`device-xiaomi-begonia` 7-r25。

## 現況一覽

| 功能 | 狀態 | 相關補丁／套件 | 最後驗證 |
| --- | --- | --- | --- |
| 觸控（Novatek NT36672A，SPI） | ✅ 可用 | `novatek-nvt-ts-spi`（mt6785-mainline）、0043（7.1）supply、0222（7.4）中斷順序、`firmware-xiaomi-begonia-touchscreen` | 7.4_rc5-r2 在場（2026-12-08） |
| 電源鍵 | ✅ 可用（短按熄／亮屏、長按 4 秒關機） | `mtk-pmic-keys`、keyd、`device-xiaomi-begonia-buffyboard` | 7.4_rc5-r0 在場短按 ×3（2026-12-07） |
| 音量鍵 | ✅ 可用（裝置存在、keyd 原樣送出） | `gpio-keys` | 7.3 首次開機檢查（docs/18）；未見獨立按鍵實測紀錄 |
| 震動馬達 | ✅ 可用 | `regulator-haptic` | docs/13 盤點 |
| 加速度計／陀螺儀 BMI120 | ✅ 可用，方向已驗證 | `bmi160` 驅動、0198 runtime PM | 7.4_rc5-r0 回歸、Xfce 自動旋轉在場 |
| 距離（STK3332，0x47） | ✅ 可用 | `stk3310` 驅動、0197 runtime PM、0209 門檻 118 | 7.4_rc5-r0 回歸 |
| 光感（TSL2591 相容，0x39） | ⚠️ 可用但絕對值未校正 | 0201、0202、`CONFIG_TSL2591=m`、`99-begonia-iio-sensor-proxy.rules` | 7.3.7-r17 在場；7.4 回歸有讀值 |
| 磁力計 AK09918 | ⚠️ 可用；有約 260 µT 固定偏移、無自動校正 | `ak8975` 驅動、0208 scale、0220 mount-matrix（7.4） | 7.4_rc5-r1 在場（2026-12-08） |
| iio-sensor-proxy | ⚠️ 加速度／光感／距離可用；磁力計顯示 No compass | Alpine `iio-sensor-proxy`（選裝） | docs/13、docs/26 |
| 紅外線發射 | ✅ 可用 | `pwm-ir-tx`、0025（7.1）DT | docs/13 |
| 通知燈、閃光燈 | ✅ 可用 | `leds-mt6360`（`CONFIG_LEDS_MT6360`） | docs/13 |
| 溫度感測讀值 | ✅ 可用（溫控行為見[電源／溫控頁](POWER.md)） | LVTS、NTC、MT6359 PMIC、MT6360 TEMP_JC、電池 NTC | 7.4_rc5-r0 回歸（19 個 zone） |
| I2C 2 的 0x2c（ADUX1050 SAR） | 🚫 不做 | — | docs/24 |
| I2C 2 的 0x38 | ❌ 未識別 | — | docs/24 |

## 硬體與驅動

| 元件 | 晶片 | 匯流排／位址 | 驅動 | DT／韌體 |
| --- | --- | --- | --- | --- |
| 觸控 | Novatek NT36672A（TDDI，與面板同一顆） | SPI，裝置 `spi1.0`（`event2`） | `novatek-nvt-ts-spi`（mt6785-mainline 的 SPI 與韌體上傳支援，不在 Linux 上游） | 韌體由 `firmware-xiaomi-begonia-touchscreen` 提供（來源 `mt6785-mainline/firmware`，docs/03 起改用 firmware MR !1 `33aa9fe1`，含原有兩個觸控韌體檔）；`iovcc` 接 vio18、`vcc` 接 LM36274 `vpos`（0043） |
| 電源鍵 | MT6359 PMIC | PWRAP | `mtk-pmic-keys` | 輸入裝置 ID `0001:0001` |
| 音量鍵 | GPIO | — | `gpio-keys` | 與電源鍵同為 `0001:0001` |
| 震動 | 文件未記載型號 | — | `regulator-haptic` | — |
| 加速度＋陀螺儀 | Bosch BMI120 | I2C（位址文件未記載） | `bmi160` | `mount-matrix = 0,1,0; -1,0,0; 0,0,1` |
| 距離 | Sensortek STK3332（ID 0x52） | I2C 2，0x47 | `stk3310` | `proximity-near-level = <118>` |
| 光感 | TSL2591 相容（ID 0x52） | I2C 2，0x39 | `tsl2591` | `light-sensor@39`，`compatible = "amstaos,tsl2591"`，中斷腳未知、用輪詢 |
| 磁力計 | AKM AK09918 | I2C 2，0x0c | `ak8975` | `vid` 接 vio18（0043）；`mount-matrix = "0","-1","0", "1","0","0", "0","0","1"`（0220） |
| SAR 感測器 | ADUX1050 | I2C 2，0x2c | 無（不做） | — |
| 未識別 | 未知 | I2C 2，0x38 | 無 | — |
| 紅外線 | — | PWM | `pwm-ir-tx` | 0025（7.1 系列編號） |
| 通知燈、閃光燈 ×2 | MT6360 | — | `leds-mt6360` | — |

注意：[docs/13](../13-硬體盤點-2026-12-01.md) 盤點時把觸控寫成 i2c，實測（[docs/19](../19-音效UCM-2026-12-03.md) 附錄）是 SPI `spi1.0`，以實測為準。
原廠 kernel 沒有這些感測器的晶片驅動：原廠由 SCP 韌體（`scp1` 分割區，alspshub）驅動光感、距離、磁力計，所以 DT 參數多半要實測。

## 問題與解法

### TOUCH-01 觸控驅動、韌體與實測

| 項目 | 內容 |
| --- | --- |
| 症狀 | 盤點時（7.1-r21）觸控可用，但 docs/18 的 7.3 首次驗證只確認裝置存在、未實際操作。 |
| 根因 | 不適用（驗證缺口）。7.3 rebase 時 `novatek-nvt-ts-core` 與上游同時修改，有文字衝突。 |
| 解法 | rebase 衝突手動解決，`novatek-nvt-ts-core` 採用本專案的版本（docs/18 第三節）。韌體沿用 mt6785-mainline 的觸控韌體（docs/02：`firmware-xiaomi-begonia` commit `d62a654f` 只有兩個 Novatek 觸控韌體檔；docs/03 改用 firmware MR !1 `33aa9fe1`）。 |
| 補丁／套件 | mt6785-mainline 的 `novatek-nvt-ts-spi`；`firmware-xiaomi-begonia-touchscreen` |
| 上游查證 | Linux v7.4-rc5 `novatek-nvt-ts.c` 只有 I2C、韌體在 flash、沒有上傳步驟；SPI 與韌體上傳只在 mt6785-mainline（kalpak main）。 |
| 驗證 | 7.3.7-r1（2026-12-03，使用者在場）：root 讀 `/dev/input/event2` 150 秒（腳本 `device-files/touchlog.py`），`INPUT_PROP_DIRECT`，X 0～1079、Y 0～2339，MT slot 0～9。四角 (55,77)、(983→1036,85→36)、(55,2318)、(1032,2294)，中央 (543,1129)，方向無翻轉；上下、左右滑到得了右緣；兩指、三指同時回報且穩定。7.4_rc5-r0（2026-12-07 在場）：`evtest` 錄 2 分鐘，61 次觸碰、最多 5 指（slot 0–4），X 0–1079、Y 75–2310，通過。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/13](../13-硬體盤點-2026-12-01.md)、[docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第三節、[docs/19](../19-音效UCM-2026-12-03.md) 附「觸控實測」、[docs/29](../29-Linux7.4上機測試-2026-12-07.md) 使用者在場測試、[docs/02](../02-WiFi整合可行性調查.md)、[docs/03](../03-WiFi與OTG最小整合-2026-11-30.md) |

### TOUCH-02 觸控 supply 未接（dummy regulator 警告）

| 項目 | 內容 |
| --- | --- |
| 症狀 | dmesg `supply vcc/iovcc not found`（觸控）、`supply vid not found`（磁力計），核心改用 dummy regulator；功能正常。 |
| 根因 | DT 缺 supply 屬性。原廠觸控沒有 supply（由面板供電），感測器走 SCP，沒有可直接對照的屬性。 |
| 解法 | 補丁 0043（kernel 7.1-r37）：觸控 NT36672A `iovcc` 接 vio18、`vcc` 接 LM36274 `vpos`；磁力計 AK09918 `vid` 接 vio18（同一補丁也改正面板 `vddpos`／`vddneg` 對調）。 |
| 補丁／套件 | 0043（7.1 系列編號） |
| 上游查證 | 主線 `sdm845-xiaomi-beryllium-tianma.dts`（同控制器，`vcc = lab`）。 |
| 驗證 | dummy regulator 警告消失。 |
| 狀態 | 已解決（7.1-r37） |
| 原始紀錄 | [docs/15](../15-dmesg清查-2026-12-01.md)「可再處理」、[docs/17](../17-參考原廠補齊硬體-2026-12-02.md)「supply 接線」 |

### TOUCH-03 觸控偶發 `slot N out of range`／`unknown state`（中斷順序）

| 項目 | 內容 |
| --- | --- |
| 症狀 | `novatek-nvt-ts-spi` 偶爾連續 8 行 `slot N out of range`／`unknown state`；boot -4 出現 3 次，內容相同，都緊接在螢幕切換或關機之後。 |
| 根因 | `nvt_ts_start()` 先 `enable_irq()`，之後才放開 reset 並上傳韌體，可能讀到韌體開機期間的資料。 |
| 解法 | 0222 `Input-novatek-nvt-ts-enable-the-interrupt-after-the-.patch`：韌體上傳完成（驅動會輪詢開機狀態）後才 `enable_irq()`；上傳失敗的錯誤路徑不再需要 `disable_irq()`。 |
| 補丁／套件 | 0222（7.4 系列）；pmaports `begonia-7.4` `3870ec1a27`（kernel 7.4_rc5-r2）；repo `pmaports-patches/linux-7.4/0027-…`；也 cherry-pick 到 VM 的 `wt-73`（7.3 套件未打包，見「未解決」）。 |
| 上游查證 | Linux v7.4-rc5 `novatek-nvt-ts.c`（只有 I2C、無上傳步驟）；mt6785-mainline（kalpak main，中斷順序相同，沒有更新的修正）；原廠 nt36xxx（resume 時韌體起來後才開中斷）。 |
| 驗證 | 換裝前備份 `local/backups/boot-7.4rc5-r1-d25-20261208.img`（sha256 `c1d1abd9…`）。r2：`running`、warn＋err 20 行同 r1、`spi1.0` 正常註冊；`xset dpms force off/on` 5 次，每次 SPI 中斷 +73（韌體重新上傳），無 `slot N`。在場（lightdm greeter、持續觸控）：常亮 30 秒中斷 0→1,708；DPMS 關開 12 輪（暗 3 秒、亮 8 秒）每輪 +180～1,100，`slot N` 0 次。測後 warn＋err 20→23，新增的是 WMT `UTC_TIME_SYNC fail`，與觸控無關。 |
| 狀態 | 已解決（原本即偶發，日常繼續觀察） |
| 原始紀錄 | [docs/29](../29-Linux7.4上機測試-2026-12-07.md)「發布前事件量檢查」「觸控中斷順序修正」 |

### KEY-01 電源鍵與音量鍵驅動

| 項目 | 內容 |
| --- | --- |
| 症狀 | 不適用（盤點）。 |
| 根因 | 不適用。 |
| 解法 | 電源鍵用主線 `mtk-pmic-keys`（MT6359），音量鍵用 `gpio-keys`；兩者輸入裝置 ID 都是 `0001:0001`，keyd 設定就是比對這個 ID。 |
| 補丁／套件 | 主線驅動，無自寫補丁 |
| 上游查證 | 主線驅動。 |
| 驗證 | docs/13 盤點可用；docs/18 的 7.3 首次開機確認音量鍵／電源鍵裝置存在；docs/29 在場電源鍵短按 ×3 通過。音量鍵本身的按鍵事件實測文件未單獨記載。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/13](../13-硬體盤點-2026-12-01.md)「可用」表、[docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)「設定內容」、[docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第八節 |

### KEY-02 Console 下電源鍵沒反應 → keyd

| 項目 | 內容 |
| --- | --- |
| 症狀 | Console（buffyboard）下按電源鍵沒有任何動作。 |
| 根因 | `postmarketos-base-systemd` 的 `/usr/lib/systemd/logind.conf` 設 `HandlePowerKey=ignore`（留給圖形 UI），console UI 沒有人處理電源鍵。 |
| 解法 | 用 Alpine 既有 `keyd`（2.6.0）：它獨占輸入裝置，所以按電源鍵時核心不會先自動 unblank。設定比對 `0001:0001`，`power = command(…/console-power-key)`，音量鍵原樣送出。`console-power-key`：DPMS 為 On 就 `setterm --blank force`；否則 `poke` 點亮，再送 `SIGUSR1` 給 buffyboard 重畫鍵盤。最初放 repo `rootfs-local/`（`/usr/local/bin/console-power-key`、`/etc/keyd/power-key.conf`）；device 7-r12 起進 `device-xiaomi-begonia-buffyboard` 子套件（`/usr/libexec/console-power-key`、`/etc/keyd/begonia-power-key.conf`，`install_if` postmarketos-ui-buffyboard，依賴 keyd）。 |
| 補丁／套件 | `device-xiaomi-begonia-buffyboard`（7-r12 起） |
| 上游查證 | pmaports `main/`、`device/` 沒有 console UI 的電源鍵處理；keyd 是 Alpine 套件，`90-base.preset` 已預設啟用。docs/12 清查決定保留。 |
| 驗證 | 7.1-r4 使用者確認按一下關、再按一下開；docs/23 到場（kernel r15、device 7-r16）電源鍵熄屏／亮屏、亮屏後觸控通過；docs/29 7.4 在場短按 ×3 通過，亮度維持 1503。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)、[docs/12](../12-自寫機制清查-2026-12-01.md)「保留」「寫回套件」、[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) 第六節 |

### KEY-03 長按電源鍵 4 秒關機

| 項目 | 內容 |
| --- | --- |
| 症狀 | 需求：按住 4 秒關機，並要放進 pmaports。 |
| 根因 | — |
| 解法 | 沿用 keyd，不另寫 daemon：`power = timeout(command(/usr/libexec/console-power-key), 4000, command(poweroff))`。4 秒內放開照舊切換螢幕（改為放開時才動作）；按滿 4 秒 `poweroff`。console 與 Xfce 相同（keyd 獨占按鍵）。 |
| 補丁／套件 | device 7-r18，pmaports `1044b87e77`，匯出 `pmaports-patches/linux-7.3/0020-…`。當時手機只裝了 `device-xiaomi-begonia-buffyboard-7-r18`（主套件留在 r17，避免重建 boot.img）。 |
| 上游查證 | keyd 2.6.0 `docs/keyd.scdoc`、`src/keyboard.c`（timeout 的 action 2 在按滿時執行，提早放開執行 action 1）、`src/config.c`（`command()` 可巢狀）；行為對齊 Z01R 的 `z01r-power-key.py`（HOLD_SECONDS=4）。 |
| 驗證 | 手機 `keyd check` 無錯誤。之後發現 `poweroff` 是「假關機」，由 kernel 7.3.7-r20（0215～0217，清 MT6359 PWRHOLD）修正，拔 USB 時長按 4 秒關機後可再按電源鍵開機（使用者確認），詳見[電源／關機頁](BOOT.md)。 |
| 狀態 | 已解決（device 7-r18） |
| 原始紀錄 | [docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)「長按 4 秒關機」「假關機」 |

### KEY-04 Xfce 下電源鍵要按很多次才亮

| 項目 | 內容 |
| --- | --- |
| 症狀 | Xfce（lightdm 的 Xorg 在 vt7）熄屏後按電源鍵要按很多次、等很久才亮。 |
| 根因 | keyd 獨占電源鍵後只執行 `console-power-key`，它只對 tty1 `setterm`，X 收不到按鍵，螢幕只會被其他輸入叫醒。熄屏是 xfce4-power-manager 的 DPMS（電池 2 分鐘、接電 5 分鐘），不是系統休眠。 |
| 解法 | `console-power-key` 在作用中 VT 不是 tty1 時，找出該 VT 的 Xorg，從命令列取 `:N` 與 `-auth`，用 `xset dpms force off／on` 切換；console 行為不變。（2026-12-04 先放在 `rootfs-local/`，之後隨 `-buffyboard` 子套件發布；PACKAGES 說明 Xfce 下同樣短按熄／亮屏、長按 4 秒關機。） |
| 補丁／套件 | `device-xiaomi-begonia-buffyboard` 的 `console-power-key` |
| 上游查證 | 文件未記載。 |
| 驗證 | root 執行腳本，`card1-DSI-1/dpms` Off→On→Off→On 正常。每次 X DPMS 切換的 `vblank wait timed out` 已由 7.3.7-r16（0183／0195／0196）修正，見[顯示頁](DISPLAY.md)。 |
| 狀態 | 已解決（2026-12-04） |
| 原始紀錄 | [docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)「XFCE 下電源鍵」 |

### KEY-04b Plasma Mobile（Wayland）下電源鍵沒反應

| 項目 | 內容 |
| --- | --- |
| 症狀 | 在發布版（buffyboard UI）上另裝 Plasma Mobile 後，按電源鍵完全沒反應。 |
| 根因 | keyd 獨占電源鍵，短按只執行 `console-power-key`。Plasma 也在 tty1，腳本走文字主控台路徑，只對被 KWin 蓋住的 console 做 `setterm --blank`；KWin／PowerDevil 收不到 KEY_POWER。 |
| 解法 | `console-power-key` 在 Xorg 分支之後：若有 logind `handle-power-key` 的 block 抑制鎖（PowerDevil、Phosh 等桌面的電源管理會登記），就把一次 KEY_POWER 按下＋放開寫進 keyd 的虛擬鍵盤（evdev 可寫入 `struct input_event`），交給桌面處理。沒有這個鎖時不轉送，所以 logind 不會因此關機；文字主控台、Xfce、長按 4 秒關機都不變。 |
| 補丁／套件 | `device-xiaomi-begonia` 7-r33（`-buffyboard` 的 `console-power-key`）；pmaports `begonia-binderfix` b3e34eac07；repo `pmaports-patches/linux-7.4/0042` |
| 上游查證 | keyd 2.6 的一個綁定只能送按鍵或執行指令其一，也沒有從外部送鍵的指令（`keyd --help`、keyd(1)）；PowerDevil 以 KGlobalAccel「Turn Off Screen」＝Power Off 鍵處理，並持有 `handle-power-key:handle-suspend-key:handle-hibernate-key:handle-lid-switch` 鎖。 |
| 驗證 | Plasma Mobile 6.8.4：直接寫入虛擬鍵盤與以 root 執行新腳本，各 3 次，`card1-DSI-1/dpms` 與 `bl_power` 皆 On／Off 交替；logind 記「Power key pressed short.」但因鎖不動作。2026-12-12 維護者實機短按確認可開關螢幕。 |
| 狀態 | 已修正（7-r33，未發布） |
| 原始紀錄 | [docs/32](../32-Plasma-Mobile與Waydroid-2026-12-12.md) |

### KEY-05 震動馬達

| 項目 | 內容 |
| --- | --- |
| 症狀 | 不適用（盤點）。 |
| 根因 | 不適用。 |
| 解法 | 主線 `regulator-haptic`。 |
| 補丁／套件 | 無自寫補丁 |
| 上游查證 | 主線驅動。 |
| 驗證 | docs/13 列為可用；docs/18 7.3 首次開機確認震動裝置存在。注意：震動裝置由觸覺回饋另外開啟、不走 udev 熱插拔，所以「重載震動模組」不能拿來測輸入熱插拔（docs/26 更正）。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/13](../13-硬體盤點-2026-12-01.md)、[docs/26](../26-Z01R修正比對-2026-12-06.md) 第三節 |

### SENS-01 感測器盤點與 iio-sensor-proxy

| 項目 | 內容 |
| --- | --- |
| 症狀 | 盤點時 stk3310、bmi160（晶片 bmi120）、ak8975（晶片 AK09918）都列為可用，但自動旋轉、自動亮度、距離關螢幕、指南針都不會動作；後續實測又發現光感、距離門檻、磁力計 scale 有問題（SENS-04～09）。 |
| 根因 | 手機沒有裝 iio-sensor-proxy，使用者空間沒接上。 |
| 解法 | 裝 Alpine 的 iio-sensor-proxy（3.9）。裝上後要 `udevadm trigger -s iio -c add` 才會套上 `IIO_SENSOR_PROXY_TYPE`（全新映像不需要）；ssh 下要 root 才能認領。device 7-r17 起 `99-begonia-iio-sensor-proxy.rules`：stk3310 只標 `iio-poll-proximity`，光感由 tsl2591 提供（見 SENS-06）。預製映像不含 iio-sensor-proxy，是選裝；裝 Xfce 時由 `-xfce4` 子套件帶入。 |
| 補丁／套件 | Alpine `iio-sensor-proxy`；`device-xiaomi-begonia` 7-r17 的 udev 規則 |
| 上游查證 | iio-sensor-proxy 是 pmOS GNOME／Plasma／Phosh 標準感測器服務；它只支援 HID 指南針，所以 IIO 磁力計顯示 No compass。規則前例：device-google-trogdor 的 99- 規則。 |
| 驗證 | 2026-12-04 在場：認到加速度、光感、距離。7.4_rc5-r0 回歸：IIO 9 個，加速度、光感、距離、磁力有讀值。從 ssh 執行 `monitor-sensor` 被拒是正常的（polkit 只給本機作用中的工作階段）。 |
| 狀態 | 部分解決（指南針不支援） |
| 原始紀錄 | [docs/13](../13-硬體盤點-2026-12-01.md)「感測器實測」「使用者在場驗證」、[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) 第十節、[docs/26](../26-Z01R修正比對-2026-12-06.md) 第二節、[docs/29](../29-Linux7.4上機測試-2026-12-07.md) 回歸表 |

### SENS-02 加速度計／陀螺儀 BMI120 與 mount-matrix

| 項目 | 內容 |
| --- | --- |
| 症狀 | 靜置加速度 (-3329, -15415, 4536) × 0.000598，合成 9.81 m/s²；陀螺儀 (-3, -8, 7) × 0.001065 rad/s。DT mount-matrix `0,1,0; -1,0,0; 0,0,1` 的方向當時未實測（docs/22 同日仍記為未實測）。 |
| 根因 | 不適用（驗證缺口）。 |
| 解法 | 不需修改 DT。 |
| 補丁／套件 | 無（主線 `bmi160` 驅動） |
| 上游查證 | iio-sensor-proxy 直接採用 kernel mount-matrix，不需要 udev `ACCEL_MOUNT_MATRIX`。 |
| 驗證 | 2026-12-04 在場（iio-sensor-proxy）：直拿 normal、聽筒朝左 right-up、聽筒朝右 left-up、倒拿 bottom-up、平放 face-up 全部正確。docs/26 Xfce 自動旋轉四方向在場通過，docs/29 在 7.4 再測通過。陀螺儀只有靜置讀值，轉動實測文件未記載。 |
| 狀態 | 已解決（docs/22 的「未實測」被同日 docs/13 在場驗證取代） |
| 原始紀錄 | [docs/13](../13-硬體盤點-2026-12-01.md)、[docs/22](../22-與Z01R共用使用者空間評估-2026-12-04.md)「begonia 的條件」、[docs/26](../26-Z01R修正比對-2026-12-06.md) |

### SENS-03 bmi160 runtime PM

| 項目 | 內容 |
| --- | --- |
| 症狀 | 加速度／陀螺儀常開耗電。 |
| 根因 | 驅動沒有 runtime PM。 |
| 解法 | 0198：runtime PM，自動 suspend 2 秒。 |
| 補丁／套件 | 0198（7.3 系列，7.4 沿用），kernel 7.3.7-r16 |
| 上游查證 | docs/23 未列出；上游沒有此功能（提交訊息有記錄查過的來源）。 |
| 驗證 | 文件未單獨描述；docs/26 指出 rot8 每 500 ms 輪詢會讓它一直醒著，是不用 rot8 的理由之一。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) 第二節 |

### SENS-04 距離感測門檻錯誤（永遠判為靠近）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 沒遮約 95～96，遮住 140～145，拿開回 96；DT `proximity-near-level = <70>` 低於基準，永遠判為靠近。 |
| 根因 | DT 的 near-level 值錯。 |
| 解法 | 0209：`proximity-near-level = <118>`。docs/23 第九節時使用者曾指示「距離門檻、磁力計 scale 先不用」，docs/24（同日稍後）改為修正。 |
| 補丁／套件 | 0209（7.3 系列），kernel 7.3.7-r18 |
| 上游查證 | 文件未記載。 |
| 驗證 | 實測未遮 96、遮住 139～145；docs/23 到場：平常約 97、遮住 139～141、移開回約 98。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/13](../13-硬體盤點-2026-12-01.md)、[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) 第九節、[docs/24](../24-周邊收尾-2026-12-05.md) 第二節 |

### SENS-05 stk3310 runtime PM 與喚醒後第一筆距離是 0

| 項目 | 內容 |
| --- | --- |
| 症狀 | 感測器常開耗電；加上 runtime PM 後，先讀光感再讀距離時第一筆距離是 0（r15 連續 3 次）。 |
| 根因 | 驅動沒有 runtime PM。這顆晶片（ID 0x52）的實際轉換時間約為規格表積分時間的 16 倍：ALS 執行中再開 PS，約 90 ms 才設 PS data ready，原本只等「兩個週期＋20 ms」（約 22 ms）。 |
| 解法 | 0197：runtime PM，只在讀取時開對應量測，自動 suspend 2 秒，啟用後輪詢 FLAG 的 data-ready；2026-12-05（r16）把等待改成「32 個名目週期＋150 ms」。7.4 遷移時上游 `stk3310.c` 加了 chip_info 與 STK36C61（+203 行），但上游仍沒有 runtime PM，補丁改用 7.4 新的 `chan->address` 寫法重寫。 |
| 補丁／套件 | 0197（7.3 系列，7.4 重寫後沿用），kernel 7.3.7-r16 |
| 上游查證 | 以 i2c 直接輪詢 FLAG 量測轉換時間；v7.4 `stk3310.c`（無 runtime PM）。 |
| 驗證 | r16 第一筆距離不再是 0；7.4 上光感、距離有讀值。同時更正 docs/13：0x52 **會**設 ALS data ready，但 ALS 資料恆 0（見 SENS-06）。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) 第二、六、七節、[docs/27](../27-Linux7.4遷移評估-2026-12-06.md) 第二、五節 |

### SENS-06 光感讀值恆 0 → 實際光感是 0x39 的 TSL2591 相容晶片

| 項目 | 內容 |
| --- | --- |
| 症狀 | stk3310 illuminance 恆 0，手電筒照射也是 0；dmesg `new unknown chip id: 0x52`（主線最接近的是 STK3335 0x51）。STATE=0x03（ALS 已啟用），積分 190 ms、增益最大仍 0；i2c 輪詢 FLAG 時 ALS data ready 會設起但資料仍 0。 |
| 根因 | 光感不是 STK3332 內建的。原廠 SCP 韌體（`scp1`）字串：`MEMS_Driver/alsps/stk3332.c`（只有 PS 函式）、`tsl2560.c`（`tsl2560 atime: %d, again: %d`、`lux %d`）、`alsps_separate.c`。0x47 的 STK3332 只負責距離。`i2cdetect -r` 掃 I2C 2 有 0x0c、0x47、0x2c、0x38、0x39。0x39：0x91＝0x01、0x92＝0x52，0x90 區塊鏡射到 0xB0；以 TSL2591 方式（命令位元組 0xA0｜reg）操作，CONTROL（0x01）bit 5:4 增益、bit 2:0 積分時間，STATUS 0x13，CH0／CH1 在 0x14～0x17；計數符合 TSL2591 增益比（1／25／428／9876）；背光最亮與關閉讀值相同（螢幕光不漏入）。 |
| 解法 | 0201：tsl2591 ID 不是 0x50 時印提示後繼續（同 stk3310 對未知 ID 的做法），讓 `amstaos,tsl2591` 當相容 fallback；0202：begonia DT `light-sensor@39`、`compatible = "amstaos,tsl2591"`，中斷腳未知改輪詢；`CONFIG_TSL2591=m`；device 7-r17 的 `99-begonia-iio-sensor-proxy.rules` 讓 stk3310 只標 `iio-poll-proximity`。 |
| 補丁／套件 | 0201、0202（7.3 系列），kernel 7.3.7-r17（pmaports `59e206f4d2`）、device 7-r17（`e4496ec231`）；kernel 樹 `610cea6ad6`、`029362876c`（備份分支 `backup-pre-tsl2591-20261205`）；匯出 `pmaports-patches/linux-7.3/0014`、`0015`。 |
| 上游查證 | Linux 7.3 `drivers/iio/light` 與 bindings（沒有 TSL2540／TSL2560 類驅動）；tsl2591 到 7.3 的歷史；mt6785-mainline；pmaports iio-sensor-proxy 規則；原廠 SCP 韌體字串。 |
| 驗證 | r17：`tsl2591 2-0039: Unknown device ID 0x52, assuming TSL2591 compatible`，IIO 名稱 `tsl2591`、`IIO_SENSOR_PROXY_TYPE=iio-poll-als`；`monitor-sensor --light` 0.03～0.07 lux（深夜室內）；閒置時 runtime PM suspended。到場（2026-12-05 23:20～23:24）：遮住、關燈降到 0；手電筒靠近 c0 從 5～10 升到 94～110（3.9～5.0 lux），移開回原值。 |
| 狀態 | 已解決（絕對值未校正，見 SENS-07） |
| 原始紀錄 | [docs/13](../13-硬體盤點-2026-12-01.md)、[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) 第六、九、十節 |

### SENS-07 光感絕對值偏低、中斷腳未知

| 項目 | 內容 |
| --- | --- |
| 症狀 | 日光燈室內只有 0.1～0.4 lux（實際應數百 lux），5 公分手電筒約 5 lux。 |
| 根因 | 暫存器解讀與驅動換算正確（i2c 輪詢 AVALID：積分時間 0 為 0.11 s、5 為 0.60 s，與 TSL2591 100／600 ms 一致；增益比一致）。推測感測器收到的光少（油墨或開孔衰減，或晶片感光面積較小），未確認。原廠係數在 SCP 韌體 `tsl2560.c`，未取出。 |
| 解法 | 未加校正係數。2026-12-05 使用者表示光感校正不用做。中斷腳位置未知，用輪詢，不影響 iio-sensor-proxy。 |
| 補丁／套件 | — |
| 上游查證 | 原廠 SCP 韌體。 |
| 驗證 | — |
| 狀態 | 使用者決定不做（校正）；中斷腳：未解決 |
| 原始紀錄 | [docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) 第九、十節、[docs/24](../24-周邊收尾-2026-12-05.md) 開頭 |

### SENS-08 磁力計 AK09918 scale 錯 1.5 倍

| 項目 | 內容 |
| --- | --- |
| 症狀 | 靜置 (22, -102, -1397) × 0.002244 G ≈ 3.1 G，遠大於地磁（0.25～0.65 G）；三軸 scale 都是 0.002244 G/LSB。 |
| 根因 | `ak8975` 驅動對 AK09918 沿用 AK09912 流程讀 fuse ROM 的 ASA，讀回 0xFF，數值被放大約 1.5 倍；AK09918 沒有 fuse ROM，應為 0.15 µT/LSB。 |
| 解法 | 0208：固定 0.15 µT/LSB，`in_magn_*_scale` = 0.0015。AK09916 未改（是否同樣情況未確認）。 |
| 補丁／套件 | 0208（7.3 系列），kernel 7.3.7-r18 |
| 上游查證 | 上游到 2026-09 的 commit 沒有修正；AKM 的 AliOS 驅動固定 0.15 µT/LSB。 |
| 驗證 | 平放轉一圈：水平分量半徑 24～40 µT（與台灣地磁相符）；docs/29 校正時三軸範圍 660～675 LSB ≈ 半徑 50 µT。 |
| 狀態 | 已解決（AK09916 未確認） |
| 原始紀錄 | [docs/13](../13-硬體盤點-2026-12-01.md)、[docs/24](../24-周邊收尾-2026-12-05.md) 第二節 |

### SENS-09 磁力計 mount-matrix（`ak8975: mounting matrix not found`）與固定偏移

| 項目 | 內容 |
| --- | --- |
| 症狀 | dmesg `ak8975 1-000c: mounting matrix not found`；IIO 名稱是 `2-000c` 而不是晶片名；z 軸有約 -200 µT 偏移。docs/15 時判為「不修（要實測方向才能填）」。 |
| 根因 | DT 沒寫磁力計方向。stock dtbo 與原廠 kernel（AgentFabulous/begonia `78b3211b`）都沒有磁力計節點，原廠由 SCP 感測器中樞（`scp1`，有 `akm09918` 驅動與 `invalid direction` 字串）處理方向；vendor `libsensor_custom.so` 只有感測器清單、`sensors.mt6785.so` 無軸向設定，只能實測。偏移來自機內磁鐵（硬鐵干擾）。 |
| 解法 | 0220：`mount-matrix = "0","-1","0", "1","0","0", "0","0","1"`（device X = -chip Y、device Y = chip X、device Z = chip Z；IIO 慣例列＝裝置軸；加速度計是反方向旋轉 `0,1,0;-1,0,0`）。硬鐵偏移不處理，指南針 app 需自行校正。 |
| 補丁／套件 | 0220（7.4 系列）；kernel `begonia-7.4` `3fd651dfc7`、`b47c765efb`（cherry-pick 到 `begonia-7.3` `a48229fd5b`、`a2510448c6`）；pmaports `begonia-7.4` `78433e6fc7`（7.4_rc5-r1），repo `pmaports-patches/linux-7.4/0026-…`。7.3 套件沒有加入。 |
| 上游查證 | 原廠 dtbo、原廠 kernel、vendor HAL 函式庫（皆無方向資料）。 |
| 驗證 | 使用者在場，`magtest.sh` 讀 `in_magn_*_raw`（約 18 Hz）：先 45 秒全方向轉動做硬鐵校正（偏移 (22.5, -53, -1178)），再以另一支手機指南針定向，三姿勢各靜置 5 秒取平均：朝上朝北 (20.7, 6.9, -16.1)、朝上朝東 (-5.0, 36.0, -16.6)、朝下朝北 (30.1, 5.7, 16.9) µT。先只換 dtb 測試，頂端朝西時北方在頂端順時針 92°（預期 90°）。r1 實機訊息消失，warn＋err 20 行，`running`。紀錄 `local/logs/mag20261208/`；換裝前備份 `local/backups/boot-7.4rc5-r0-d25-20261208.img`（`bac097e1…`）、測試 dtb 版 `…-magtest-20261208.img`（`696d357e…`）。 |
| 狀態 | 已解決（7.4）；約 260 µT 固定偏移與無自動校正：未解決（記錄） |
| 原始紀錄 | [docs/13](../13-硬體盤點-2026-12-01.md)、[docs/15](../15-dmesg清查-2026-12-01.md)「不修」、[docs/16](../16-交接-2026-12-02.md)、[docs/29](../29-Linux7.4上機測試-2026-12-07.md)「dmesg『DT 沒寫』逐項對照原廠」「磁力計 mount-matrix 實測」 |

### SENS-10 I2C 匯流排 2 上未認領的 0x2c、0x38

| 項目 | 內容 |
| --- | --- |
| 症狀 | `i2cdetect` 在 I2C 2 看到沒有驅動的 0x2c、0x38。 |
| 根因 | 0x2c 是 ADUX1050 電容式 SAR 感測器（暫存器 0 讀回 0x50 0xA1；原廠 SCP 韌體有 `MEMS_Driver/sar/adux1050.c`），用途是靠近人體時降低數據機發射功率。0x38 位元組讀取全部無回應（`XX`），無法辨識；SCP 韌體另有 `tmd2750`（ams 距離／光感，自動偵測用），可能是另一種料號的替代料位置（未確認）。 |
| 解法 | 0x2c 不寫驅動（隨數據機一併不做，見 [NOT-SUPPORTED.md](NOT-SUPPORTED.md) 的 NS-01）；0x38 無處理。 |
| 補丁／套件 | — |
| 上游查證 | 上游只有 ADUX1020，沒有 ADUX1050。 |
| 驗證 | 讀暫存器辨識 0x2c。 |
| 狀態 | 0x2c：使用者決定不做；0x38：未解決（未確認） |
| 原始紀錄 | [docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) 第十節、[docs/24](../24-周邊收尾-2026-12-05.md) 第六節 |

### SENS-11 紅外線發射

| 項目 | 內容 |
| --- | --- |
| 症狀 | 原本沒有紅外線發射裝置。 |
| 根因 | DT 未描述。 |
| 解法 | 0025（7.1 系列）DT 接上主線 `pwm-ir-tx`。 |
| 補丁／套件 | 0025（7.1 系列編號） |
| 上游查證 | 文件未記載。 |
| 驗證 | `ir-ctl` 連續發送 NEC 碼，使用者以相機確認發射孔閃光。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/13](../13-硬體盤點-2026-12-01.md)「可用」表 |

### SENS-12 通知燈與閃光燈

| 項目 | 內容 |
| --- | --- |
| 症狀 | 原本沒有 LED 裝置。 |
| 根因 | `CONFIG_LEDS_MT6360` 未開。 |
| 解法 | 開 `CONFIG_LEDS_MT6360`（主線 `leds-mt6360`）。 |
| 補丁／套件 | kernel config |
| 上游查證 | 主線驅動。 |
| 驗證 | 通知燈可亮滅；兩顆閃光燈手電筒模式（1/15）與 strobe（50 mA、192 ms）使用者確認都亮。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/13](../13-硬體盤點-2026-12-01.md)「可用」表 |

### SENS-13 溫度感測讀值

這裡只記「讀得到什麼、讀值多少」；trip、降頻、停充等溫控行為與各補丁的細節寫在[電源／溫控頁](POWER.md)。

| 項目 | 內容 |
| --- | --- |
| 症狀 | 原本沒有任何溫度感測；之後陸續補上 SoC、NTC、PMIC、充電晶片與電池溫度。 |
| 根因 | 各來源缺 DT 節點或驅動（LVTS 缺 DT 與 `.ops`；MT6785 AUXADC 沒有 binding／節點；MT6359 PMIC 溫度上游沒有驅動；MT6360 TEMP_JC 換算與原廠不同；電池 NTC 沒接到 power_supply）。 |
| 解法 | LVTS：0024＋0026（7.1 系列），7.1-r21 補 `.ops`。NTC：0203／0204 MT6785 AUXADC（相容 `mt6765`）、0207 五個 zone（`ap-ntc-thermal`、`pa-ntc-thermal`、`bl-ntc-thermal`、`charger-thermal`、`connsys-thermal`）。0205 MT6360 TEMP_JC 照原廠公式 `(raw×105−8000)/100`。0206 WMT 溫度查詢失敗時回錯誤、不回假值。0211～0213 MT6359 PMIC 溫度（依賴未合併的 Roman Vivchar mt6323 v2 系列）。電池 NTC 以上游 `generic-adc-thermal` 換算（7.3.7-r6）。 |
| 補丁／套件 | 見上（7.1／7.3 系列編號） |
| 上游查證 | mt6785-mainline LVTS、原廠 `mtk_lvts_tc.c`、上游 `ncpXXwf104` 表、原廠 `mtk_pmic_efuse.c`、原廠 `volttotemp()`。 |
| 驗證 | LVTS：7.1-r21 開機 8 個 zone 43～47 °C。r18：ap 41.1、pa 38.3、bl 36.3、charger 42、connsys 41 °C。r19：pmic 48.3、vcore 48.1、vproc 48.1、vgpu 47.6 °C（同時 LVTS cpu-little0 48.7、gpu0 46.2 °C）。電池 39.8 °C。7.4_rc5-r0 回歸：溫度區 19 個，與 7.3.7-r21 相同。 |
| 狀態 | 已解決（讀值）；機身握持溫度沒有感測器，見[電源／溫控頁](POWER.md) |
| 原始紀錄 | [docs/13](../13-硬體盤點-2026-12-01.md)「溫度感測的修正過程」、[docs/14](../14-已知問題第二輪-2026-12-01.md)「溫度」、[docs/24](../24-周邊收尾-2026-12-05.md) 第一節、[docs/29](../29-Linux7.4上機測試-2026-12-07.md) 回歸表 |

## 試過但不採用的做法

- **用「重載震動模組」測輸入裝置熱插拔**：震動裝置由觸覺回饋另外開啟，不走 udev 熱插拔，測不到東西。改用「重啟 keyd 重建虛擬輸入裝置」（[docs/26](../26-Z01R修正比對-2026-12-06.md) 第三節）。
- **用 `/sys/class/graphics/fb0/blank` 重現觸控 `slot N` 警告**：fb0 blank 關開不會讓觸控重新啟動（SPI 中斷數不變），r1 的 3 次 fb0 blank 測試其實沒測到這條路徑；要用 `xset dpms force off/on`（[docs/29](../29-Linux7.4上機測試-2026-12-07.md)）。
- **busybox acpid 處理電源鍵**：只能旁聽，核心會先對按鍵自動 unblank，按電源鍵時螢幕先被點亮再被腳本關掉；改用會獨占輸入裝置的 keyd（[docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)）。
- **Alpine `rot8` 做 Xfce 自動旋轉**：不吃 DT mount-matrix、要寫死 `iio:deviceN`、每 500 ms 輪詢讓 bmi160 runtime PM 一直醒著；改用 iio-sensor-proxy（[docs/26](../26-Z01R修正比對-2026-12-06.md)）。

## 未解決與待確認

- 光感絕對值偏低 2～3 個數量級，沒有校正係數（使用者決定不做）；TSL2591 中斷腳位置未知（SENS-07）。
- 磁力計約 260 µT 固定偏移，系統沒有自動校正；iio-sensor-proxy 不支援 IIO 磁力計（No compass）（SENS-01、SENS-09）。
- AK09916 是否也沒有 fuse ROM：未確認（SENS-08）。
- I2C 2 的 0x38 晶片未識別（SENS-10）。
- 陀螺儀只做過靜置讀值，轉動實測文件未記載（SENS-02）。
- 音量鍵按鍵事件的獨立實測文件未記載（KEY-01）。
- 0220（磁力計 mount-matrix）、0221、0222（觸控中斷順序）只在 7.3 kernel 樹（`wt-73`），7.3 套件沒有打包；7.3 已不是主線開發目標（[docs/29](../29-Linux7.4上機測試-2026-12-07.md)）。
- 觸控 `slot N` 警告原本就是偶發，r2 修正後日常繼續觀察（TOUCH-03）。

## 接手提示

- **ssh 下測感測器**：`monitor-sensor` 會被 polkit 拒絕；要在本機工作階段，或用 root 直接讀 `/sys/bus/iio/devices/*/in_*`。新裝 iio-sensor-proxy 後先 `udevadm trigger -s iio -c add`。
- **只換 dtb 測 DT 參數**：測試 dtb 要放 `/boot/dtbs/mediatek/` 再跑 mkinitfs，放 `/boot` 根目錄會被 boot-deploy 覆蓋（[docs/29](../29-Linux7.4上機測試-2026-12-07.md)）。換前先備份 boot 分割區。
- **mount-matrix 怎麼量**：加速度計用 iio-sensor-proxy 的方向名稱（normal／right-up／left-up／bottom-up／face-up）逐一對照；磁力計先全方向轉動做硬鐵校正，再用另一支手機的指南針定向三個姿勢（SENS-09 的流程與 `magtest.sh`）。
- **觸控測試**：用 DPMS（`xset dpms force off/on`）觸發觸控韌體重新上傳，觀察 `/proc/interrupts` 的 SPI 中斷數（每次約 +73）；`evtest` 或 `device-files/touchlog.py` 錄座標。
- **原廠沒有感測器晶片驅動**：光感、距離、磁力計、SAR 在原廠都由 SCP 韌體處理，DT 參數（門檻、方向、係數）只能從 `scp1` 字串找線索或實測；依 AGENTS.md 第 11 條，原廠只當硬體行為參考。
- **未知晶片 ID**：stk3310 與 tsl2591 都採「未知 ID 印提示後繼續」的做法；未來換料機（例如 0x38 若是 tmd2750）可能要另外處理。
- 建議下一步：若要讓指南針可用，需要使用者空間的磁力計校正（iio-sensor-proxy 目前不支援 IIO 磁力計）；若要光感絕對值正確，需要照度計在同位置比對。
