# 發布流程（維護者用）

[回首頁](../README.zh-TW.md) · [建置說明](BUILD.md)

每次 kernel 或裝置套件改版，都照本頁發布：**更新套件配方 → 重建預製映像 → 更新 begonia 套件庫 → 更新文件**。使用者下載配方能編出同一版本，下載映像能直接刷寫，已安裝的手機能用 `apk upgrade` 更新。

## 發布內容一覽

| 位置 | 內容 | 每次發布要更新 |
| --- | --- | --- |
| 分支 `begonia/pmaports` | 完整 pmaports：官方 Nura `main`＋本專案 commit | 是 |
| `main` 的 `packages/` | 本專案維護的 11 個套件目錄快照，`packages/SOURCE` 記錄對應 commit | 是 |
| `main` 的 `pmaports-patches/` | 這次改版從 pmaports 匯出的補丁 | 是 |
| 分支 `begonia/kernel` | kernel 原始碼樹（v7.4-rc5 快照＋begonia commit） | kernel 有改時 |
| GitHub Release `vX.Y.Z` | `begonia-{csot,tianma}-boot.img`、`begonia-{csot,tianma}-rootfs.img`、`vbmeta-disabled.img`、`SHA256SUMS` | 是 |
| 分支 `apk-pages`（GitHub Pages） | begonia 簽章套件庫 `apk/aarch64/`（本專案套件與修補過的官方套件）、公鑰 | 是 |
| `main` 的文件 | 首頁版本表、[HISTORY](porting/HISTORY.md)、相關移植頁 | 是 |

## 環境

- 建置：UTM VM（`ssh dev@192.168.64.4`），pmaports 在 `~/nura/pmaports`（分支 `begonia-release`），pmbootstrap 在 `~/nura/venv/bin/pmbootstrap`，設定 `~/.config/pmbootstrap_v3.cfg`（開發用設定備份在 `pmbootstrap_v3.cfg.dev-20261208`）。
- 發布設定：`ui = buffyboard`、`ssh_keys = False`（`pmbootstrap config ssh_keys false` 無效，要直接改設定檔）。
- 簽章金鑰：pmbootstrap 本機金鑰 `pmos@local-6b0d38fc.rsa`（私鑰只留在 VM 的 `config_abuild/`，公鑰隨套件庫發布，SHA-256 `2eec03b5…f30b`）。**私鑰不可上傳。**
- 推送：在 Mac 用 `gh` 已登入的帳號。VM 上的分支先抓到 Mac 的暫存 repo `~/Documents/Coding/begonia-publish.git`，再推到 GitHub。

## 步驟

### 1. 提交套件修改（VM）

```sh
cd ~/nura/pmaports                       # 分支 begonia-release
# 修改 APKBUILD／檔案，pkgrel +1
~/nura/venv/bin/pmbootstrap checksum <套件>
~/nura/venv/bin/pmbootstrap kconfig check linux-postmarketos-mediatek-mt6785   # 有改 kernel 設定時
git commit                               # 訊息寫明：改了什麼、查過哪些上游、怎麼驗證
```

依 [AGENTS.md](../AGENTS.md)：commit 訊息要寫查過的上游來源與選擇理由。

### 2. 建置並上機驗證

```sh
~/nura/venv/bin/pmbootstrap build <套件>
```

先備份手機 `boot` 分割區到 `local/backups/`，再用 `apk add` 安裝新套件、重開驗證。驗證結果寫進 `docs/` 的紀錄。

#### 介面相容性檢查（每次發布前必做）

apk 只檢查套件名稱與 `so:` 相依，看不出外掛 ABI（2026-12-22 Xorg 21.1 與 Alpine 重編的 xf86 驅動不相容就是這樣漏掉的，見 [docs/38](38-驅動與系統介面全面檢查-2026-12-22.md)）。發布前：

1. 取 pmOS systemd、pmOS、Alpine main／community／testing 與本次 begonia 套件庫的 `aarch64/APKINDEX.tar.gz`，各解到一個子目錄（Alpine 的目錄名以 `alpine-` 開頭），執行 `tools/release/check-fork-abi.py <目錄>`。
2. 列出的每個落後 fork：比對共用函式庫匯出的符號（`llvm-readelf --dyn-syms`）；有外掛 ABI 的，讀外掛宣告的版本（Xorg 用 `tools/release/xorg-module-abi.py`）。
3. 有改 kernel 時：比對這次與上次建置的編譯警告（去掉行號），不得新增 `-Wcast-function-type-strict`（我們開了 kCFI）；原廠模組引用的符號要對照上游標頭差異。
4. 結果與結論寫進該版的 `docs/` 紀錄；有不相容就先修，或在發布說明列為已知問題。

### 3. 匯出補丁與同步配方（Mac）

```sh
git -C ~/Documents/Coding/begonia-publish.git fetch ssh://dev@192.168.64.4/home/dev/nura/pmaports \
  +begonia-release:refs/heads/begonia/pmaports
tools/release/sync-packages.sh ~/Documents/Coding/begonia-publish.git
ssh dev@192.168.64.4 'cd ~/nura/pmaports && git format-patch -1 --stdout' \
  > pmaports-patches/linux-7.4/NNNN-<說明>.patch
```

Kernel 有改時，同步更新 `begonia/kernel`（在 VM 的 kernel 樹用 commit-tree 重建「v7.4-rc5 快照＋begonia commit」分支，見 [porting/BUILD-ENV.md](porting/BUILD-ENV.md)）。

### 4. 建預製映像（VM）

先把腳本複製到 VM：`scp -r tools/release dev@192.168.64.4:~/release-tools`。

**先做第 5 步的 `build-apk-repo.sh`**：映像腳本要讀 `~/release/apk/aarch64/APKINDEX.tar.gz`（可用 `APKREPO=` 指定其他目錄）核對套件，沒有就停止。

```sh
cd ~/nura/pmaports
~/nura/venv/bin/pmbootstrap shutdown      # 先放掉殘留的 loop 裝置與掛載
~/nura/venv/bin/pmbootstrap -y zap        # 清掉舊 chroot
sh ~/release-tools/build-images.sh vX.Y.Z ~/release/vX.Y.Z
```

產映像前也要確認本機套件庫（`~/.local/var/pmbootstrap/packages/*/aarch64/`）沒有比配方新的撤回版本，有就移到 `~/nura/stale-pkgs-*/` 再 `pmbootstrap index`。2026-12-09 就發現 buffybox 3.6.0-r3 的子套件（`f0rmz`、`unl0kr*`）還留在套件庫。

注意（2026-12-09 第一次實際執行時修正）：deviceinfo 設了 sparse 與 4096 位元組扇區，`pmbootstrap install` 預設產出 Android sparse 映像，無法直接 loop 掛載。腳本因此以 `--no-sparse` 安裝、用 `losetup -b 4096` 掛載 p2 寫入 `/etc/begonia-release` 並檢查，最後用 `img2simg` 轉回 sparse（fastboot 刷 `userdata` 用）。上一次失敗的安裝留下 loop 裝置時，下一次會在 `mkfs.ext4 /dev/installp2` 失敗，先 `pmbootstrap shutdown`。

腳本會分別以 `kernel=csot`、`kernel=tianma` 執行 `pmbootstrap install --password 00000000`，寫入 `/etc/begonia-release`，檢查映像裡本專案套件（含修補過的官方套件）的 checksum 與 APKINDEX 相同、`/usr/lib/apk/repositories.d/90-begonia.list` 與 `/usr/lib/apk/keys/` 的公鑰存在，不符就停止。套件庫設定由 `device-xiaomi-begonia`（7-r29 起）提供，不加標籤（和 `postmarketos-repo-nightly` 相同，原因見 [docs/30](30-套件庫標籤與修正包更新-2026-12-09.md)），所以腳本不再改寫 world 或寫入套件庫設定；`-x11` 等子套件之後裝 Xfce 時由 install_if 自動帶入，不預裝。最後匯出 boot 與 rootfs 映像，產生 `vbmeta-disabled.img` 與 `SHA256SUMS`。

**至少要把 CSOT 版刷進手機驗證一次**：開機、登入（`user`／`00000000`）、Wi-Fi、`apk update` 能讀到 `eyesblue.github.io/begonia-linux/apk`、`apk upgrade -s` 沒有異常，以及**根檔案系統有沒有擴展到整個 `userdata`**：

```sh
df -h /                                   # 應接近 userdata 大小（約 52G），不是映像的 2.7G
lsblk -o NAME,SIZE,MOUNTPOINTS | grep loop0
journalctl -b | grep -i -A1 resize2fs     # 不可出現 "Please run 'e2fsck -f' first"
```

這個問題開機、登入、服務都看起來正常，不檢查就不會發現（2026-12-09 v0.1.0 第一次刷測、以及過去 ZenFone 5Z 都發生過）。原因：建映像後再掛載 rootfs 會讓最後掛載時間晚於最後檢查時間；initramfs 只跑 `e2fsck -p`（clean 時跳過），`resize2fs` 就拒絕擴展。`build-images.sh` 在卸載後跑 `e2fsck -fy` 避免；之後若再加任何修改映像的步驟，也要放在 `e2fsck -fy` 之前。

### 5. 更新 begonia 套件庫

```sh
sh ~/release-tools/build-apk-repo.sh ~/nura/pmaports ~/release/apk     # VM
```

產出 `aarch64/`（本專案套件、修補過的官方套件與簽章的 `APKINDEX.tar.gz`）與公鑰。放進 `apk-pages` 分支的 `apk/`（`aarch64/` 整個取代），推送。GitHub Pages 會發布到 `https://eyesblue.github.io/begonia-linux/apk/`。

#### 修補過的官方套件（照 pmaports 的 fork 慣例）

- **從 Alpine fork 的套件**（目前是 `temp/pulseaudio`、`temp/mesa`、`temp/xf86-input-libinput`、`temp/xf86-video-fbdev`（後兩者為 pmOS Xorg 21.1 重編，見 docs/38）；`temp/libva-v4l2_request` 是 masterxq 的 fork，Alpine 沒有這個套件，也用 `9999` 前綴）：開頭註解寫 fork 原因與上游狀態，`_pkgver` 是 Alpine 版本，`pkgver=9999$_pkgver`，`pkgrel` 從 0 起算。和 pmaports `extra-repos/systemd/` 的 fork 相同。
- **修改 pmaports 本身的套件**（NetworkManager、buffybox、`postmarketos-ui-buffyboard`）：在 pmaports 的 pkgrel 上遞增。
- **跟版**：每次發布前，比對 Alpine 與 pmaports 的版本（例如 `apk policy pulseaudio`、pmaports `origin/main` 的 APKBUILD）。官方有新版本或重編時，把修補重新套上、更新 `_pkgver` 或 pkgrel、重新編譯後發布；否則手機會一直停在本專案的舊版。
- **Mesa（`temp/mesa`）**：照搬 Alpine `main/mesa` 的 APKBUILD 與補丁，加 `begonia-panfrost-mtk-detile-bifrost.patch`；pmbootstrap 不展開 `$CARCH` 的 `case`，aarch64 的 makedepends（rust、libclc 等）另列在最上層。Alpine 每次改 mesa（含 pkgrel）都要同步配方、保留補丁重編，VM 冷建置約 72 分鐘；21 個子套件全部要放進套件庫（否則使用者從 Alpine 裝其他 mesa 子套件會版本衝突）。`build-apk-repo.sh` 讀 APKBUILD 時設 `CARCH=aarch64`，才列得到 `mesa-rusticl` 等依架構的子套件。
- **libva-v4l2_request**：跟 masterxq 的 `lisbon` 分支；更新時改 `_commit` 與日期。它需要 `temp/mesa` 的修正（未修的 Mesa 在 mpv 零複製時會崩潰），兩者要一起發布。
- **上游**：修正同時送上游（PulseAudio、Alpine aports、pmaports、buffybox）。上游發布後移除 fork，並在 Release 說明提醒使用者執行一次 `sudo apk upgrade -a`，把 `9999` 前綴的舊版換回官方版。

#### 刷測注意（2026-12-23）

- **同時接兩支手機時**：動手前核對機型（`/proc/device-tree/model` 為 MT6785）與 `/proc/cmdline` 的 `androidboot.serialno`；fastboot 指令一律加 `-s <序號>`，並先看 `getvar product` 是不是 `begonia`。兩支手機的 USB 網路都是 172.16.42.1，改走 Wi-Fi 並嚴格核對主機金鑰。
- **`boot` 與 rootfs 必須出自同一次建置**：`boot.img` 裡寫了檔案系統的 UUID，不同次建置混用會停在 initramfs 的救援 shell（USB 序列埠可登入，`/dev/cu.usbmodem*`）。以 `SHA256SUMS` 對照 GitHub 上的雜湊，不要只看資料夾名稱。
- 發布後，從上一個發布版實際執行一次 `apk update`、`apk upgrade` 並重開。

### 6. 建立 GitHub Release（Mac）

```sh
gh release create vX.Y.Z -R eyesblue/begonia-linux --title "begonia Console vX.Y.Z" \
  --notes-file release-notes.md \
  begonia-csot-boot.img begonia-csot-rootfs.img \
  begonia-tianma-boot.img begonia-tianma-rootfs.img \
  vbmeta-disabled.img SHA256SUMS
```

Release 說明要包含：風險警告、適用機型、帳號 `user`／密碼 `00000000`、這版的變更、已驗證與未驗證的項目。

### 7. 更新文件並推送

- 首頁兩種語言的版本表、下載連結。
- [porting/HISTORY.md](porting/HISTORY.md) 加上這一版。
- 推送 `main`、`begonia/pmaports`、`begonia/kernel`（有改時）、`apk-pages`。

## 版本號

`vMAJOR.MINOR.PATCH`。kernel 換主線版本（例如 7.4-rc5 → 7.4）時升 MINOR，套件修正升 PATCH。Release 說明裡列出對應的套件版本（kernel pkgver-pkgrel、device pkgrel）。
