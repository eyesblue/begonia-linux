# Wi-Fi 整合可行性調查（2026-11-30）

## 結論

Redmi Note 8 Pro 內建 Wi-Fi（MT6785 CONNSYS，搭配 MT6631 RF）**目前沒有任何上游或 Nura 的實作**，
無法用「加入既有套件」的方式整合。可行路線有兩條，需要先決定方向。

## 已搜尋的來源

| 來源 | 結果 |
|---|---|
| Nura pmaports `main`（`499ee5fd9c3a`）`device/testing/device-xiaomi-begonia` | 相依只有觸控韌體、kernel、Panfrost；沒有 Wi-Fi 相關套件或模組 |
| `firmware-xiaomi-begonia`（`mt6785-mainline/firmware`，commit `d62a654f`） | 只有 Novatek 觸控韌體兩個檔案，沒有 CONNSYS／WMT 韌體 |
| `mt6785-mainline/linux` 分支 `6.16`（tag `6.16.4-r0`）與 `7.1`（tag `7.1-r0`） | commit 標題中沒有 Wi-Fi／WLAN／CONNSYS／WMT／BT 相關項目 |
| kernel 設定 `config-postmarketos-mediatek-mt6785.aarch64` | `CONFIG_WLAN=y`、`CFG80211=m`、`MAC80211=m`、`BT=m`，但沒有啟用任何 Wi-Fi 晶片驅動（含 USB Wi-Fi） |
| pmaports 全樹搜尋 `wmt_launcher`、`connsys`、`conninfra`、`gen4m`、`mt66xx` | 只出現在 `device/archived` 下兩台舊的 downstream kernel 裝置 |
| postmarketOS wiki begonia 頁 | `status_wifi = N`，附註為「技術上可行」；`status_otg = Y` |
| 網路搜尋（mainline MediaTek 手機 CONNSYS） | 未找到 MT6785 的上游驅動；有 MT6768、MT6572 的社群 out-of-tree 移植，以及 2026-11 phone-devel 上 MT6878 的上游設計討論 |
| lore.kernel.org | 自動化查詢被拒（403），**郵件列表尚未確認**，需手動查 linux-mediatek／linux-wireless／phone-devel |

## 路線 A：USB OTG Wi-Fi（短期、符合上游優先）

在 kernel 設定啟用 mainline 既有的 USB Wi-Fi 驅動（例如 `mt76` 的 USB 驅動、`rtw88` USB、`rtl8xxxu`），
並加入對應的 `linux-firmware` 子套件。只需要調整設定與相依（第二優先），不用寫新程式。
需要一支 Linux 支援的 USB Wi-Fi 網卡與 OTG 轉接頭。

## 路線 B：內建 Wi-Fi（長期、大型工作）

需要 CONNSYS 電源／時脈、WMT 或 conninfra 控制層、EMI 記憶體保留區、韌體載入，以及 Wi-Fi MAC 驅動。
上游沒有現成框架；可參考的只有社群的 MT6768 connsys 前移植、MT6572 out-of-tree 專案，
以及 phone-devel 上 MT6878 的設計討論。依 `AGENTS.md` 第 12 條，原廠驅動只能當硬體行為參考。
開始前應先向 mt6785-mainline 維護者與 phone-devel 確認是否已有進行中的工作，避免重複實作。

## 參考

- [postmarketOS wiki：xiaomi-begonia](https://wiki.postmarketos.org/wiki/Xiaomi_Redmi_Note_8_Pro_(xiaomi-begonia))
- [mt6785-mainline/linux](https://gitlab.postmarketos.org/mt6785-mainline/linux)
- [phone-devel：MT6878 CONNAC2 整合 Wi-Fi／BT 上游討論](http://www.mail-archive.com/phone-devel@vger.kernel.org/msg01466.html)
- [mt6768-mainline（含 connsys 前移植）](https://github.com/mt6768-mainline)
- [buddyjojo/mt6572-connsys-modules](https://github.com/buddyjojo/mt6572-connsys-modules)
