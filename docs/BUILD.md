# 從原始碼建置 kernel 與系統映像

[English](BUILD.en.md) · [回首頁](../README.zh-TW.md)

本頁說明如何下載本專案的 Nura（postmarketOS）套件配方，自己編出 kernel 套件與完整系統映像。只想安裝現成映像請看 [INSTALL.md](INSTALL.md)。

## 原始碼在哪裡

| 內容 | 位置 | 說明 |
| --- | --- | --- |
| 套件配方（pmaports） | 分支 [`begonia/pmaports`](https://github.com/eyesblue/begonia-linux/tree/begonia/pmaports) | 官方 Nura pmaports `main` 加上本專案的 12 個 commit（第 9 個移除 temp/onboard，第 10 個加入登入提示與 `begonia-upgrade`，第 11、12 個調整修補過的官方套件的發布方式，最後採用 pmaports 的 fork 版號與不加標籤的套件庫）。**建置映像只需要這個分支**，kernel 補丁都在配方裡 |
| 配方快照 | 本分支 [`packages/`](../packages/) | 與 `begonia/pmaports` 同步的套件目錄副本，方便直接瀏覽與比對 |
| Kernel 原始碼樹 | 分支 [`begonia/kernel`](https://github.com/eyesblue/begonia-linux/tree/begonia/kernel) | Linux v7.4-rc5 快照加上全部 begonia 補丁（每個補丁一個 commit），方便閱讀、bisect 或單獨編 kernel |
| 歷次補丁 | [`pmaports-patches/`](../pmaports-patches/) | 開發過程中每次改版從 pmaports 匯出的補丁，依 kernel 系列分資料夾 |

配方內的套件：

| 套件 | 版本 | 用途 |
| --- | --- | --- |
| `linux-postmarketos-mediatek-mt6785` | 7.4_rc5-r4 | Kernel（v7.4-rc5＋mt6785-mainline＋begonia 補丁，共 224 個補丁） |
| `device-xiaomi-begonia` | 7-r29 | 裝置套件：deviceinfo、開機參數、韌體相依、UCM、服務與子套件、套件庫設定 |
| `firmware-xiaomi-begonia` | 20260618-r1 | Wi-Fi／藍牙（CONNSYS）與觸控韌體 |
| `buffybox` | 3.6.0-r2 | buffyboard 螢幕鍵盤（加了兩個修正） |
| `postmarketos-ui-buffyboard` | 4-r2 | 文字介面 UI（修 systemd unit） |
| `networkmanager`（systemd extra repo） | 99991.58.0-r3 | 修 nm-initrd-generator 在 POSIX sh 下執行 |
| `pulseaudio`（temp/） | 999917.0-r0 | 修登出時中止（藍牙音訊模組；只有裝圖形介面或藍牙耳機才會用到） |

後四個是修補過的官方套件，版號照 pmaports 的 fork 慣例（Alpine fork 用 `9999` 前綴，pmaports 套件遞增 pkgrel），官方更新時要重新套上修補並編譯（見 [PACKAGES](PACKAGES.md#修補過的官方套件)、[RELEASE](RELEASE.md)）。

各項修改的原因與證據見 [移植問題索引](porting/README.md)。

## 1. 準備建置環境

- **ARM64 或 x86_64 Linux**。本專案使用 UTM 裡的 Ubuntu 24.04 ARM64 VM（4 核、8 GB RAM 加 swap）。
- `pmbootstrap` 3.12 以上（本專案用 3.12.1），依 [pmbootstrap 安裝說明](https://docs.nura.eco/pmbootstrap/main/installation.html) 安裝。
- **磁碟空間**：至少 15 GiB 可用，建議 30 GiB 以上（kernel 建置樹加 ccache）。
- **時間**：kernel 第一次（冷）建置在 4 核 VM 上約需數小時（7.4 首次約 9 小時）；之後的增量建置約 30～50 分鐘。

## 2. 取得配方並初始化

```sh
git clone --single-branch --branch begonia/pmaports \
  https://github.com/eyesblue/begonia-linux.git begonia-pmaports
cd begonia-pmaports

ports=$PWD
work="$HOME/begonia-pmb-work"
config="$HOME/begonia-pmb.cfg"
pmb() { pmbootstrap -c "$config" -p "$ports" -w "$work" "$@"; }

pmb init
```

`pmb init` 的選擇：

| 問題 | 選擇 |
| --- | --- |
| Channel | `edge` |
| Vendor／Device | `xiaomi`／`begonia` |
| Kernel | `csot`（CSOT 面板）或 `tianma`（Tianma 面板） |
| User interface | `buffyboard`（文字介面＋螢幕鍵盤，與預製映像相同） |
| systemd | 是（`systemd`） |
| 使用者名稱 | `user`（密碼在 `install` 時設定） |

建議把 `ssh_keys` 設成 `False`，否則你電腦的 SSH 公鑰會被放進映像（`pmbootstrap config ssh_keys` 只能設成 True，要直接改設定檔的 `ssh_keys = False`）。

## 3. 建置套件

```sh
pmb build linux-postmarketos-mediatek-mt6785      # 最久，冷建置需數小時
pmb build device-xiaomi-begonia firmware-xiaomi-begonia
pmb build buffybox postmarketos-ui-buffyboard
pmb build networkmanager pulseaudio
```

其實 `pmb install` 會自動建置缺少或過時的套件（`build_pkgs_on_install = True`）。分開建置比較容易看出是哪個套件失敗。

確認 kernel 設定符合 Nura 要求：

```sh
pmb kconfig check linux-postmarketos-mediatek-mt6785
```

## 4. 產生系統映像

```sh
pmb install --password 00000000
pmb export "$PWD/export"
```

`export` 目錄會有：

| 檔案 | 用途 |
| --- | --- |
| `boot.img` | kernel＋initramfs＋DTB，刷到 `boot` 分割區 |
| `xiaomi-begonia.img` | 含 `/boot` 與 `/` 兩個子分割區的系統映像，刷到 `userdata` |

產生停用驗證的 vbmeta（只需做一次）：

```sh
avbtool make_vbmeta_image --flags 2 --padding_size 2048 --output vbmeta-disabled.img
```

刷寫方式與預製映像相同，見 [INSTALL.md](INSTALL.md#5-刷寫)。

## 5. 預製映像的發布流程

專案每次發布時的步驟（維護者用），詳見 [RELEASE.md](RELEASE.md)：

1. 在 `begonia/pmaports` 提交套件修改（pkgrel 遞增、`pmbootstrap checksum`）。
2. 建置套件，在實機安裝驗證。
3. 同步 `packages/` 快照與 `pmaports-patches/`。
4. 分別以 `kernel=csot`、`kernel=tianma` 執行 `install`、`export`。
5. 產生 `SHA256SUMS`，建立 GitHub Release 並上傳。
6. 更新 begonia 套件庫（GitHub Pages）。
7. 更新首頁版本表與文件。

## 6. 只編 kernel（不用 pmbootstrap）

適合要改驅動、bisect 的開發者。`begonia/kernel` 分支的程式碼與配方套用補丁後的結果相同，kernel 設定檔在配方的 `config-postmarketos-mediatek-mt6785.aarch64`。

需求：clang／lld（LLVM）、Rust 工具鏈與 bindgen（kernel 開了 Rust binder）、pahole、bison、flex、OpenSSL 開發檔、libelf。

```sh
git clone --single-branch --branch begonia/kernel \
  https://github.com/eyesblue/begonia-linux.git begonia-kernel
cd begonia-kernel
out=../begonia-kernel-out; mkdir -p "$out"
cp ../begonia-pmaports/device/testing/linux-postmarketos-mediatek-mt6785/config-postmarketos-mediatek-mt6785.aarch64 "$out/.config"
make O="$out" ARCH=arm64 LLVM=1 olddefconfig
make O="$out" ARCH=arm64 LLVM=1 -j"$(nproc)" Image.gz modules dtbs
```

注意：

- **Image 與模組必須來自同一次建置**，不能用 `KERNELRELEASE=` 硬套舊版本字串，否則模組載入失敗（見 [移植問題：建置](porting/BUILD-ENV.md)）。
- 設定檔內有 `CONFIG_CC_VERSION_TEXT` 等工具鏈資訊；用不同版本的 clang 執行 `olddefconfig` 會改到這些行，提交回配方前只保留你真正要改的選項。
- DTB 有兩個：`mediatek/mt6785-xiaomi-begonia-csot.dtb`、`mediatek/mt6785-xiaomi-begonia-tianma.dtb`。
- 要上機測試，建議還是打包成 apk 用 `apk add` 安裝，由 `mkinitfs` 產生並寫入 boot 分割區。
