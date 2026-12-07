# Linux 7.4-rc5 上機測試（2026-12-07，kernel 7.4_rc5-r0）

使用者要求「把新的系統核心推上去測試」：把 docs/27 準備好的 begonia-7.4 打包成套件，裝到手機上做回歸測試。

## 一、套件

- pmaports 分支 `begonia-7.4`（從 `begonia-7.3` 開出），提交 `d18053709d`；repo 匯出
  `pmaports-patches/linux-7.4/0024-linux-postmarketos-mediatek-mt6785-7.4_rc5-test.patch`（接在 linux-7.3/0023 之後）。
- `pkgver=7.4_rc5`、`pkgrel=0`。原始碼改用 torvalds 的 snapshot：
  `git.kernel.org/.../torvalds/linux.git/snapshot/linux-7.4-rc5.tar.gz`，寫法照 pmOS `linux-postmarketos-mainline` 7.4_rc4。
- 補丁：VM `wt-74`（begonia-7.4）的 220 個提交扣掉 vendor import（仍由 conn tarball 提供），
  匯出 0001–0219。0001–0218 檔名與 7.3 完全相同，0219 為 gen4m 的 7.4 修正。
- 安裝檔：`linux-postmarketos-mediatek-mt6785-7.4_rc5-r0.apk`（約 47 MiB，1205 個模組），kernel release `7.4.0-rc5`。

## 二、設定（olddefconfig 後少掉的 19 個選項）

- **binder**：7.4 移除 C binder，只剩 `ANDROID_BINDER_IPC_RUST`。pmaports `kconfigcheck.toml` 對 `>=7.4_rc1` aarch64
  的 waydroid／rust 類別要求 `ANDROID_BINDER_IPC_RUST=y`，pmOS mainline 7.4_rc4 也這樣開。
  因此開 `CONFIG_RUST=y`＋Rust binder，makedepends 加 `clang-libclang rust rust-bindgen rust-src rustfmt`（與 mainline 相同）。
  Rust binder 只提供 binderfs：沒有 `/dev/binder` 節點，掛載 binderfs 後有 binder、hwbinder、vndbinder（Waydroid 本來就用 binderfs）。
- 其他 17 個：KVM／VMA lock／MMU gather 等架構自動選項（7.4 改為無條件或改名）、`GOOGLE_*`（移到 `drivers/firmware/coreboot`，手機不用）、
  `VIDEO_MAX96712`（手機不用）、`RUSTC_SUPPORTS_ARM64`、`CPU_LITTLE_ENDIAN`（改名）。不需處理。
- `ARM64_BTI_KERNEL` 變成關閉：7.4 在 clang ≥ 21 時停用（`depends on !CC_IS_CLANG || CLANG_VERSION < 210000`，LLVM issue 215547），
  Alpine 是 clang 23，上游決定，pmOS mainline 也沒有開。
- 提交的 config 是實際建置後的完整結果（取自套件的 `/boot/config`）。

## 三、建置

- `pmbootstrap build --force`：11:00 開始、19:44 完成（約 8 小時 45 分，CPU 時間 32 小時），記憶體峰值 1.4 GiB、swap 峰值 520 MiB。
  7.4 是全新原始碼，ccache 用不上，所以比 7.3 的小改版慢很多。VM 只有 4 vCPU（UTM 設定 `MemorySize` 2048、`CPUCount` 4）。
- 注意：docs/27 的 `out74` 驗證建置是用 VM 本機的 Ubuntu clang 18，pmbootstrap 套件用的是 Alpine clang 23。

## 四、上機

- 備份：換裝前的 boot 分割區 `local/backups/boot-7.3.7-r21-d19-20261207.img`（sha256 `48418d53…`）。
- `apk add --allow-untrusted` 自動重做 initramfs 並刷 boot，重開一次就進系統（kernel `#1`）。
- 回歸測試（與 7.3.7-r21 開機狀態逐項比對）：

| 項目 | 7.3.7-r21 | 7.4_rc5-r0 |
|---|---|---|
| 開機狀態 | running，無失敗服務 | 相同 |
| 載入模組 | 97 | 97（7.3 載入的 108 個模組名稱 7.4 都有） |
| dmesg 錯誤 | 3（WMT 開機逾時，已知） | 相同 3 行 |
| dmesg 警告 | 22 | 17 |
| Wi-Fi | 已連線 | 已連線，5745 MHz、433 Mbit/s、ping 閘道 0% 遺失 |
| 藍牙 | Powered | hci0 UP RUNNING |
| 背光 | 1503 | 1503 |
| 螢幕／GPU | DSI-1 connected、panfrost | 相同 |
| 感測器（IIO） | 9 個 | 9 個，加速度、光感、距離、磁力有讀值 |
| 音效 | 1 張卡 | UCM HiFi 可用，ALSA 播放與錄音成功 |
| 充電 | — | 91%、Charging，mt6360 online |
| 溫度區 | 19 個 | 19 個 |
| binder | `/dev/binder`（C） | binderfs（Rust） |

- 尚未測：觸控與 Xfce 自動旋轉（需使用者在場）、喇叭／耳機實際聲音、長時間 Wi-Fi 與換鑰、熄屏與 s2idle、關機與關機充電、USB OTG、SD 卡。

## 五、回到 7.3 的方法

- 手機上：`apk add --allow-untrusted linux-postmarketos-mediatek-mt6785-7.3.7-r21.apk`（VM `~/.local/var/pmbootstrap/packages/edge/aarch64/`）後重開。
- 開不了機：fastboot 刷 `local/backups/boot-7.3.7-r21-d19-20261207.img`。注意 7.3 的模組已被 7.4 套件取代，刷回 boot 後還要再裝 r21 套件。
