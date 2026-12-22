# 39. NetworkManager 熱點（kernel 7.4-r3）— 2026-12-22

## 起因

docs/38 的驅動檢查中發現：begonia 上用 NetworkManager 開不了熱點
（`nmcli dev wifi hotspot`、手機設定畫面的熱點開關都一樣），只能手動在
`ap0` 跑 hostapd。本次修正讓 NetworkManager 的標準熱點流程直接可用。

## 先查過的上游來源

- Linux 主線沒有 gen4m 驅動；主線 cfg80211 驅動的做法是同一個 netdev
  在 station 與 AP 之間切換（`change_virtual_intf`），NetworkManager 也是這樣開熱點。
- 主線 mac80211 驅動的 beacon／probe response 直接使用 hostapd 給的元素，
  不自行重組 RSN／RSNXE。
- pmaports 沒有其他使用 gen4m 的裝置；mt6785-mainline 沒有熱點相關處理。
- gen4m 本身已有需要的程式（`mtk_init_ap_role`、`ReuseRSNIE` 開關、
  PSK-SHA256 的 PMF 處理），所以採最小修改：改設定或補判斷條件，不另寫新機制。

## 找到的五個問題與修正

修正都在 kernel 套件 `linux-postmarketos-mediatek-mt6785` 7.4-r3
（pmaports 652b172bbc，本 repo `pmaports-patches/linux-7.4/0064-…-7.4-r3-hotspot.patch`）。

| 補丁 | 問題 | 修正 |
| --- | --- | --- |
| 0258 | 原廠設定開機就建立 `p2p0` 與 `ap0`，用光 `KAL_P2P_NUM`（2）個名額，`wlan0` 切 AP 時驅動回 -EFAULT（wpa_supplicant 記錄「Failed to set interface 3 to mode 3: -14」） | `CFG_DRIVER_INITIAL_RUNNING_MODE` 由 3（P2P+AP）改為 0（只建 p2p0，gen4m 預設值） |
| 0259 | AP 端 AKM 檢查只接受 PSK 與 SAE，PSK-SHA256 的連線端被拒（status 43） | `rsnParserCheckForRSNCCMPPSK` 也接受 `RSN_AKM_SUITE_PSK_SHA256`（同函式後段本來就有處理） |
| 0260 | WPA2/WPA3 混合模式下，BSS 的 AKM 不是 SAE，驅動自行回覆對方的 SAE commit，wpa_supplicant 收不到，認證逾時 | 認證封包演算法為 SAE 時也轉給使用者空間 |
| 0261 | 有 PMF 時驅動依自己選的單一 AKM 重組 RSN IE，beacon 只廣播 PSK-SHA256，連線端在 4-way 3/4 發現不一致斷線（reason 17） | `ReuseRSNIE` 預設改為開啟，沿用 wpa_supplicant／hostapd 的 RSN IE |
| 0262 | 驅動自組 beacon 時丟掉 RSNXE；WPA2 端報「RSNXE mismatch」斷線，SAE 端因看不到 H2E 而被 AP 拒絕（「indicates support for SAE H2E, but did not use it」） | 保留 hostapd beacon 中的 RSNXE，接在 RSN IE 後面送出（在 RSN IE 原有的長度預算內） |

### 取捨

- 不再有 `ap0`。開熱點時 `wlan0` 會離開原本連的 Wi-Fi，跟一般 Linux 筆電相同。
  `ap0` 原本只給 Android 用，NetworkManager 與設定畫面都用不到，所以沒有少掉可用的功能。
- device 套件的 `NetworkManager-conf.d-mediatek-wifi-unmanaged.conf` 仍列出 `ap0`，
  現在只是無作用；`p2p0` 仍需保持 unmanaged，因此暫不修改該檔。

## 測試（begonia 7.4-r3，客戶端 ZenFone 5Z）

兩支手機都只能經 Wi-Fi 連線，所以在兩邊各跑 `systemd-run` 計時腳本，
熱點開 200 秒後自動關閉並連回家用 Wi-Fi，再讀回紀錄。

| 項目 | 結果 |
| --- | --- |
| `nmcli dev wifi hotspot ifname wlan0` | 成功，AP-ENABLED，10.42.0.1/24，key_mgmt `WPA-PSK WPA-PSK-SHA256 SAE` |
| ZenFone 純 SAE（WPA3） | 連上，4-way 完成，DHCP 10.42.0.174，ping 3–29 ms |
| ZenFone 純 WPA2（pmf disable） | 連上，4-way 完成，DHCP，ping 4–6 ms |
| 關熱點後 `wlan0` 切回 station 連 eyesblue | 正常 |
| dmesg CFI／Oops | 無 |

每個補丁都經實機確認對應的錯誤訊息消失：0258 前「Bad address」，0261 前「IE in 3/4 msg
does not match」，0262 前「RSNXE mismatch」與「did not use H2E」，0260 前 SAE 認證逾時。

### 尚未驗證

- 經 begonia 熱點分享上網（測試時 begonia 沒有其他上游網路，例如 USB 或 OTG 有線網路）。
- 手機設定畫面（Phosh／Plasma）的熱點開關。
- 長時間穩定度、休眠喚醒後的熱點。
- 已交給 ZenFone（sdm845）那邊的對話接手測試。

## 熱點 DNS（2026-12-22 晚，未定案）

ZenFone（z01r）那邊發現：NM 熱點的 dnsmasq 2.93 轉送到 resolved stub（127.0.0.53）時，
上游對 DS／DNSKEY／RRSIG 回 REFUSED，dnsmasq 走 UDP 就不回覆客戶端。客戶端若用
systemd-resolved 且 DNSSEC=allow-downgrade（pmOS 預設），所有查詢都會逾時。
上游方面沒有找到 pmOS、NM、dnsmasq 對應的修正，只有相關回報 Ubuntu LP#1920781。

z01r 的修法是兩個設定檔：`resolved.conf.d` 加 `DNSStubListenerExtra=10.42.0.1`，
`dnsmasq-shared.d` 加 `port=0` 與 `dhcp-option=option:dns-server,0.0.0.0`，讓 resolved 直接回答熱點客戶端。

begonia 上的驗證：

- 熱點端：套用後 dnsmasq 顯示「DNS disabled」，10.42.0.1:53 改由 resolved 監聽，
  DHCP 正常，A 查詢 3 ms 回應，防火牆（`51_hotspot.nft` 已放行 wlan* 的 53／67 埠）不用改。
- 無法驗證的部分：begonia 開熱點時沒有其他上游網路（`ap0` 已移除，又沒接 USB 或 OTG 網路），
  所以「上游回 REFUSED 能否立刻轉回」在 begonia 上測不到。
- **發現副作用**：裝了 `DNSStubListenerExtra=10.42.0.1` 的裝置，連任何 NM 熱點當客戶端時
  （DNS 都是 10.42.0.1），resolved 會回「Configured DNS server loops back to us」，所有查詢立刻失敗。
  resolved 以 freebind 一直監聽這個位址，熱點沒開也一樣。已回報 z01r 那邊改做法，
  begonia 暫不採用，測試用設定已移除。
