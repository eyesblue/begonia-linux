# 移植文件索引

[回首頁](../../README.zh-TW.md)

本目錄把 Redmi Note 8 Pro（begonia，MT6785）移植過程中遇到的**每一個問題**整理成依子系統分類的頁面。每個問題都有固定欄位：症狀、根因、解法、補丁／套件、上游查證、驗證、狀態、原始紀錄連結。

## 從哪裡開始讀

| 你是誰 | 先讀 |
| --- | --- |
| 要接手移植的人或 AI | [AI-HANDOFF.md](AI-HANDOFF.md) → [HISTORY.md](HISTORY.md) → 相關子系統頁 |
| 想知道某個功能為什麼這樣做 | 下表找子系統頁，用「現況一覽」找到對應問題代碼 |
| 想知道還有什麼沒做完 | [NOT-SUPPORTED.md](NOT-SUPPORTED.md) 的「全專案未解決與待確認清單」 |
| 要自己建置或發布 | [../BUILD.md](../BUILD.md)、[../RELEASE.md](../RELEASE.md)、[BUILD-ENV.md](BUILD-ENV.md) |

## 子系統頁

| 頁面 | 代碼 | 內容 |
| --- | --- | --- |
| [BUILD-ENV.md](BUILD-ENV.md) | ENV | 開發 VM、pmbootstrap、kernel 建置注意事項、刷機、救援、進 fastboot、除錯與測試陷阱 |
| [KERNEL-MIGRATION.md](KERNEL-MIGRATION.md) | KMIG | 6.16 → 7.1 → 7.3 → 7.4-rc5 每次 rebase 的衝突與處理、補丁來源、kconfig |
| [HISTORY.md](HISTORY.md) | — | 依日期排列的 kernel／device 套件版本時間線 |
| [BOOT.md](BOOT.md) | BOOT | bootloader、開機黑屏、LK splash、看門狗與自行重開、pstore、關機、關機充電 |
| [DISPLAY.md](DISPLAY.md) | DISP | 面板、背光、開機亮度、DRM、GPU、DPMS、console 熄屏 |
| [CONNECTIVITY.md](CONNECTIVITY.md) | WIFI、BT、NET | Wi-Fi（WMT／gen4m）、藍牙、NetworkManager、DNS |
| [USB-STORAGE.md](USB-STORAGE.md) | USB、STOR | USB 裝置模式、OTG、擴充座、microSD、UFS |
| [POWER.md](POWER.md) | BAT、CHG、THERM、PM | 電量、充電、溫控、PMIC 電源、cpuidle、休眠、省電、事件量 |
| [AUDIO.md](AUDIO.md) | AUD | AFE、MT6359、TFA9874、耳機、麥克風、UCM、PulseAudio |
| [INPUT-SENSORS.md](INPUT-SENSORS.md) | TOUCH、KEY、SENS | 觸控、按鍵、加速度、磁力、距離、光感、IR、LED、震動 |
| [USERSPACE.md](USERSPACE.md) | UI | buffyboard、console、keyd、Xfce、onboard、自寫機制清查 |
| [NOT-SUPPORTED.md](NOT-SUPPORTED.md) | NS | 不支援與決定不做的項目、全專案未解決清單 |
| [AI-HANDOFF.md](AI-HANDOFF.md) | — | 給接手者的技術交接：環境、規則、現況、下一步 |

## 原始開發紀錄

`docs/01`～`docs/29` 是開發當時逐日寫下的原始紀錄（繁體中文），包含完整的指令輸出與推論過程。子系統頁的每個問題都連回這些紀錄。兩者衝突時，以子系統頁為準（子系統頁已依較新的紀錄更正）。

| 編號 | 主題 |
| --- | --- |
| [01](../01-開發環境-UTM-Ubuntu-VM.md) | 開發環境（UTM Ubuntu VM） |
| [02](../02-WiFi整合可行性調查.md) | Wi-Fi 整合可行性調查 |
| [03](../03-WiFi與OTG最小整合-2026-11-30.md) | Wi-Fi 與 OTG 最小整合 |
| [04](../04-從Linux重開進fastboot調查-2026-11-30.md) | 從 Linux 重開進 fastboot |
| [05](../05-Linux7.4移植評估-2026-11-30.md) | Linux 7.4 移植評估（早期） |
| [06](../06-Linux7.1移植與Wi-Fi-2026-12-01.md) | Linux 7.1 移植與 Wi-Fi |
| [07](../07-console電源鍵熄屏字型-2026-12-01.md) | Console 電源鍵、熄屏、字型 |
| [08](../08-電池電量-2026-12-01.md) | 電池電量 |
| [09](../09-充電電流-2026-12-01.md) | 充電電流 |
| [10](../10-藍牙-2026-12-01.md) | 藍牙 |
| [11](../11-已知問題修正-2026-12-01.md) | 已知問題修正 |
| [12](../12-自寫機制清查-2026-12-01.md) | 自寫機制清查 |
| [13](../13-硬體盤點-2026-12-01.md) | 硬體盤點 |
| [14](../14-已知問題第二輪-2026-12-01.md) | 已知問題第二輪 |
| [15](../15-dmesg清查-2026-12-01.md) | dmesg 清查 |
| [16](../16-交接-2026-12-02.md) | 交接（7.1 時期） |
| [17](../17-參考原廠補齊硬體-2026-12-02.md) | 參考原廠補齊硬體 |
| [18](../18-Linux7.3-rebase-2026-12-03.md) | Linux 7.3 rebase |
| [19](../19-音效UCM-2026-12-03.md) | 音效 UCM |
| [20](../20-開機黑屏-2026-12-03.md) | 開機黑屏 |
| [21](../21-影片硬體解碼評估-2026-12-04.md) | 影片硬體解碼評估 |
| [22](../22-與Z01R共用使用者空間評估-2026-12-04.md) | 與 Z01R 共用使用者空間評估 |
| [23](../23-熄屏省電與開機訊息清理-2026-12-05.md) | 熄屏省電與開機訊息清理 |
| [24](../24-周邊收尾-2026-12-05.md) | 周邊收尾 |
| [25](../25-關機充電調查-2026-12-06.md) | 關機充電調查 |
| [26](../26-Z01R修正比對-2026-12-06.md) | Z01R 修正比對 |
| [27](../27-Linux7.4遷移評估-2026-12-06.md) | Linux 7.4 遷移評估 |
| [28](../28-開機亮度-2026-12-07.md) | 開機亮度 |
| [29](../29-Linux7.4上機測試-2026-12-07.md) | Linux 7.4 上機測試、觸控修正、發布前檢查 |
