# 硬體支援與驗證

[English](HARDWARE.en.md) · [回首頁](../README.zh-TW.md) · [移植文件索引](porting/README.md)

適用：Xiaomi Redmi Note 8 Pro（begonia），SoC MediaTek MT6785（Helio G90T）。
最後更新：kernel `7.4_rc5-r4`、`device-xiaomi-begonia` 7-r26（2026-12-09）。實測機為 **CSOT 面板**。

狀態符號：✅ 可用並已實測 · ⚠️ 部分可用或有已知問題 · ❔ 有驅動但未驗證 · ❌ 不支援 · 🚫 決定不做

## 總表

| 功能 | 晶片 | 匯流排／位址 | 驅動 | 狀態 | 說明 |
| --- | --- | --- | --- | --- | --- |
| 顯示面板（CSOT） | Novatek NT36672A | DSI | mediatek-drm、panel-novatek-nt36672a | ✅ | [DISPLAY](porting/DISPLAY.md) |
| 顯示面板（Tianma） | Novatek NT36672A | DSI | 同上 | ❔ | 沒有 Tianma 機可測；初始化序列與原廠一致 |
| 背光／面板偏壓 | TI LM36274 | i2c-1 0x11 | ti-lmu、lm36274 | ✅ | 開機亮度 1503 |
| GPU | Mali-G76 MC4 | — | panfrost | ✅ | GLES 3.1，kmscube 約 54 fps |
| 觸控 | Novatek NT36672A（TDDI） | SPI1 `spi1.0` | novatek-nvt-ts-spi | ✅ | 最多 5 指；r2 修正中斷順序 |
| 電源鍵、音量鍵 | MT6359／GPIO | — | mtk-pmic-keys、gpio-keys | ✅ | 電源鍵由 keyd 處理 |
| 震動馬達 | — | — | regulator-haptic | ✅ | |
| 加速度計＋陀螺儀 | Bosch BMI120 | SPI0 `spi0.0` | bmi160_spi | ✅ | mount-matrix 已設定 |
| 磁力計 | AKM AK09918 | i2c-2 0x0c | ak8975 | ✅ | mount-matrix 實測（r1） |
| 距離感測 | Sensortek STK3332 | i2c-2 0x47 | stk3310 | ✅ | 只用距離；ALS 讀值恆為 0 |
| 環境光感測 | TSL2591 相容晶片 | i2c-2 0x39 | tsl2591 | ✅ | 中斷腳未知，用輪詢 |
| Wi-Fi | MT6785 CONNSYS | — | 廠商 WMT＋gen4m（`wlan_gen4m`） | ✅ | 2.4／5 GHz；預設省電 |
| 藍牙 | MT6785 CONNSYS | BTIF | btmtk_wmt | ✅ | LE、A2DP 實測；HFP 不做 |
| GPS、FM | CONNSYS | — | 無 | 🚫 | |
| USB 裝置模式 | MT6785 SSUSB | — | mtu3 | ✅ | USB 網路 `172.16.42.1` |
| USB OTG／擴充座 | MT6785 SSUSB | — | xhci-mtk、tcpci_mt6360 | ✅ | 隨身碟、讀卡機、RTL8153、滑鼠、經擴充座充電 |
| microSD | — | MSDC1（mmc0） | mtk-msdc | ✅ | UHS-I SDR104 |
| 內部儲存 | UFS | — | ufshcd-mtk | ✅ | |
| 充電器／Type-C | MT6360 | i2c-4 0x34 | mt6360_charger、tcpci_mt6360 | ✅ | 僅 5 V；0～50 °C 以外停充 |
| 第二充電晶片 | SMB1351 | i2c-8 0x1d | 無 | ❌ | 上游無驅動，9 V 快充不支援 |
| 電池電量 | MT6359 AUXADC | — | generic-adc-battery、adc-battery-helper | ✅ | 由電壓電流推估 |
| 溫度 | LVTS、電池／充電 NTC | — | lvts_thermal、generic-adc-thermal | ✅ | 19 個溫度區；電池 45 °C 降頻 |
| 通知燈 | MT6360 | — | leds-mt6360 | ✅ | |
| 紅外線發射 | — | PWM | pwm-ir-tx | ✅ | |
| 音效 AFE | MT6785 AFE | — | mt6785-mt6359 machine | ✅ | [AUDIO](porting/AUDIO.md) |
| 音效 codec | MT6359 | PWRAP | mt6359、mt6359-accdet | ✅ | 耳機、麥克風（DCC）、耳機偵測 |
| 喇叭功放 | NXP TFA9874 | i2c-0 0x34 | tfa9874 | ✅ | 無喇叭保護演算法 |
| 耳機線控按鍵 | MT6359 accdet | — | mt6359-accdet | ❔ | 已實作，使用者決定不測 |
| NFC | NXP | i2c-3 0x28 | nxp-nci_i2c | ❔ | 驅動有綁定，未用標籤驗證 |
| RTC | MT6359 | — | rtc-mt6397 | ✅ | |
| 看門狗 | TOPRGU | — | mtk_wdt | ✅ | systemd 每 30 秒餵狗 |
| 休眠 | — | PSCI | s2idle | ✅ | deep 不可用（缺 SPM） |
| 關機充電 | — | — | initramfs hook | ✅ | 顯示 `Charging NN%` |
| 相機 | — | — | 無 | 🚫 | |
| 數據機（通話、簡訊、行動數據） | MT6785 modem | — | 無 | 🚫 | |
| 指紋 | — | — | 無 | 🚫 | 需要 TEE |
| APU（AI 加速器） | — | — | 無 | 🚫 | |
| 影片硬體解碼 | VDEC | — | 無 | 🚫 | 評估後決定不做 |

不支援與決定不做的原因見 [NOT-SUPPORTED](porting/NOT-SUPPORTED.md)。

## 7.4_rc5 實機驗證紀錄

自動回歸（開機後經 SSH 檢查，與 7.3.7-r21 對照）：

| 項目 | 結果 |
| --- | --- |
| 開機狀態 | `running`，沒有失敗的服務 |
| 載入模組 | 97 個 |
| Wi-Fi | 已連線，5745 MHz、433 Mbit/s，ping 閘道 0% 遺失 |
| 藍牙 | `hci0 UP RUNNING` |
| 背光 | 1503 |
| 螢幕／GPU | DSI-1 connected、panfrost |
| 感測器 | 9 個 IIO 裝置，加速度、光感、距離、磁力都有讀值 |
| 音效 | UCM HiFi 可用，ALSA 播放與錄音成功 |
| 充電 | mt6360 online，Charging |
| 穩定度 | 每分鐘 SSH 讀 uptime，28 分鐘連續遞增；另有 3 小時連續運作紀錄 |

使用者在場測試：

| 項目 | 方法 | 結果 |
| --- | --- | --- |
| 觸控 | `evtest` 錄 2 分鐘：四角、中央、滑動、多指 | 61 次觸碰，最多 5 指 |
| 觸控（r2） | 持續觸控下 DPMS 關開 12 輪 | 觸控正常，`slot N` 警告 0 次 |
| 喇叭 | -20 dBFS 1 kHz／500 Hz／2 kHz | 三段清楚（兩輪） |
| 耳機 | 插入自動切到耳機、左右聲道 | 正確；拔出切回喇叭 |
| 聽筒（r26） | UCM 選 Earpiece，440 Hz 約 9 秒 | 聲音清楚、音量合理 |
| 熄屏／亮屏 | 電源鍵短按 ×3 | 正常，亮度維持 |
| s2idle | `rtcwake -m freeze -s 15` ×3 | 3/3 成功（約 1.2 秒被 Wi-Fi 喚醒，與 7.3 相同） |
| USB OTG | 隨身碟、讀卡機 | 唯讀掛載讀檔 38／30 MB/s |
| USB-C 擴充座 | Hub＋讀卡機＋RTL8153＋滑鼠＋隨身碟 | 經擴充座充電；有線網路、儲存、滑鼠都正常 |
| SD 卡 | 32 GB SDHC | SDR104，讀 80 MB/s |
| 關機 | `systemctl poweroff` | 正常斷電，長按電源鍵可開回 |
| 磁力計 | 硬鐵校正後對地磁 | 實測 mount-matrix，北方位正確 |

詳細過程見 [docs/29](29-Linux7.4上機測試-2026-12-07.md)。
