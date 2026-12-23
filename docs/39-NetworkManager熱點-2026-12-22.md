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

### 第二版：NM dispatcher（z01r device-asus-z01r 14-r81）

做法：`/usr/lib/NetworkManager/dispatcher.d/` 的腳本在 shared 連線 up／down 時，
寫入或刪除 `/run/systemd/resolved.conf.d/…`（`DNSStubListenerExtra=<熱點位址>`），
再 `try-restart systemd-resolved`；dnsmasq 設定（`port=0`）不變。只放在 `-systemd` 子套件。

begonia 驗證（第 6 頻道，ZenFone r81 當客戶端）：

- 開熱點：dispatcher 記錄「listeners: 10.42.0.1」，resolved 監聽 10.42.0.1:53，dnsmasq「DNS disabled」。
- 關熱點：記錄「listeners: none」，/run 下的設定刪除，10.42.0.1:53 不再有監聽，所以本機當客戶端時不會出現迴圈。
- ZenFone 當客戶端沒有再出現「loops back」。網域名稱解析會失敗（DNSSEC failed-auxiliary），
  原因是 begonia 開熱點時沒有上游網路；有上游時的完整流程由 z01r 在 ZenFone 上驗證過，
  begonia 要等有 OTG 或 USB 網路時再測。
- 測試用檔案已移除，等決定放進 device 套件後再裝。

## 另一個問題：熱點可能開在第 12／13 頻道

begonia 的法規地區是 `00`（world）。核心規則中 2457–2482 MHz 是 PASSIVE-SCAN（不可主動發射），
但 `iw phy` 顯示 gen4m 回報的第 12、13 頻道沒有 no-IR 旗標，最大功率顯示 0 dBm，
看起來驅動的 `mtk_reg_notify` 把頻道旗標清空後，沒有正確套用核心的法規資料。
NetworkManager 依 SSID 從可用頻道中選擇，SSID「BG-HS-test」會選到 2472 MHz（第 13 頻道），
US 地區的裝置（例如 ZenFone）就掃描不到。5 GHz 同樣缺少 no-IR 旗標。
~~暫時的繞法是開熱點時指定 `band bg channel 6`。~~ 已在 7.4-r4 修正（見下節）。

### 修正：kernel 7.4-r4（gen4m 0263）

gen4m 啟用本地法規資料庫（`CFG_SUPPORT_SINGLE_SKU_LOCAL_DB=1`），未設國家碼時套用
`default_regdom_ww`：1–14 頻道與整個 5 GHz 都沒有 NO-IR，功率上限 0。
改成與核心 `net/wireless/reg.c` 的 `world_regdom` 相同的規則（1–11 可發射；12–14 與 5 GHz NO-IR；
52–144 DFS；20 dBm）。有設定國家碼且本地表有該國時，仍用本地表的規則。
pmaports d011a9d7f1，本 repo `pmaports-patches/linux-7.4/0066-…-7.4-r4-world-regdom.patch`。

實機（begonia 接有線網路當上游，ZenFone 當客戶端）：

| 項目 | 結果 |
| --- | --- |
| `iw phy` | 12／13 no IR，14 disabled，36／52／165 no IR（52 另有 radar detection），20 dBm |
| 149 頻道 | 沒有 no IR：begonia 正連著家用基地台（5745 MHz），cfg80211 的 beacon hint 解除限制，與主線行為相同 |
| SSID「BG-HS-test」開熱點 | 由第 13 頻道改為第 11 頻道，ZenFone（US）掃描得到、可連線 |
| 一般 Wi-Fi | eyesblue 5745 MHz，433 Mbit/s，ping 閘道 2–6 ms |

限制：台灣等不在 gen4m 本地表的國家，即使設定國家碼也會沿用 world 規則（5 GHz 不能開熱點）。

### 熱點 DNS 完整流程（有線上游）

| 情況 | ZenFone（resolved 預設 allow-downgrade）連 begonia 熱點 |
| --- | --- |
| 未套用修正 | github.com、dl-cdn.alpinelinux.org、tw.yahoo.com 全部逾時（40 秒），HTTPS 失敗；ping 1.1.1.1 正常 |
| 套用 dispatcher 修正 | 三個網域名稱 0 秒解析，HTTPS 200 |
| 關熱點後 | /run 設定刪除，10.42.0.1:53 不再監聽 |

### 放進套件：device-xiaomi-begonia 7-r41

新增 `device-xiaomi-begonia-systemd` 子套件（`install_if="$pkgname=$pkgver-r$pkgrel systemd"`，
與 `postmarketos-base-ui-systemd` 相同做法；相依 `systemd-resolved`），內含
`/usr/lib/NetworkManager/dispatcher.d/50-begonia-hotspot-dns` 與
`/etc/NetworkManager/dnsmasq-shared.d/50-begonia-hotspot-dns.conf`（內容同 z01r 版，只改名稱）。
OpenRC 沒有 resolved，不會裝到 `port=0` 的設定。pmaports 3199a6651a，本 repo `pmaports-patches/linux-7.4/0067-…`。

這屬於 pmOS 共通問題，較好的歸宿是 `postmarketos-base-ui-systemd`；送上游前先放在各裝置套件。

套件版實測（begonia r41、ZenFone 當客戶端、有線上游）：熱點在第 11 頻道，3 個網域名稱 0–1 秒解析，
HTTPS 200；關熱點後監聽撤除。

## v0.2.0 重建與刷測（2026-12-22 晚）

- 套件庫：89 個套件（kernel 7.4-r4、device 7-r41 含 `-systemd`、xf86 9999 版本），沒有缺漏。
- 映像：第一次建出的 CSOT 和天馬映像都同時裝了兩個 kernel 子套件（pmbootstrap 沿用上一個面板的 rootfs chroot）。
  `build-images.sh` 改成每個面板安裝前先 `zap`，重建後各只有自己面板的子套件，檔案系統是 clean。
- CSOT 映像照 README 刷入（先備份設定與 boot 分割區到 `local/backups/*-pre-v0.2.0b-flash-20261222-2021*`）：
  - `/etc/begonia-release` v0.2.0、kernel 7.4.0，rootfs 擴展到 50.2G，沒有失敗的服務，沒有 CFI 或 Oops。
  - begonia 套件庫由 device 套件自動設定（`/usr/lib/apk/repositories.d/90-begonia.list`）。
  - 熱點：第 11 頻道，DNS 監聽 10.42.0.1 隨熱點開關。
  - Wi-Fi 一般連線正常，重開第二次開機正常；journal 只有 AUDIO.md 已記錄的 pipewire-pulse 訊息。

## 從 v0.1.3 線上升級到 v0.2.0（2026-12-23）

刷回 v0.1.3 CSOT（kernel 7.4_rc5-r7、device 7-r36；測試映像只多放 ssh 金鑰與免密碼 sudo），
照發布說明執行 `sudo apk update && sudo apk upgrade`，套件來自已發布的 GitHub Pages 套件庫：

- 結束碼 0；kernel 升到 7.4-r4、device 升到 7-r41，新的 `device-xiaomi-begonia-systemd` 由 `install_if` 自動裝上。
- `/boot/boot.img` 與 `boot` 分割區內容一致；重開後 `uname -r` 為 7.4.0，系統 `running`，
  沒有失敗的服務，journal 沒有錯誤，Wi-Fi 自動連上，熱點可正常開關。
- `/etc/begonia-release` 仍是 v0.1.3：這個檔由 `build-images.sh` 寫入，記錄當初刷入的映像版本，不隨 `apk upgrade` 改變。
  查目前版本請看 `apk info -v | grep begonia` 與 `uname -r`。
- 會留下 `/etc/fstab.apk-new`（pmOS 新版不再用 fstab 掛載 `/` 與 `/boot`）；保留舊的 `/etc/fstab` 可正常開機，不必處理。
- 升級前，v0.1.3 剛刷完時 Mac 上一直沒有出現 USB 網路介面（NCM 已列舉，但介面沒有 BSD 名稱），重插 USB 線後恢復。原因未查明。

## 熱點客戶端偶發解析逾時（2026-12-23，未解決）

資料來自 z01r 對話的實測：**ZenFone 5Z 開熱點、begonia 當客戶端**，上游 HiNet（168.95.1.1／168.95.192.1），每輪先清 resolved 快取。
begonia 開熱點的方向尚未用同樣方法測過。

| 情況 | 解析 5 秒逾時 |
| --- | --- |
| 熱點，DNS 指向熱點主機（r81，與 begonia 7-r41 同一套 dispatcher 修正） | 3/12 |
| 熱點，DHCP 直接發 HiNet DNS | 6/12、3/8（沒有改善，原型已撤回） |
| begonia 直接連家用 Wi-Fi，同一組 HiNet | 0/12（重設伺服器特性後也是 0/12） |
| 經熱點直接送 UDP 查詢（nslookup，不經客戶端 resolved） | 0/100 |

- 客戶端 resolved 記錄到的過程：某個 UDP 查詢 5 秒沒有回應 → 換伺服器並改用 EDNS0＋DO → HiNet 回 REFUSED →
  `DNSSEC validation failed: failed-auxiliary` → 期間回 SERVFAIL，應用程式逾時。
- 尚未解釋：為什麼經過熱點比家用 Wi-Fi 容易觸發。
- 對前文的更正：「熱點 DNS 完整流程」與套件版實測各只查了 3 個網域名稱，只能證明 dispatcher 修正解決了「每次都逾時」，
  不能證明沒有偶發逾時。begonia 7-r41 是否受影響、比例多少，待 begonia 接有線上游、清快取多次量測後才能確定。

### begonia 開熱點的量測（2026-12-23）

begonia（v0.1.3 升級到 v0.2.0，kernel 7.4-r4、device 7-r41）以有線網路為上游（HiNet）開熱點，2.4 GHz 第 11 頻道；
ZenFone 5Z 當客戶端，與家用 Wi-Fi（5745 MHz）交錯量測。每輪下載 2.5 MB 後查 3 個網域名稱，`resolvectl --cache=no`（不用客戶端快取）。

| 情況 | 查詢次數 | 失敗 | 超過 1 秒 | 最慢 |
| --- | --- | --- | --- | --- |
| begonia 熱點（兩段） | 150 | 0 | 0 | 0.95 秒 |
| 家用 Wi-Fi（兩段） | 144 | 0 | 1 | 2.57 秒 |

- 家用第 4 段最後 6 次剔除：操作者太早啟動下一組而切換網路，其中 3 次因此失敗，不是網路問題。
- 照 z01r 的觸發條件，在熱點上從 `speed.cloudflare.com` 下載 20 MB 共 27 次，全部完整，每次 2.8～3.7 秒。
  下載後的 81 次 `getaddrinfo` 也都成功，但沒有清快取，不列為 DNS 證據。
- 期間雙向每 0.2 秒 ping：客戶端 → begonia 沒有遺失，最慢 88 ms；begonia → 客戶端最慢 120 ms。
  沒有出現 z01r 看到的「單一封包卡住 12～22 秒」。沒有 CFI、Oops 或晶片重置。
- 結論：**begonia 開熱點沒有重現偶發逾時**，7-r41 的 DNS 修正不需要改。0/150 只能推論失敗率大約低於 2%，不是保證為零；
  客戶端只有 ZenFone 5Z 一種，總時間約 7 分鐘，長時間穩定性仍未驗證。

### begonia 當客戶端時封包卡住（已修正，見下節）

z01r 進一步查到，失敗發生在 **begonia 當客戶端**連 ZenFone 熱點時：回應沒有遺失，而是單一封包卡在 Wi-Fi 上 12～22 秒，
下一次下載開始才放出；begonia 連家用 2.4 GHz 也出現過一次 15.5 秒，5 GHz 沒有。關閉 begonia 的 Wi-Fi 省電後減為 12 輪 1 次。
z01r 懷疑是 gen4m 的 Block Ack 接收重排。已讀過程式（`nic/que_mgt.c`、`mgmt/cnm_timer.c`）：
缺號時的逾時設定是 200 ms，只看程式沒有找到會卡十幾秒的明顯錯誤，原因未確認。

### 封包卡住的原因與修正（kernel 7.4-r5，2026-12-23）

**原因**：接收流量超過 6.25 MB/s（約 50 Mbit/s）時，gen4m 改用 `napi_gro_receive()` 上交封包，但從不排程 NAPI，沒有人呼叫 `napi_complete_done()`。
不需合併的封包會先累積在 GRO_NORMAL 佇列（`net.core.gro_normal_batch`，預設 8），下載停止後湊不滿 8 個就留著，到下一次高流量才放出。
vendor 匯入的移植版在 6.1 以上略過 `napi_gro_flush()`，註解稱核心會自動清空，但此驅動不符合該條件；而且 7.4 仍有 `napi_gro_flush()`，它也不清 GRO_NORMAL 佇列。
先前懷疑的 Block Ack 重排與 Wi-Fi 省電都不是原因。

**修正**：kernel 補丁 0264（`a78d21139ef`）。啟用 NAPI，每批封包後 `napi_schedule()`，poll 呼叫 `napi_complete_done()`；rx_thread 每 64 個封包一批，保留合併。
做法比照上游 iwlwifi（`pcie/rx.c`），它有過相同症狀。

**重現**：家用 Wi-Fi 當時只有 26～30 Mbit/s，到不了門檻，因此用 `echo "GROEnableTput 1500000" > /proc/net/wlan/cfg` 暫時調低（重開機還原）。
每輪 iperf3 灌 3 秒、停 4 秒，全程每 0.1 秒 ping。

| 核心與條件 | 停止下載次數 | 卡住超過 1 秒 |
| --- | --- | --- |
| r4，batch 8（預設） | 4 | 4（各約 4.2 秒，到下一次下載為止） |
| r4，batch 1 | 4 | 0 |
| r5，batch 8，門檻調低 | 10 | 0 |
| r5，全部預設值 | 6 | 0 |
| r5，begonia 開熱點、ZenFone 上傳，門檻調低 | 5 | 0 |

- 速度：r5 走與不走 GRO 都是 210～260 Mbit/s，處理器用量 12～16%，沒有可見差異。重開機前的 r4 只有 26～30 Mbit/s 是另一個問題（見下節），**不能算成本修正的效果**。
- 熱點：上傳 56、下載 67 Mbit/s，193 次 ping 無遺失；熱點與一般連線來回切換 3 次、重開機 2 次，無核心錯誤。
- 未測：begonia 連 ZenFone 熱點的原始情境（ZenFone 沒有有線上游）；長時間穩定性。
- 同類檢查：掃描 connectivity 目錄中只對舊核心保留、新核心沒有替代的 26 處程式，查看會影響執行行為的幾處，未發現其他會卡封包的地方。z01r 確認 ZenFone 的上游網路驅動沒有此問題。

### 關閉熱點後 Wi-Fi 只剩約 1/9 速度（kernel 7.4-r6，2026-12-23）

**現象**：begonia 關閉熱點後第一次連家用 Wi-Fi，下載只有約 27、上傳約 38 Mbit/s；同一個基地台再連一次就恢復 250／330。
每次都能重現，與熱點頻段、開熱點前是否先斷線無關；只切換介面模式而不真的開熱點則不會發生。

**原因**：熱點的金鑰留在韌體裡。
- wpa_supplicant 開熱點時預設啟用管理訊框保護（PMF），會裝入群播金鑰與 IGTK 兩把金鑰。
- 停止熱點時 hostapd 不會要求刪除，照 cfg80211 的慣例由驅動負責；mac80211 在 `ieee80211_stop_ap()` 裡做這件事。
- gen4m 只在 `secRemoveBssBcEntry()` 清掉驅動自己的記錄，沒有通知韌體。下一次連線又分配到同一個 WTBL 項目，沾到殘留的狀態。
- 結果韌體沒有建立傳送端的 Block Ack，封包無法聚合，一個一個送。速率協商仍正常（VHT MCS9、80 MHz），所以 `iw` 顯示 433 Mbit/s，看不出異常。
  韌體內部為何因此不建立 Block Ack，沒有原始碼可確認。

**判斷依據**（r5，用測試模組在執行中擋掉或補送韌體指令）：

| 條件 | 上傳 Mbit/s | WTBL 的 BA Enable |
| --- | --- | --- |
| 對照 | 37 | 0x0 |
| 擋掉雷達、P2P_ABORT、BSS created／abort、WMM 等指令 | 37～38 | 0x0 |
| 熱點關閉 PMF（2 次） | 308、312 | 0x1 |
| 停止後只補送「移除 IGTK」 | 37～38 | 0x0 |
| 停止後補送「移除群播金鑰」 | 320 | 0x1 |
| 停止前補送「移除群播金鑰」 | 333 | — |

**修正**：kernel 補丁 0265（`ea940bd0a62`）。`p2pFuncStopComplete()` 在客戶端都已斷線、停用網路之前，逐一把熱點的群播金鑰從韌體移除。
查過的上游：主線沒有 gen4m；做法比照 mac80211；公開的 MT6789 gen4m（2025-03）有相同缺漏，沒有現成修正。

檢查方式：`echo "GET_WTBL 4" > /proc/net/wlan/driver; cat /proc/net/wlan/driver`，看基地台位址那一項的 `BA Enable`（編號可能不同）。

ZenFone 5Z 沒有同樣問題（z01r 對話實測，kernel 7.4.0-r2，3 輪）：熱點後首次連線下載 282～311、上傳 252～262 Mbit/s，
直接重連 272～303／257～304。kprobe 確認關熱點時 `ieee80211_remove_link_keys()` 會經 `ath10k_install_key(DISABLE_KEY)` 從韌體移除群播金鑰。

**實機結果（7.4-r6，2026-12-23）**：熱點關閉後第一次連線，單位 Mbit/s。

| 條件 | 下載 | 上傳 |
| --- | --- | --- |
| r5，修正前 | 24.9／26.3／27.0 | 約 37 |
| r6，剛開機 | 245 | 330 |
| r6，5 GHz 熱點後三輪 | 258／242／252 | 336／323／341 |
| r6，2.4 GHz 熱點後兩輪 | 252／256 | 339／327 |

使用中的 WTBL 項目 `BA Enable` 為 0x1。讀取時要注意：同一位址可能有兩個項目，舊的那個一直是 0x0，不能只看第一個。

熱點反覆開關後的客戶端（ZenFone 連 begonia，WPA2，有線上游）：連續開關六輪（5 GHz 四輪、2.4 GHz 兩輪），每輪都連得上。其中三輪測 ping 與上網，0% 遺失、HTTP 204；另三輪經 begonia 轉送到 Mac 量速度，下載／上傳為 90／101、94／101（5 GHz）、64／63（2.4 GHz）Mbit/s。5 GHz 的數字受 begonia 有線網卡 100 Mbit/s 限制，不是熱點上限。過程沒有核心警告。
