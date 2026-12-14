# 安裝預製映像

[English](INSTALL.en.md) · [回首頁](../README.zh-TW.md)

> [!WARNING]
> 這是測試用映像，系統可能存在錯誤。刷寫會**清除手機內部 `userdata` 的所有資料**（Android 的 App 與照片等）。請先備份。使用本映像造成的任何損失，專案作者概不負責。

本頁說明如何把 GitHub Release 上的預製映像刷進 Redmi Note 8 Pro（begonia）。要自己從原始碼建置，請看 [BUILD.md](BUILD.md)。

## 1. 需要的東西

| 項目 | 說明 |
| --- | --- |
| 手機 | Xiaomi Redmi Note 8 Pro（begonia，MT6785／Helio G90T），**bootloader 已解鎖**（用小米官方 Mi Unlock） |
| 電腦 | 已安裝 Android Platform Tools（`fastboot`）的 Linux、macOS 或 Windows |
| 線材 | 可傳資料的 USB-C 線 |
| 映像 | 同一個 Release 的 `boot.img`、`rootfs.img`（依面板選 csot 或 tianma）、`vbmeta-disabled.img`、`SHA256SUMS` |

## 2. 先備份（強烈建議）

刷寫前，先用 Android 端工具或 SP Flash Tool 備份下列分割區。日後要回到 Android，或手機的校正資料（IMEI、Wi-Fi／藍牙位址、感測器校正）出問題時都需要它們：

- `boot`、`vbmeta`、`userdata`
- 校正資料：`nvram`、`nvdata`、`nvcfg`、`persist`、`proinfo`、`protect1`、`protect2`

本專案只會刷 `vbmeta`、`boot`、`userdata` 三個分割區，不會動校正資料分割區。

## 3. 選擇面板版本

Redmi Note 8 Pro 有兩種螢幕面板：**CSOT** 與 **Tianma（天馬）**，兩者的 Device Tree 不同。

| 版本 | 測試狀態 | 檔案 |
| --- | --- | --- |
| CSOT | 已在實機完整測試 | `begonia-csot-boot.img`、`begonia-csot-rootfs.img` |
| Tianma | 有映像，**沒有實機測試**（開發者手上沒有 Tianma 機） | `begonia-tianma-boot.img`、`begonia-tianma-rootfs.img` |

從外觀無法分辨面板。專案目前**沒有確認過**的辨認方法；建議先刷 CSOT 版。若開機後螢幕一直全黑：

1. 手機仍可能正常開機，可以接 USB 線用 SSH 確認（見第 6 節）。
2. 長按「電源＋音量下」回到 fastboot，改刷 Tianma 版的 `boot.img` 與 `rootfs.img`。
3. 若你確認了自己的面板型號或辨認方法，歡迎開 issue 告訴我們。

## 4. 核對檔案

在下載目錄執行：

```sh
sha256sum -c SHA256SUMS          # Linux
shasum -a 256 -c SHA256SUMS      # macOS
```

每個檔案都要顯示 `OK`。有任何一個不符，請重新下載，不要刷寫。

## 5. 刷寫

1. 手機關機，按住「**電源＋音量下**」直到出現 FASTBOOT 畫面，接上電腦。
2. 確認電腦看得到手機：

   ```sh
   fastboot devices
   fastboot getvar product
   ```

   確認回報 `product: begonia`（2026-12-09 實測）。若是其他值，代表不是 Redmi Note 8 Pro，請停止。`fastboot flash` 本身**不會**檢查機型。
3. 依序刷入（以 CSOT 版為例）：

   ```sh
   fastboot flash vbmeta vbmeta-disabled.img
   fastboot flash boot begonia-csot-boot.img
   fastboot erase userdata
   fastboot flash userdata begonia-csot-rootfs.img
   fastboot reboot
   ```

注意事項：

- **vbmeta 一定要刷**。不刷停用驗證的 vbmeta，手機會在 Redmi 標誌處重開機。
- 這台手機的 bootloader **不支援 `fastboot boot`**（從記憶體開機），會回報 `Booting FAILED`、停在標誌畫面。一定要用 `fastboot flash boot`。
- 第一次開機時，系統會自動把根檔案系統擴展到整個 `userdata`（依手機實際容量，64／128 GB 等版本都適用），需要多等一會兒。登入後可用 `df -h /` 確認：大小應接近 `userdata` 容量，而不是映像的 2.7G。若仍是 2.7G，請回報問題。

## 6. 首次登入

| 項目 | 值 |
| --- | --- |
| 帳號 | **`user`** |
| 密碼 | **`00000000`**（八個數字 0） |
| 主機名稱 | `begonia` |

- **手機上**：開機後出現文字主控台與螢幕鍵盤（buffyboard），直接觸控輸入帳號密碼。
- **USB SSH**：接上電腦，電腦會出現一張 USB 網卡，執行 `ssh user@172.16.42.1`。
- **Wi-Fi SSH**：在手機上連好 Wi-Fi 後，`ssh user@<手機 IP>`。

SSH 預設開啟，**登入後請立刻執行 `passwd` 改掉預設密碼**。

## 7. 連上網路

```sh
nmcli device wifi list
nmcli device wifi connect "<SSID>" --ask
```

或用文字選單：`nmtui`。

## 8. 開機後的常用操作

| 操作 | 方法 |
| --- | --- |
| 熄屏／亮屏 | 短按電源鍵 |
| 關機 | 長按電源鍵 4 秒，或 `sudo poweroff` |
| 重開進 fastboot | `sudo reboot-bootloader` |
| 更新系統 | `sudo apk update && sudo apk upgrade`（需先設定 `@begonia` 套件庫，見 [PACKAGES.md](PACKAGES.md)） |
| 關機充電 | 關機狀態插上充電器，畫面顯示 `Charging NN%`，10 秒後熄屏；短按電源鍵重新顯示電量，按住電源鍵約 2 秒正常開機，拔掉充電器會關機 |

### 從 SSH 或遠端桌面播放沒有聲音

預設帳號**不在 `audio` 群組**，這和 postmarketOS 上游相同（上游在 2026-06 以安全為由把 `audio`、`video` 從預設群組移除，[MR 8803](https://gitlab.postmarketos.org/postmarketOS/pmaports/-/merge_requests/8803)）。音效裝置的存取權改由 systemd-logind 自動發給**正在手機上登入的使用者**：在手機上用文字主控台或 Xfce 登入時，聲音可以直接使用。

沒有人在手機上登入時就沒有這個權限，例如：

- 只從 SSH 登入後播放（`paplay`、`mpv` 等）；
- 用 Xvfb、VNC、RustDesk 這類開機自動啟動、沒有經過登入的無頭桌面；
- 開機後由 systemd 使用者服務在背景播放。

這時 PulseAudio 只會看到虛擬輸出 `auto_null`（`pactl list short sinks`），`aplay -l` 顯示 `no soundcards found`，播放不會出錯但沒有聲音。

需要這種用法時，把帳號加入 `audio` 群組，再**重開機**（或結束這個帳號的所有登入，包括 SSH 與背景服務）讓新群組生效：

```sh
sudo addgroup user audio
sudo reboot
```

代價：這個帳號的任何程式（包括從 SSH 執行的）都能直接使用喇叭與麥克風，不論誰正在用手機。不需要時用 `sudo delgroup user audio` 移除，重開機後恢復預設。

## 9. 回到 Android

進 fastboot，刷回第 2 節備份的原廠 `vbmeta`、`boot`、`userdata`（或用 MIUI 線刷包）。

## 10. 救援

- 新的 `boot.img` 開不了機：進 fastboot（長按「電源＋音量下」），刷回上一版能用的 `boot.img`。
- 不要自行改 kernel 載入位址（`deviceinfo_flash_offset_kernel`）；改過的版本開不了機，見 [移植問題：開機](porting/BOOT.md)。
