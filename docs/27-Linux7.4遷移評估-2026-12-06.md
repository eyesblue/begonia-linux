# 遷移到 Linux 7.4 的評估（2026-12-06）

現況：手機跑 7.3.7-r20（v7.3.7 之上 218 個提交，分支 `begonia-7.3`）。docs/05 是 11-30 從 6.16 出發的舊評估，
docs/18 記錄當時選 7.3 而不選 7.4 的決定。這份只評估，沒有建置或刷機。

## 一、上游現況（2026-12-06 查證）

| 項目 | 狀態 |
|---|---|
| 主線 7.4 | **v7.4-rc5**（2026-11-29）；照慣例約 12 月中下旬發布，年底假期可能多一個 rc（**未確認**） |
| 7.3 穩定版 | 7.3.8（2026-12-06），仍在維護；非長期版，通常在 7.4 發布後幾週停止維護 |
| 長期版（LTS） | 最新是 6.18。7.4 是 2026 年最後一版，依慣例可能成為 LTS，但要等 kernel.org 宣布（**未確認**） |
| mt6785-mainline（gitlab.postmarketos.org） | 仍只有 `6.16`、`7.1`（`811c3c80`）、`battery-downstream`，沒有 7.3／7.4 |
| kalpak（rosemary，同 SoC） | `main` 是 7.3.4，最後提交 2026-11-28 |
| Z01R | 已在 7.4（`7.4_rc1_git20261102_p61`） |

結論：沒有任何上游的 MT6785 7.4 分支可以跟，遷移一樣由我們自己 rebase。

## 二、試搬：218 個提交逐一套到 v7.4-rc5

方法：在 VM 的 bare repo 用 `git merge-tree --write-tree --merge-base` 逐一模擬 cherry-pick，沒有建立工作樹、沒有編譯。
腳本與完整結果：`local/logs/eval74/sim74.sh`、`sim74.out`。

- **199 個直接套用，19 個衝突，0 個已被上游收錄**。
- 衝突的實際來源只有 8 處，其餘 11 個是前面跳過後，改同一個 `mt6785-xiaomi-begonia-common.dtsi` 的連鎖衝突：

| 檔案 | 7.4 上游變化 | 影響 |
|---|---|---|
| `drivers/rtc/rtc-mt6397.c`（reboot-mode 進 fastboot） | 新增 RTC spare 位元組的 nvmem（+93 行） | 要重新接上；上游 nvmem 用的是 RTC_AL_* 高位元組，LK 讀的是 RTC_PDN1 bit 13，**不能直接取代**我們的補丁 |
| `drivers/watchdog/mtk_wdt.c`（panic 重置保留 DRAM） | 大改（+182／-？，新增 mt6589、mt8167、init／deassert 流程） | 需要對新結構重寫 |
| `drivers/iio/light/stk3310.c`（runtime PM） | 加入 chip_info 與 STK36C61（+203） | 需要重寫，但上游沒有 runtime PM，還是要帶 |
| `mediatek,mt6397.yaml`（system-power-controller） | 新增 `#sound-dai-cells`、RTC nvmem-layout、efuse | 機械式 |
| `leds-lm36274.c`、`generic-adc-battery.c` | 全樹改用 `devm_kzalloc_obj()` | 機械式 |
| `drivers/misc/Makefile`（接上原廠 Wi-Fi） | 多一行 | 機械式 |
| `mt6785.dtsi`（efuse、LVTS、溫度區） | 前一個衝突連帶 | 機械式 |

- 編譯層面：cfg80211 在 7.3→7.4 只「新增」選用的 ops（`update_beacon`、`*_unlocked` 等），沒有改既有簽名，
  原廠 gen4m 預期只需小修（**未編譯確認**）。顯示、SoC、電源域、UFS、IOMMU、SMI、音效、時脈目錄在 7.3.7→7.4-rc5 之間
  共 145 檔變動，文字上都合得進去，語意上的回歸要靠實機驗證。
- 對比 docs/05（6.16 起跳）：當時編譯 80 個錯誤、Wi-Fi 要大改；這些 7.x API 調整已在 7.3 rebase 時做完，這次的量小很多。

## 三、好處與代價

好處：
1. **支援期**：如果 7.4 成為 LTS，可以用好幾年；7.3 預計 2027 年初就停止維護，之後還得再搬一次。
2. **與 Z01R 同基底**：ZenFone 已在 7.4，共用的使用者空間與日後的 kernel 經驗可以互通（docs/22）。
3. 7.4 新增的 RTC nvmem，日後可能可以把 fastboot 旗標改成標準 nvmem-reboot-mode（要先確認 LK 能否改讀 spare 位元組，**未確認**）。

代價與風險：
1. **7.4 還是 rc**：現在搬是在不穩定的基底上，正式版前還會有 rc6～rc7 的變動。
2. **全部重新驗證**：開機畫面交接（docs/20，100 輪）、閒置自行重置（10 輪）、Wi-Fi 換鑰、熄屏電源域、UFS、溫度與充電保護、
   真正關機（r20）、音效、藍牙。開不了機時要使用者進 fastboot 救回（這台不支援 `fastboot boot`）。
3. **空間**：VM 剩 63 GB。新的工作樹＋建置約 9 GB；依 AGENTS.md 最多兩個 kernel 工作樹，要先封存、移除不再維護的 `wt-71`
   （7.1 已停止維護，分支與 stash 保留，只移除工作樹與 `out71` 建置輸出約 7 GB）。

## 四、建議

**現在先準備，7.4 正式版發布後再換手機上的 kernel。**

1. 現在：在 VM 建 `begonia-7.4` 分支（基於最新 rc），解 8 處衝突、編譯、處理連結錯誤，用目前 config `olddefconfig`。
   手機繼續跑 7.3.7-r20，必要時追 7.3.x 穩定版。
2. 7.4 正式版發布：rebase 到 v7.4，打包 `linux-postmarketos-mediatek-mt6785` 7.4.0，先備份 boot，上機跑一輪完整回歸（清單同上），
   需要使用者在場的只有「開不了機時救回」。
3. 7.4 若宣布為 LTS，之後只追 7.4.y；若不是，再評估要不要停在 7.4 或繼續追新版。

不建議現在就把手機換成 rc：手機已穩定，而 rc 期間的回歸要分清楚是上游還是我們的問題，成本高。

## 五、準備結果（2026-12-07）

使用者同意「先準備」。VM 端已完成，手機仍跑 7.3.7-r21。

- 空間整理：`wt-71` 以 `git worktree remove` 移除，分支 `begonia-7.1-battery-v2` 保留；
  `out71` 刪除前已封存 config、System.map、HEAD 資訊與 SHA256SUMS 到 `~/nura/eval/archive-71/`。
  目前兩個 kernel 工作樹：`wt-73`（begonia-7.3）、`wt-74`（begonia-7.4）。
- `begonia-7.4`：基於 v7.4-rc5，220 個提交（7.3 的 218 個＋0218 開機亮度＋gen4m 7.4 修正 04b2312f78）。DTS 與 begonia-7.3 相同。
- 衝突處理（皆保留上游 7.4 的新寫法，再補回我們的功能）：
  - `lm36274_bl.c`、`generic-adc-battery.c`：改用 7.4 的 `devm_kzalloc_obj(s)`。
  - `rtc-mt6397.c`：保留上游 nvmem spare 位元組，再加上我們的 reboot-mode（RTC_PDN1 bit 13，與 nvmem 不重疊）。
  - `mtk_wdt.c`：併入 7.4 重構，DDR reserve 與 panic notifier 保留，start/stop 改讀改寫以保住 DDR_RESERVE 位元。
  - `stk3310.c`：配合 7.4 新增 stk36c61 的 `chan->address` 寫法。
  - `drivers/misc/Makefile`、`mediatek,mt6397.yaml`：兩邊都保留。
- 設定：pmaports config 經 `olddefconfig`，少了 19 個選項，主要是 C binder 已移除（7.4 只剩 Rust binder）、
  `VIDEO_MAX96712` 等；打包前要再檢查。
- 編譯：`Image.gz modules dtbs` 完成，0 個錯誤、0 個警告、modpost 無警告，1205 個模組；
  vendor 的 btif、wmt_drv、btmtk_wmt、wlan_gen4m 都編得出來。
  只有 gen4m 要改（04b2312f78）：cfg80211 金鑰 ops 的 `bool pairwise` 改為 `enum nl80211_key_type`
  （照 mac80211 寫法換算），以及 `ndo_do_ioctl` 移除（7.3 上只剩 ieee802154 呼叫，gen4m 的 hook 本來就不會被叫到）。
  兩處都以 `KERNEL_VERSION(7, 4, 0)` 區隔，不影響 7.3。
- VM 注意：VM 實際只看到 2 GiB RAM，產生 BTF 時被 OOM 殺掉；已加 swap（共 8 GiB，寫入 fstab）並開 linger。

尚未做：未上機（依建議等 7.4 正式版）、未打包、binder 與 19 個消失選項的檢查。
