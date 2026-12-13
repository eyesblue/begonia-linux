# Plasma Mobile 與 Waydroid（Android 應用）上機（2026-12-12）

維護者要求：在測試手機裝 Plasma Mobile，並要能跑 Android 應用，用來試這套 GUI。
這是**測試安裝**：Plasma Mobile、Waydroid 不進發布映像與 `device-xiaomi-begonia`。唯一要進套件的是 kernel 的 Rust binder 修正（7.4_rc5-r7）。

## 狀態一覽

| 項目 | 狀態 |
|---|---|
| Plasma Mobile 6.8.4（`postmarketos-ui-plasma-mobile` 6-r11） | ✅ 開機直接進入（`plasma-mobile.service` 自動登入 user），KWin 抓到 DSI 面板 |
| Waydroid 1.6.3＋LineageOS 20（VANILLA system、MAINLINE vendor） | ✅ kernel r7 後 Android 25 秒開機完成，應用出現在 Plasma 應用清單 |
| Android 繪圖 | ✅ Mesa Panfrost（`ro.hardware.egl=mesa`、gralloc `minigbm_gbm_mesa`），計算機畫面正常；dmesg 無 GPU fault |
| Android 網路 | ✅ 需啟用 `waydroid-nftrules` 規則（見下）；Android 判定 VALIDATED，ping 1.1.1.1 約 12 ms |
| kernel Rust binder mmap | ✅ 7.4_rc5-r7 修正（r6 以前一律 EINVAL，Waydroid 無法開機） |
| Play 商店 | 無（VANILLA 映像）；APK 可用 `waydroid app install` 安裝 |
| 解鎖後的實際操作 | 未由 AI 驗證（解鎖要輸入密碼，留給維護者） |

## 安裝

- 空間：根分割區 37 GiB 可用；`apk add postmarketos-ui-plasma-mobile waydroid waydroid-nftrules dolphin qmlkonsole`，約 500 個套件，與 Xfce 不衝突。
  自動帶入 `plasma-mobile-waydroid`（Plasma 設定裡的 Waydroid 整合）、`waydroid-systemd`、`waydroid-container.service`（已啟用）。
- `waydroid init`（以 `systemd-run` 執行，避免 SSH 斷線）：從 Waydroid 官方 OTA（ota.waydro.id，檔案在 SourceForge）下載
  `lineage-20.0-20260927-VANILLA-waydroid_arm64-system.zip`、`lineage-20.0-20261022-MAINLINE-waydroid_arm64-vendor.zip`，
  驗證通過，解出 system.img 2.0 GB、vendor.img 0.4 GB（`/var/lib/waydroid/images`），約 1 分鐘。
- 登入管理員：`systemctl disable lightdm`、`systemctl enable plasma-mobile.service`（unit 的 `Alias=display-manager.service`）。
  回到 Xfce：反過來 `disable plasma-mobile`、`enable lightdm`。

## 遇到的問題

### 1. 不重開直接切換：前景 VT 還在 tty7

停掉 lightdm 後前景 VT 仍是 tty7，tty1 的 Plasma 工作階段 `Active=no`，KWin `Failed to open drm node /dev/dri/card1: Permission denied`，
spectacle 報「no outputs」。`chvt 1` 後還要把使用者端的 KWin 一起停掉重來（它是 user 服務，重啟 `plasma-mobile.service` 不會帶到）。
重開機就沒有這個問題。

### 2. 開機時 lightdm 又被帶起來

維護者自裝的 RustDesk 測試設定 `/etc/systemd/system/rustdesk-prelogin.service` 有 `Requires=lightdm.service`，
所以 lightdm 停用後開機仍會啟動、搶走螢幕。`rustdesk-prelogin`、`rustdesk-focus-fix` 都是給 LightDM／X11 用的，
已 `systemctl disable`（檔案保留；回 Xfce 時再 `enable`）。這兩個服務不在 pmaports（測試工具，依規定不進套件）。

### 3. Rust binder mmap 一律 EINVAL（kernel 問題，已修）

- 症狀：`waydroid session start` 後容器馬上停止。主機端 `[gbinder] ERROR: /dev/binder failed to mmap: Invalid argument`；
  Android 端 `hw-ProcessState: Mmapping /dev/hwbinder failed: Invalid argument`，`vold` 失敗，因 `reboot_on_failure` 讓整個 Android 關機。
- 重現：主機上 Python 直接 open `/dev/binderfs/binder` 並 mmap（唯讀、1 MiB－2 頁），主執行緒也一樣 EINVAL；
  可寫 mmap 回 EPERM，表示 `Process::mmap` 的行程與位址檢查都過了，錯誤來自 `create_mapping`／`register_with_vma` 的 mm 比對。
- 根因（上游）：[Rust-for-Linux issue 1269](https://github.com/Rust-for-Linux/linux/issues/1269)。`CONFIG_SCHEDSTATS=n` 時
  `struct sched_statistics` 是空的但有 `____cacheline_aligned`，bindgen 不保留空 struct 的對齊（[rust-bindgen 3549](https://github.com/rust-lang/rust-bindgen/issues/3549)），
  Rust 看到的 `task_struct` 在 `stats` 之後的欄位位置錯了，`CurrentTask::mm()` 讀到錯的指標。我們的 kernel 正是 `# CONFIG_SCHEDSTATS is not set`、arm64、clang／rustc LLVM 23。
- 修正：上游 Rust-for-Linux `db75368a8696`「rust: bindgen: Preserve sched_statistics alignment」（Peder Bergan，已進 `rust-fixes`，
  回報者在 OnePlus 6T 驗證 Waydroid 可開）；`rust/bindgen_parameters` 加 `--opaque-type sched_statistics`，6 行。
  v7.4-rc6 尚未收入（git.kernel.org 的 rc6 `rust/bindgen_parameters` 沒有這行）。
- 做法：依上游優先，原樣 cherry-pick（`-x`）。不採用改開 `CONFIG_SCHEDSTATS=y` 的繞法：那只是避開空 struct，
  且 bindgen 0.73.2 的問題不只影響 binder。
  - kernel：VM `wt-vdec` 分支 `begonia-7.4-vdec` 578ad6bc29。
  - pmaports：補丁 `0232-rust-bindgen-Preserve-sched_statistics-alignment.patch`，kernel **7.4_rc5-r7**；
    實驗分支 `begonia-binderfix` 2fbdb4cc3a（從 `begonia-release` 開）；repo `pmaports-patches/linux-7.4/0041`。
  - VM 建置約 22 分鐘。
- 驗證：boot 備份 `local/backups/boot-7.4rc5-r6-d32-pre-binderfix-20261212.img`（sha256 `5c4a214b…dc46f23`，與分割區一致）；
  `apk add` r7 → 重開成功，無失敗服務、無 err 等級 kernel 訊息；binder／hwbinder／vndbinder mmap 成功，Android 25 秒 `sys.boot_completed=1`。

### 4. Android 沒有網路

pmOS 預設防火牆（`/etc/nftables.nft` 的 `inet filter`）input／forward 預設 drop，沒放行 `waydroid0`。`waydroid-nftrules` 只把規則裝在
`/usr/share/nftables.avail/51_waydroid.nft`（選用），依 pmOS 慣例要自己連結：

```sh
sudo ln -s /usr/share/nftables.avail/51_waydroid.nft /etc/nftables.d/
sudo systemctl restart nftables
sudo systemctl restart waydroid-container   # nftables 重啟會 flush 掉 Waydroid 自己加的 lxc NAT 表
```

之後 Android 取得 192.168.240.x，連線驗證通過。注意：Android shell 裡直接 `ping` 會顯示 Network unreachable（Android 的策略路由），
要用 `ping -I eth0` 或看 `dumpsys connectivity` 的 VALIDATED。

### 5. 「Unknown USB mode」通知

Plasma Mobile 相依 `postmarketos-usb-moded`（`usb-signaller` 掛在 `usb-gadget.target`）。安裝時 target 已經啟動，`usb-signaller` 沒有跑，
`usb-moded-notify` 就報這個通知。重開後正常（通知改為 USB Developer mode 與模式選項）。

### 6. 電源鍵沒反應（device 7-r33 修正）

維護者回報：電源鍵沒反應。發布版的 `device-xiaomi-begonia-buffyboard` 用 keyd 獨占電源鍵，短按執行 `console-power-key`；
這個腳本只認得文字主控台與 Xorg，Plasma 也在 tty1，於是只對被蓋住的 console 做 `setterm --blank`，KWin 收不到按鍵。

- 修正：有 logind `handle-power-key` 抑制鎖（PowerDevil 持有）且作用中 VT 不是 Xorg 時，把 KEY_POWER 寫進 keyd 的虛擬鍵盤
  （`keyd virtual keyboard`，0fac:0ade）。實測每次都讓 PowerDevil 的「Turn Off Screen」切換螢幕（DPMS 與背光同時關／開）；維護者實機短按確認可用。
- 詳見 [INPUT-SENSORS KEY-04b](porting/INPUT-SENSORS.md)。pmaports `begonia-binderfix` b3e34eac07，repo `0042`。

### 7. 「不會自動關螢幕，只降亮度」

在手機不動的情況下記錄 `card1-DSI-1/dpms`、`bl_power`、亮度（每 5 秒）：

| 情況 | 結果 |
|---|---|
| Waydroid 在跑、Android 計算機視窗開著 | 5 分鐘內完全不變（不降亮度、不關） |
| Waydroid 停止 | 閒置約 130 秒螢幕關閉（DPMS Off、bl_power 4） |
| Waydroid 工作階段在跑、沒有 Android 視窗 | 照常關閉 |

結論：只有 Android 應用視窗開著時螢幕不會自動關，是 Waydroid 讓 Android 畫面保持亮著（同影片播放器的保持亮屏）；關掉 Android 應用即恢復。
Plasma 的 DPMS 與面板驅動本身正常。維護者看到的「只降亮度」沒有在測試中重現（可能是當時 Android 視窗在前景）。

### 8. 開機先進文字登入，再選文字／Xfce／Plasma（greetd＋tuigreet）

維護者想要開機預設文字模式、需要時再切桌面。上游現成做法：Alpine 的 `greetd`（0.10.3）＋`greetd-tuigreet`（0.11.1），
不自寫切換機制。設定（只在測試機）：

- `/etc/greetd/config.toml`：`vt = 1`；greeter 為
  `tuigreet --time --remember --remember-user-session --asterisks --width 50 --cmd "/bin/ash -l" --sessions /etc/greetd/sessions:/usr/share/wayland-sessions --xsessions /usr/share/xsessions`，以 `greetd` 帳號執行。
- `/etc/greetd/sessions/text-console.desktop`：`Exec=/bin/ash -l`，讓「Text console (shell)」出現在選單。
- `systemctl disable plasma-mobile; systemctl enable greetd`（`display-manager.service` 改指向 greetd）。
- 操作：輸入帳號後按 F3 選工作階段（Plasma Mobile、Text console、Xfce Session、Xfce Session (Wayland)、Plasma 桌面版），每個使用者記住上次選擇。
  buffyboard 的 F 鍵在 terminal 配置的第 5 層：字母層右下角「>_」進入，「ABC」返回（上游 buffybox `buffyboard/sq2lv_layouts.c` 的 `keycaps_actions_terminal_us`）。

遇到的問題：

1. **文字工作階段 exit 回登入畫面後，buffyboard 鍵盤只畫一半**（上排已換成 F 鍵層，下排仍是淡色字母鍵，按了沒反應）。
   buffyboard 只在切換 VT 或收到 SIGUSR1 時整個重畫；上游 `buffyboard-systemd` 是用
   `getty@.service.d/buffyboard.conf` 的 `ExecStartPost=-/usr/bin/pkill -USR1 -x buffyboard` 通知，
   greetd 取代 getty@tty1 後就沒有人送。手動送 SIGUSR1 後恢復正常。
   修正：greetd 對 greeter 會優先使用 PAM 服務 `greetd-greeter`（greetd 執行檔內的字串，不存在時退回 `greetd`），
   新增 `/etc/pam.d/greetd-greeter`（include greetd 四類，再加
   `session optional pam_exec.so quiet type=open_session /usr/local/libexec/buffyboard-redraw`），
   腳本以 `setsid -f` 在 1 秒後 `pkill -USR1 -x buffyboard` 並寫 `logger -t buffyboard-redraw`。
   實測 greeter 工作階段開啟後約 1.1 秒送出；模擬點「>_」→F3，buffyboard 送出 keycode 61，tuigreet 開出選單；維護者實機確認可用。
   （曾試 `user@111.service` 的 drop-in，但 greeter 的 user manager 在登入畫面之間常不重啟，不可靠，已移除。）
2. **Xfce Session (Wayland) 啟動失敗**：`startxfce4 --wayland` 預設用 labwc（Xfce 上游選擇），未安裝。裝 Alpine `labwc` 0.20.3 後
   labwc、xfce4-session、面板、xfdesktop、Xwayland 都起來。
3. **Xfce Wayland 全黑只剩游標**：裝 Plasma 時帶進的 `xwaylandvideobridge`（0.5.0）在 `/etc/xdg/autostart` 沒有
   `OnlyShowIn`，Xfce 也會啟動它；它的隱藏視窗 KWin 會藏起來，labwc 不會，變成全螢幕黑視窗蓋住一切。
   結束它後桌面、面板、Onboard 都出現。修正：`~/.config/autostart/org.kde.xwaylandvideobridge.desktop` 覆寫並加 `NotShowIn=XFCE;`。
   維護者實機確認看得到桌面。

4. **Xfce Wayland 字太小**：labwc 輸出縮放預設 1（面板 1080x2340、寬 69 mm）。Xfce 的 `displays` xfconf 設定是 X11 版存的
   （旋轉 270、縮放 1），與 X11 共用，不拿來改。改在 labwc 的 Xfce 設定目錄加 `~/.config/xfce4/labwc/autostart`：
   `wlr-randr --output DSI-1 --scale 2.5 &`（Alpine `wlr-randr` 0.5.0，labwc 支援 wlr-output-management）。
   當下以 wlr-randr 套用後截圖：面板、桌面圖示、Onboard 大小合適。縮放改變後 Onboard 的視窗會被隱藏，
   用面板右上的鍵盤圖示（或 D-Bus `org.onboard.Onboard.Keyboard.Show`）叫出即可。維護者實機確認 2.5 倍大小合適。

尚未處理：Waydroid 的 autostart 在 Xfce 也會啟動 Android 工作階段。

**2026-12-13 撤除 greetd**：從 greetd 選 Xfce Session（X11）時，Xorg 正常起來但 `startxfce4` 約 0.5 秒就結束
（Xorg 日誌 `Server terminated successfully (0)`；在 Xvfb 上直接跑 `startxfce4` 正常，原因未查明）。
維護者決定不用 greetd，改回一開始的開機方式，需要桌面時用無頭 Xfce（第 9 節 `xfce-remote`）。
已做：`systemctl disable --now greetd`（拿掉 `display-manager.service`）、`systemctl set-default multi-user.target`、
`apk del greetd greetd-tuigreet`、刪除 `/etc/greetd`、`/etc/pam.d/greetd-greeter`、`/usr/local/libexec/buffyboard-redraw`、
`/var/cache/tuigreet`、`greetd` 帳號與 `/var/lib/greetd`；`getty@tty1`＋buffyboard 恢復（上游 `buffyboard-systemd`
的 getty drop-in 負責重畫）。`xfce-remote start` 實測：labwc、xfce4-session、wayvnc 127.0.0.1:5900、noVNC 6080 回 200。
注意：無頭 Xfce 是 Wayland（labwc），device `-xfce4` 的自動轉向／觸控對齊只在 X11 Xfce 執行，與它無關。

### 9. 遠端用的 Xfce Wayland（xfce-remote＋wayvnc）

維護者的使用情境：在手機前用 greetd 選 Plasma；人在遠端時從 terminal 啟動 Xfce Wayland 再用遠端桌面。
評估過的做法：

- 能從 greetd 一路操控到各桌面的只有 kmsvnc（讀 DRM 掃描輸出＋uinput），Alpine／pmOS 沒有套件，需自建，未採用。
- RustDesk 在 Wayland 下每次要在畫面上同意，也看不到 greeter；KRdp 只在 Plasma 內。
- 採用：Alpine `wayvnc` 0.10.2（wlroots 系合成器的 VNC 伺服器，labwc 支援其需要的 screencopy、virtual-keyboard／pointer 協定）。

做法（只在測試機）：

- `/usr/local/bin/xfce-remote start|stop|status`：以 `systemd-run --user --unit=xfce-remote` 執行
  `dbus-run-session -- startxfce4 --wayland`，環境 `WLR_BACKENDS=headless`、`WLR_LIBINPUT_NO_DEVICES=1`、`XDG_SESSION_TYPE=wayland`。
  headless labwc 不接實體面板，與手機螢幕上的 greetd／Plasma 並存；獨立 D-Bus 避免和螢幕上的 Xfce 搶 xfce4-session 名稱。
- `~/.config/xfce4/labwc/autostart` 依 `WLR_BACKENDS` 分流：headless 時 `wlr-randr --output HEADLESS-1 --custom-mode 1920x1080`
  並啟動 `wayvnc 127.0.0.1 5900`；實體面板時照舊 `--scale 2.5`。
- wayvnc 起初未設認證（RFB security type 1，後改為帳密，見下方 noVNC 段），所以只聽 loopback，經 SSH 通道使用：
  `ssh -L 5901:127.0.0.1:5900 user@<手機>`，VNC 用戶端連 `localhost:5901`。
- Alpine 的 `/etc/ssh/sshd_config` 有 `AllowTcpForwarding no`；經維護者同意新增
  `/etc/ssh/sshd_config.d/60-test-local-forwarding.conf`：`AllowTcpForwarding local`（`GatewayPorts no` 不變）。
  主檔第 15 行就 Include drop-in，sshd 取第一個值，故 drop-in 生效；`sshd.pam -T` 確認後 reload。

驗證：headless 桌面 grim 截圖有桌面、上方面板、下方 Dock；從 Mac 經 `ssh -L` 通道做 RFB 交握，回 `RFB 003.008`、1920x1080、名稱 WayVNC。
macOS 內建「螢幕共享」一定要填密碼才能按連線，不能用於無認證的 wayvnc。

瀏覽器（noVNC）：Alpine `novnc` 1.7.0＋`websockify` 0.13.0。`xfce-remote start` 另起使用者單元 `novnc-remote`：
`websockify --web /usr/share/novnc 127.0.0.1:6080 127.0.0.1:5900`（`BindsTo=xfce-remote.service`，`stop` 一併停止）。
電腦端 `ssh -L 6080:127.0.0.1:6080 user@<手機>`，瀏覽器開 `http://localhost:6080/vnc.html` 按 Connect。
維護者實機確認瀏覽器看得到遠端 Xfce 畫面。`xfce-remote stop`／再 `start` 的整輪流程尚未實測（當時維護者正在使用中）。

改為區網直連、不用 SSH 通道（維護者要求；帳密為測試用 `user`／`00000000`，上線不會用這組）：

- wayvnc 開認證：`~/.config/wayvnc/config`（600）設 `enable_auth=true`、`username`、`password`、
  `rsa_private_key_file=rsa_key.pem`（`ssh-keygen -m pem -t rsa -b 3072`）、`use_relative_paths=true`。
  wayvnc 本身仍只聽 `127.0.0.1:5900`。
- 只開 RSA-AES 時 wayvnc 提供安全類型 129、5；noVNC 1.7 只支援 RA2ne（6）與 ARD（30），兩者交集為空，
  所以另設 `relax_encryption=true`，wayvnc 多提供 30（ARD）。ARD 以 Diffie-Hellman＋AES 加密帳密，但之後的畫面與輸入不加密。
- 因此 websockify 加 TLS：`--ssl-only --cert/--key ~/.config/novnc-remote/{cert,key}.pem`（自簽 EC P-256，10 年，
  SAN `begonia`、`begonia.local` 與手機的區網 IP；需 `openssl` 套件產生），監聽 `0.0.0.0:6080`。
  頁面、WebSocket、VNC 資料都在 TLS 內；明文 http 被拒。
- `/etc/nftables.d/52_novnc-remote.nft`：6080 只對私有網段（10/8、172.16/12、192.168/16、Tailscale 100.64/10、fe80::/10、fc00::/7）開放，比照 nura-console。
- 使用：瀏覽器開 `https://<手機>:6080/vnc.html`，第一次接受自簽憑證，按 Connect 後輸入帳號密碼。
  憑證 SHA-256 指紋 `A0:04:D7:5B:2E:07:FB:6B:3C:29:E9:41:6F:37:94:57:D5:A0:5E:CA:0F:BA:40:7E:F6:21:A7:06:5C:3A:86:06`。
- 經 SSH 通道直連 5900 的 VNC 用戶端現在也要帳密（ARD 或 RSA-AES）。
- 驗證：從 Mac `https` 取 `vnc.html` 回 200、`http` 被拒；經 TLS WebSocket 做 RFB 交握回 `RFB 003.008`，安全類型 `[129, 5, 30]`。
  維護者已實測 noVNC 登入並看到畫面（2026-12-12）。nura-console 未改動（維護者指示）。

已知小問題：螢幕上同時開著 Xfce 時，遠端桌面會跳 PolicyKit「authentication agent already exists」對話框（同一使用者已有代理），關掉即可；
Onboard 在 headless 下沒有輸入裝置而崩潰（遠端用不到）。

### 9a. 遠端用的無頭 X11 Xfce＋RustDesk（xfce-x11-remote，2026-12-13）

> 維護者決定（2026-12-13）：第 9 節的 noVNC（`xfce-remote`）和本節的 RustDesk（`xfce-x11-remote`）兩套都保留在測試機，
> 作為維護者自用的遠端桌面；不進 pmaports，也不在發布內容中（發布版只提供文字介面）。

RustDesk 在 Wayland 要靠 portal（畫面 ScreenCast＋輸入 RemoteDesktop），labwc 用的 `xdg-desktop-portal-wlr` 沒有
RemoteDesktop，無頭 Wayland 很可能只看得到不能操作；X11 下 RustDesk 直接用 XTest／XShm，最成熟。
做法：Alpine `xvfb`（Xvfb）開虛擬螢幕 `:1`，在上面跑 X11 `startxfce4`，再讓使用者既有的 RustDesk Flatpak
（`com.rustdesk.RustDesk`，使用者自裝的測試工具，設定在 `~/.var/app/com.rustdesk.RustDesk`）以 `DISPLAY=:1` 執行。
不自寫擷取或輸入機制，只是把上游元件接起來。

- `/usr/local/bin/xfce-x11-remote start|stop|status`（只在測試機）：
  `xauth` 產生 `$XDG_RUNTIME_DIR/xfce-x11-remote.xauth` → `systemd-run --user` 起三個單元
  `xfce-x11-xvfb`（`Xvfb :1 -screen 0 1920x1080x24 -auth … -nolisten tcp`，大小可用 `XFCE_X11_REMOTE_SIZE` 改）、
  `xfce-x11-remote`（`dbus-run-session -- sh -c '. ~/.xprofile; exec startxfce4'`，先讀 `~/.xprofile` 取得
  `GTK_IM_MODULE=fcitx`、`XMODIFIERS=@im=fcitx`、`LANG=zh_TW.UTF-8`，與 LightDM 相同，否則 fcitx5 酷音打不出字；`XDG_SESSION_TYPE=x11`，拿掉 `WAYLAND_DISPLAY`）、
  `xfce-x11-rustdesk`（`flatpak --user run com.rustdesk.RustDesk`）；後兩者 `BindsTo` Xvfb，停 Xvfb 全部一起停。
  與 Wayland 的 `xfce-remote` 共用 `~/.config/xfce4`，所以互斥（腳本會擋）。
- 實測：三個單元 active；xfce4-session、xfwm4、xfce4-panel、rustdesk 都在；`ffmpeg -f x11grab` 截 `:1`
  看到 Xfce 桌面與 RustDesk 視窗（狀態 Ready，已連上維護者的自架 RustDesk 伺服器）。
  手機螢幕（tty1 文字登入）不受影響。
- 維護者以 RustDesk 用戶端實際連線（2026-12-13）：畫面正常、可以操作，確認可用；讀 `~/.xprofile` 後酷音（Ctrl+Space）可打中文，維護者實測確認。

### 10. 從 Plasma 切回 greetd 後，再進 Plasma 黑畫面（2026-12-13）

Plasma 6 的元件（kwin_wayland、plasmashell、ksmserver 等）是 systemd **user unit**（`plasma-*.service`、`plasma-workspace.target`），
不屬於登入工作階段的 scope。從 SSH 下 `loginctl terminate-session <id>` 只結束工作階段，這些 unit 仍留著；
下一次從 greetd 進 Plasma Mobile 時，ksplash 報 `Failed to create wl_display`，畫面只剩黑底。

- 正確做法：在 Plasma 裡用「登出」；若必須從外部結束，結束工作階段後再清 user unit：
  ```sh
  sudo loginctl terminate-session <id>
  systemctl --user stop plasma-workspace.target plasma-core.target 'plasma-*.service'
  systemctl --user reset-failed
  ```
- greetd 選單裡的「Plasma (Wayland)」是桌面版 Plasma，需要 `plasma-desktop`（未安裝），
  進去只有游標、日誌為 `invalid corona org.kde.plasma.desktop`。手機請選「Plasma Mobile」。
- 從 Xfce 結束時，`xfce4-power-manager` 曾不理 SIGTERM，讓工作階段卡在 closing，需 SIGKILL（原因未查）。

### 11. Waydroid 起不來：bootloader 以「充電模式」開機（2026-12-13）

現象：Waydroid 視窗不出來，主機端日誌一直重複 `Failed to get service waydroidplatform, trying again...`；
容器內只有 init、ueventd、logd、servicemanager 等，沒有 zygote／system_server。

原因：

1. 01:01 從 Plasma 電源選單關機（`plasma-shutdown` 經 logind 關機）。
2. 關機時插著 USB，LK 把下一次開機當成關機充電：cmdline 為 `androidboot.bootreason=usb`，
   device tree `/proc/device-tree/firmware/android/mode` 被寫成 `charger`。
3. postmarketOS 不看這個值，照常開機；但 Waydroid 內的 Android init 會讀主機 device tree 的
   `/firmware/android/*`，於是 `ro.boot.mode=ro.bootmode=charger`，只執行 `charger` action、跳過 `late-init`，
   zygote 永遠不起來，主機端就一直等不到 `waydroidplatform`。

前一次正常的開機，bootreason 是 `lk_crash`、mode 不是 charger。

處置：`sudo reboot`（不是關機後插線開機）。重開後 mode=`normal`、bootreason=`lk_crash`，
Waydroid 的 `sys.boot_completed=1`，zygote、system_server、surfaceflinger 都在（維護者確認可用）。

真正的觸發點（boot -1 日誌）：

```
01:01:46 begonia-charging: boot_mode 8, charger online 1, battery 78%
         begonia-charging: power key held, booting, battery 100%
```

LK 以關機充電（ATAG boot_mode 8）帶起手機，device 套件的 initfs hook（`initfs-hook.sh`）顯示充電畫面；
充飽後長按電源鍵，hook **在同一個 kernel 裡接著開機**。Android 的 charger 在這一步會 `reboot()`，
由 LK 重新判斷為正常開機；我們沒有重開，DT 的 `mode=charger` 就一直留到下次重開。

上游：postmarketOS 已移除 charging-sdl（pmaports!3872、#1224），pmaports main／community 沒有處理
`androidboot.mode=charger` 的機制；Waydroid 文件（docs.waydro.id）、UBports 論壇「Waydroid not booting」、
Manjaro 論壇「Failed to get service waydroidplatform」都沒提到充電模式。所以修在我們自己的 hook，
不另外改 Waydroid 的 LXC 設定（那只治 Waydroid 一個症狀）。

**修正（device 7-r34，VM pmaports `begonia-binderfix` 分支 0f67484a59）**：長按電源鍵 2 秒改為 `reboot -f`
（畫面顯示「Restarting」），與 Android 相同；因為這次開機必定以重開或關機結束，原本接著開機前還原
plymouth 設定的程式一併刪除。依據：插著 USB 時 `sudo reboot`，重開後 mode=`normal`、bootreason=`lk_crash`，
LK 不會再進充電模式（bootreason 為何是 `lk_crash` 另待查）。

已裝上手機：5 個 device 子套件升到 7-r34，initramfs 內 hook 已是新版（含 `reboot -f`，busybox 有 reboot applet），
boot 分割區內容與 `/boot/boot.img` 相同。**實機測試待維護者**：插著 USB 關機 → 出現充電畫面 →
長按電源鍵 2 秒 → 應顯示 Restarting 並重開 → 進系統後 `mode` 為 normal、Waydroid 可開。

### 12. Waydroid 影片沒畫面／卡頓；音訊 HAL 吃一整顆 CPU（2026-12-13，調查中）

充電重開（device 7-r34）實機測試通過：長按電源鍵後重開，開機 mode=`normal`、bootreason=`lk_crash`，Waydroid 正常
（充電那一輪在掛 rootfs 前就重開，不留日誌，以維護者目視為準）。

**影片**：Telegram X（`org.thunderdog.challegram`）播放 4K HEVC 沒畫面。logcat：
`Format exceeds selected codec's capabilities [video/hevc, 3840x2160, bitrate=8127954 ... OMX.google.hevc.decoder]`。
Waydroid 的 Android 只有 Google 軟體解碼器（`OMX.google.*`，`debug.stagefright.ccodec=0`），全部吃 CPU。
繪圖正常走 GPU（gralloc minigbm_gbm_mesa、EGL mesa、Vulkan panfrost）。主機有 MTK 硬體解碼器
（`/dev/video0` stateless：H.264／HEVC／VP8／VP9／MPEG-2；`/dev/video1` stateful：H.263／MPEG-4／Xvid），
Waydroid 也已把兩個節點掛進容器，但 LineageOS 映像沒有 V4L2 Codec2 元件。Waydroid 上游無支援
（[waydroid#1088](https://github.com/waydroid/waydroid/issues/1088) 已關閉），只有第三方樹莓派實驗
（[PiTV#21](https://github.com/CaseyCZ/PiTV/pull/21)）。自製要重編 Android vendor 映像，暫不做；
建議 Telegram 改低畫質，或存檔用主機 mpv（硬解）播。

**音訊 HAL 忙等**：播放時 `android.hardware.audio.service` 的 `writer` 執行緒（HIDL StreamOut 寫入執行緒，
32 位元）約 95% 單核，暫停即降到約 0。用 Eleven 播 48 kHz 測試音可穩定重現（`/sdcard/Download/halt.wav`）。

- `perf`：熱點在 libpulse／ALSA pulse 外掛（`pa_stream_writable_size`、`pa_context_get_state`、`snd1_pcm_wait_nocheck`、
  `snd1_pcm_write_areas`、`__ppoll`）；系統呼叫約 85 萬次／秒，幾乎全是 `ppoll`＋`futex`。
- HAL（[audio_hw.c lineage-20](https://github.com/waydroid/android_hardware_waydroid/blob/lineage-20/audio/audio_hw.c)）
  以阻塞模式開 `pulse` PCM，periods=4、buffer 1024 frames，直接 `snd_pcm_writei()`，HAL 本身沒有忙等。
- 推測機制：alsa-plugins pulse 的 poll 管道只在寫入路徑與 PulseAudio request 回呼更新，`poll_revents` 不清管道；
  管道有資料但 revents 不是可寫時，`snd_pcm_wait` 會一直 poll 立即返回。同樣現象見
  [music-assistant local-audio-addon#37](https://github.com/music-assistant/local-audio-addon/issues/37)
  （其修正 [#41](https://github.com/music-assistant/local-audio-addon/pull/41) 是改用原生 libpulse，避開外掛）。
  alsa-plugins 上游 `pulse/` 的提交紀錄沒有針對這個的修正。
- Waydroid 內：alsa-lib 1.2.8、alsa-plugins 為 Waydroid 分支
  [android_external_alsa-plugins](https://github.com/waydroid/android_external_alsa-plugins)（lineage-17.1，1.2.7.1，2023-01）。
- **觸發條件**：Waydroid 連續播放時 writer 只用約 2%；暫停（HAL standby 會 `snd_pcm_close`）後再播放（重新
  `snd_pcm_open`）常會開始空轉並一直持續。6 次暫停／恢復的紀錄顯示，空轉時 sink「configured latency」都是 16 ms，
  不空轉時是 5.3 或 8 ms。
- **主機重現**：在手機主機寫測試程式（`~/halspin/t2.c`：與 HAL 相同參數開 "pulse" PCM、寫 4 秒、關閉、重開），
  在**目前上游** alsa-lib 1.2.16＋alsa-plugins 1.2.12＋libpulse 17 也重現過（重開後 94%），
  在主機編的 alsa-lib 1.2.8＋Waydroid 分支外掛也一樣（77～93%）。所以不是 Waydroid 舊版本特有，是上游行為。
  但能否重現取決於 PulseAudio sink 當下狀態，不是每次都中。
- **根本原因**（在 poll_revents 加除錯輸出量到）：外掛要求 tlength 4096 B（1024 frames），伺服器實際給 5120 B
  （sink 16 ms 的 3072 B＋2×minreq）。外掛 `check_active()` 用伺服器的可寫量判斷（1028 ≥ minreq 1024 → POLLOUT），
  但 ALSA 的假環形緩衝依要求的 4096 B 記帳，認為已滿（appl−hw＝1024 frames，avail 0 < avail_min 256）。
  於是 `snd_pcm_wait()` 每次 poll 都立刻回來、`snd_pcm_write_areas()` 又因 avail 不足再等，形成忙等。
  2012 年郵件論壇已有人提過「PA 與 ALSA 緩衝大小不同」的問題（[pulseaudio-discuss 2012-07](https://lists.freedesktop.org/archives/pulseaudio-discuss/2012-July/014091.html)、
  [lore 2012 patch](https://lore.kernel.org/all/alpine.LFD.2.00.1202231008560.4520@lpc8.fields.utoronto.ca/T/)），
  上游 alsa-plugins master（811c2ce，2026-10-15）的 `check_active()` 仍未處理。
- **試做的修正不可用**：在 `check_active()` 把伺服器多給的 tlength 加進門檻（`need = minreq + (srv_tlength − req_tlength)`），
  1024 frames 時 CPU 與 xrun 都正常，但緩衝縮小到 512／256／128 frames 時 xrun 變成 3／46／118 次（未修正為 0／0／2），
  代表原本的記帳誤差其實讓 ALSA 能多塞資料、避免斷音；單純提高門檻會餓死 sink。修正方向要重新設計
  （例如讓 poll 結果直接以 ALSA 自己的 avail 為準，或在 prepare 後依伺服器實際 tlength 調整記帳），尚未完成，
  也還沒找到能穩定重現的主機測試條件。
- 手機上為此加裝 alsa-lib-dev、pulseaudio-dev、autoconf、automake、libtool、make、git（測試用），
  原始碼與測試程式在 `~/halspin`（alsa-lib 1.2.8、Waydroid alsa-plugins、上游 alsa-plugins）。
- 這個忙等會跟軟體解碼搶 CPU，可能加重影片卡頓，但不是 4K 沒畫面的原因。

### 13. 系統日誌大量寫入快閃記憶體；日誌改存記憶體（device 7-r36，2026-12-13）

依 ZenFone 5Z 當天查到的問題在 begonia 量測：THP `[always]`、`FileHugePages` 405504 kB；journald 的
`system.journal`、`user-10000.journal` 映射成 2 MB 大頁。根分割區 `loop0p2` 每 40 秒：待機 0.2～1.2 MB，寫 1 行日誌 10～21 MB
（5 分鐘行程差值：kworker 寫回 27 MB、journald 4 MB）。維護者決定照 ZenFone 做法：日誌預設只存記憶體，加 `begonia-persistent-log`
開關（詳見 [porting/USERSPACE.md](porting/USERSPACE.md) UI-22）。r36 安裝後重啟 journald 實測：寫 5 行 0.15～0.86 MB，與待機相同；開關正常。
提交：pmaports `93b7b3ac4f`。

## 其他觀察

- `plasma-mobile.service` 的 `Environment=XDG_VTNR=tty1` 讓 pam_systemd 記一行 `Failed to parse ... 'tty1'`，logind 仍從 TTY 得到 VTNr=1，無實際影響（上游 unit 的寫法）。
- dmesg 的 `libprocessgroup: Failed to make and chown /sys/fs/cgroup/uid_*: Read-only file system`、`binder: ... undelivered ...`
  是 Android 容器寫進 kmsg 的訊息，Waydroid 在 LXC 下的正常現象。`panfrost ... Purging N bytes` 是 Panfrost shrinker 的資訊訊息。
- systemd-backlight 在關機時存下亮度、開機時還原；在 Plasma Mobile 把亮度調低後重開，greetd 畫面也會很暗
  （2026-12-13 存的是 452/1879），不是故障。已手動調回 1127。
- Plasma 啟動後預設是鎖定畫面；AI 不代為輸入密碼，所以解鎖後的觸控操作、Android 應用的實際使用由維護者測試。

## 手機上的變更（測試機）

- 新增套件：Plasma Mobile 一套、Waydroid、dolphin、qmlkonsole、spectacle（截圖用）、keyd-doc。
- device 7-r33，後改 7-r34（第 11 節）、7-r35（Xfce 自動轉向開關，含 `-xfce4` 子套件），都是本地檔安裝。Waydroid 已移除（見「決定」一節）。
- 登入管理員改為 `plasma-mobile.service`；lightdm、rustdesk-prelogin、rustdesk-focus-fix 停用。
- 之後改為 greetd＋tuigreet（第 8 節；2026-12-13 已撤除，改回 multi-user.target＋getty 文字登入）：新增 greetd、greetd-tuigreet、labwc、grim、wlr-randr、wayvnc、novnc、websockify、openssl；`/usr/local/bin/xfce-remote`；`~/.config/wayvnc/`、`~/.config/novnc-remote/`、`/etc/nftables.d/52_novnc-remote.nft`；`/etc/ssh/sshd_config.d/60-test-local-forwarding.conf`；`~/.config/xfce4/labwc/autostart`；`/etc/greetd/config.toml`、
  `/etc/greetd/sessions/text-console.desktop`、`/etc/pam.d/greetd-greeter`、`/usr/local/libexec/buffyboard-redraw`、
  `~/.config/autostart/org.kde.xwaylandvideobridge.desktop`；plasma-mobile.service 停用。
- `/etc/nftables.d/51_waydroid.nft` 連結。
- kernel 7.4_rc5-r7（未發布）。

## 決定：放棄 Waydroid 方案（2026-12-13）

維護者決定不再以 Waydroid 作為執行 Android 應用的方案。理由：問題只要出在 Waydroid 內（Android 映像只有軟體解碼、
音訊走 Waydroid 自帶的 ALSA pulse 外掛等），本專案都無法在不自行重編 Android 映像的情況下修正，目前不可行。
第 11 節的充電重開修正（device 7-r34）與 Waydroid 無關、仍然有效，照常保留。

已從測試機移除（2026-12-13）：停用 `waydroid-container`、`apk del waydroid waydroid-nftrules`、刪除
`/etc/nftables.d/51_waydroid.nft` 連結並重載 nftables、刪除映像 `/var/lib/waydroid`（2.3 GB）與 Android 使用者資料
`~/.local/share/waydroid`（1.3 GB）、`~/.local/share/applications/waydroid.*.desktop`（16 個）。第 12 節測試用的
alsa-lib-dev、pulseaudio-dev、autoconf、automake、libtool、make、git、pkgconf 從 world 移除（make、pkgconf 是先前
build-base 等套件的相依，仍保留），`~/halspin` 與 `/tmp` 測試檔刪除。根分割區可用空間 30.0 → 33.7 GiB。
kernel 7.4_rc5-r7 的 Rust binder 修正（第 3 節）是上游修正，保留。

## 下一步（待維護者決定）

1. kernel r7 併入 `begonia-release` 隨下次發布（與 device 7-r32 一起）。
2. `begonia-7.4` 分支缺 r3（kconfig 補齊 9 項、`MODULE_SIG`），r4 起的 config checksum 對不上，該分支目前無法建置，需要補 r3 或改以 `begonia-release` 為準。
3. 要不要提供 Plasma Mobile 作為發布版選項（目前只有文字介面＋選裝 Xfce）。
4. 要不要把第 8 節的 greetd 開機選單做成發布版選項；若要，`greetd-greeter` PAM 與重畫腳本應進 pmaports（device 子套件），並考慮向上游 buffybox 提 greetd 的通知機制。
5. device 7-r34（第 11 節，充電模式長按電源鍵改為重開）實機測試後，與 r32／r33、kernel r7 一起發布。
