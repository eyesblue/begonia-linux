# 顯示、背光與 GPU

[回移植文件索引](README.md)

本頁涵蓋面板（nt36672a）、DSI、背光（LM36274）、mediatek-drm、simpledrm、熄屏／亮屏（DPMS）、MM 電源域、
console 字型與熄屏、Panfrost GPU，以及影片硬體解碼評估。開機畫面交接（偶發黑屏、閃爍、simple-framebuffer）
的完整調查在 [BOOT.md](BOOT.md) BOOT-07～BOOT-09；電源鍵的按鍵處理本身（keyd）也見 BOOT-20。

補丁編號說明：未特別註明時指 7.3／7.4 系列編號（7.4 套件含 0001～0222）。7.1 系列在 7.1-r21 重排過：
7.1 的 0018 → 0134、7.1 的 0030 → 0145、7.1 的 0031 → 0146、7.1 的 0038 → 0153、7.1 的 0039 → 0154。

## 現況一覽

| 功能 | 狀態 | 相關補丁／套件 | 最後驗證 |
| --- | --- | --- | --- |
| CSOT 面板顯示 | ✅ 可用 | 0174、0193、0194、`panel-novatek-nt36672a` | 7.4_rc5-r2（2026-12-08） |
| Tianma 面板 | ⚠️ 未驗證（使用者決定不測） | `device-xiaomi-begonia-kernel-tianma` | 無實機 |
| 背光與亮度記憶 | ✅ 可用 | 0088～0094、0145、0218 | 7.4_rc5-r0：1503、systemd-backlight 還原 |
| 開機時亮度（DT 預設 1503） | ✅ 可用 | 0218 | 7.3.7-r21、7.4_rc5 |
| 開機畫面交接（無黑屏／閃爍） | ✅ 可用 | 0177、0178（見 BOOT-09） | 7.3.7-r5 100 輪；7.4 只測 10 輪 |
| 熄屏／亮屏（DPMS） | ✅ 可用 | 0183、0184、0195、0196 | 7.4_rc5-r2 DPMS 12 輪（使用者在場） |
| 熄屏時 MM 電源域關閉 | ✅ 可用 | 0184 | 7.3.7-r16 |
| console 字型 16×32、5 分鐘熄屏 | ✅ 可用 | `fbcon=font:TER16x32 consoleblank=300` | device 7-r7 起 |
| Xorg（DRM 卡號互換） | ✅ 可用 | `device-xiaomi-begonia-x11`（device 7-r11） | 7.4_rc5（Xfce 登入、旋轉） |
| GPU（Mali-G76 MC4，Panfrost） | ✅ 可用（GLES 3.1） | 0067、0068、0192 | 7.4_rc5-r0 |
| GPU `DATA_INVALID_FAULT` | ⚠️ 出現過一次、無法重現 | — | glmark2 全套無錯（7.3.7-r18） |
| 影片硬體解碼 | ✅ v0.1.2 起可用（mpv 經 VA-API 零複製；Chromium 硬解要 libva r3 加 temp/mesa r1（未發布），YouTube 需擋 AV1；Firefox、Parole 仍軟解／CPU 轉換） | 0225～0231、`temp/libva-v4l2_request`、`temp/mesa` | [docs/31](../31-影片硬體解碼上機-2026-12-11.md)、NOT-SUPPORTED NS-11 |
| 影片硬體編碼（H.264／HEVC） | 🧪 實驗版 kernel 7.4_rc5-r8 可用（720p／1080p；4K 不可用；只有 CBR）；未併入發布 | 0233～0237（pmaports 分支 `begonia-venc`） | [docs/33](../33-影片硬體編碼上機-2026-12-15.md) |

## 硬體與驅動

- **面板**：Novatek NT36672A TDDI（觸控與顯示同一顆），CSOT 與 Tianma 兩種供應商；測試機為 CSOT。
  驅動 `panel-novatek-nt36672a`，DTB 分成 `mt6785-xiaomi-begonia-csot`／`-tianma`，由
  `device-xiaomi-begonia-kernel-csot`／`-kernel-tianma` 子套件選擇（`$pkgname-kernel-any`＋`provider_priority`，同 `device-lenovo-21bx`）。
  解析度 1080×2340。LCD bias 由 LM36274 提供（vboost 5.8 V、vpos／vneg 5.5 V，0194）。
- **顯示路徑**：mediatek-drm（OVL0、OVL0_2L、RDMA0、COLOR0、CCORR0、AAL0、GAMMA0、DITHER0、POSTMASK0、DSI0），
  MIPI DSI video mode，DSI PHY `mediatek-mipi-tx`。mmsys／mutex（`MTK_MMSYS=y`、`MTK_CMDQ=y`），SMI common／larb0／larb1，
  MM IOMMU（`mtk_iommu`）。全部在 MM 電源域。mt6785-mainline 的 0021（mmsys routing）、0022（drm MT6785）、0028～0030（SMI）、0032／0033（IOMMU）。
- **LK 開機畫面**：framebuffer 0x7d9b0000、大小 0x2250000（`/chosen/atag,videolfb`，`reserved-memory/mblock-15-framebuffer`），
  LK 跳進 kernel 時 OVL 仍在讀它、背光已關。
- **simpledrm**：`/chosen/framebuffer@7d9b0000`（0178），在 mediatek-drm 接手前持有 12 個顯示時脈與 MM 電源域。
- **背光**：TI LM36274（ti-lmu MFD），I2C `11007000.i2c`，驅動 `lm36274_bl`（mt6785-mainline 0088 把主線 `leds-lm36274` 改為 backlight 驅動、
  0089 加 ramp／ovp／指數模式；`lm36274_bl.c` 不是主線驅動）。DT `max-brightness = <1879>`、`ti,exponential-mode`、`default-brightness = <1503>`（0218）。
  sysfs 名稱 `lm36274-backlight`，裝置 `lm36274-backlight.0`（0145）。
- **GPU**：Mali-G76 MC4，Panfrost，Mesa 26.3.1；電源域 mfg、mfg_async、mfg_core0～3；OPP 只留原廠 16 個（270～900 MHz，0192）。
- **initramfs 模組**（`modules-initfs`）：`mediatek-drm`、`panel-novatek-nt36672a`、`phy-mtk-mipi-dsi-drv`、`ti-lmu`、`lm36274_bl`、`lm363x-regulator`。

## 問題與解法

### DISP-01 面板驅動：7.3 rebase 的 `mipi_dsi_multi_context` 衝突

| 項目 | 內容 |
| --- | --- |
| 症狀 | rebase 到 7.3 時 begonia 的面板初始化序列與上游驅動衝突。 |
| 根因 | 上游 a89d9a327d 把 nt36672a 驅動改寫成 `mipi_dsi_multi_context` 函式風格。 |
| 解法 | begonia（CSOT／Tianma）的初始化序列改寫成同風格的函式。 |
| 補丁／套件 | 併入 7.3.7-r0 的 rebase（mt6785-mainline 面板支援補丁）。 |
| 上游查證 | 上游 a89d9a327d。 |
| 驗證 | CSOT 面板顯示正常。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第三節 |

### DISP-02 Tianma 面板無法實測

| 項目 | 內容 |
| --- | --- |
| 症狀 | 測試機為 CSOT 面板，Tianma 版本從未上機。 |
| 根因 | 沒有 Tianma 實機。 |
| 解法 | 提供 `device-xiaomi-begonia-kernel-tianma` 子套件；DT／驅動的 init 序列、時序與原廠一致，bias 與 reset 脈衝也已對齊原廠（0193、0194）。2026-12-05 使用者決定 Tianma 不用處理。 |
| 補丁／套件 | `device-xiaomi-begonia-kernel-tianma`、0193、0194。 |
| 上游查證 | 原廠 kernel；mt6785-mainline（Dinolek，nura/pmaports!8852 有兩種面板子套件）。 |
| 驗證 | 無法實測。 |
| 狀態 | 未驗證（使用者決定不做） |
| 原始紀錄 | [docs/06](../06-Linux7.1移植與Wi-Fi-2026-12-01.md)「升級注意」；[docs/13](../13-硬體盤點-2026-12-01.md)；[docs/16](../16-交接-2026-12-02.md)；[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) 第六節；[docs/24](../24-周邊收尾-2026-12-05.md) 開頭 |

### DISP-03 7.3 面板不亮：DSI HS clock 未開（`prepare_prev_first`）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 7.3 首次開機 `Wait DSI IRQ(0x00000002) Timeout`、`sending dcs data ff 25 failed: -62`，面板不亮、畫面無文字。 |
| 根因 | 上游 3e191eddbd（7.2，已回補 stable 7.1.x）「drm/mediatek: mtk_dsi: Enable HS clock only at pre-enable」。begonia 沒有 `MIPI_DSI_MODE_LPM`，DCS 命令用 HS 送；面板 prepare 比 DSI pre_enable 早，HS clock 還沒開。 |
| 解法 | nt36672a 設 `prepare_prev_first`，讓 DSI 先 pre_enable。副作用：面板也會比 DSI post_disable 先 unprepare，見 DISP-11。 |
| 補丁／套件 | 0174-drm-panel-novatek-nt36672a-Set-prepare_prev_first.patch（kernel 提交 `479ca141ad`，7.3.7-r0）。 |
| 上游查證 | 上游 3e191eddbd；同類修正 0a08168d2d「drm/panel: ebbg-ft8719: Set prepare_prev_first」。 |
| 驗證 | 畫面、背光、fbcon 文字正常（使用者確認）。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第七節之 2 |

### DISP-04 背光亮度無法記住（ti-lmu 子裝置編號每次不同）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 每次開機亮度回到預設 800/1879；systemd-backlight 每次存成不同檔名。早期靠 `console-local.service` 強制最大亮度。 |
| 根因 | 背光名稱固定為 `lm36274-backlight`，但 mt6785-mainline 的 Dinolek 提交把 ti-lmu 子裝置改成 `PLATFORM_DEVID_AUTO`，編號隨 probe 順序變動，udev `ID_PATH`（`…lm36274-backlight.5/.6/.7.auto`）每次不同，systemd-backlight 以 ID_PATH 命名存檔，對不上。（docs/07 原本寫成「背光名稱每次不同」，docs/12 更正。） |
| 解法 | ti-lmu 子裝置改回主線的固定 id 0，背光固定為 `lm36274-backlight.0`；`console-local.service` 從手機與 `rootfs-local/` 移除。7.4 rebase 時 `lm36274_bl.c` 因全樹改用 `devm_kzalloc_obj()` 機械式衝突，已改用新 API。 |
| 補丁／套件 | 0145-mfd-ti-lmu-register-the-cells-with-fixed-ids-again.patch（7.1 的 0030，kernel 7.1-r27）。 |
| 上游查證 | 主線 ti-lmu（固定 id 0）、systemd `backlight.c`、主線 `leds-lm36274.c`。待回饋：ti-lmu 固定 id（mt6785-mainline 端）。 |
| 驗證 | r27 關機存成 `platform-11007000.i2c-platform-lm36274-backlight.0:backlight:lm36274-backlight`，r28 開機由同一檔案還原；7.4 背光 1503 還原正常。 |
| 狀態 | 已解決（7.1-r27 起） |
| 原始紀錄 | [docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)；[docs/12](../12-自寫機制清查-2026-12-01.md)「需要再確認」；[docs/13](../13-硬體盤點-2026-12-01.md)；[docs/14](../14-已知問題第二輪-2026-12-01.md)「背光亮度」；[docs/16](../16-交接-2026-12-02.md)；[docs/27](../27-Linux7.4遷移評估-2026-12-06.md) 第二、五節 |

### DISP-05 開機一開始螢幕很暗（DT 預設亮度）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 使用者回報開機一開始很暗，過一陣子才變亮。 |
| 根因 | DT `default-brightness = <800>`、`max-brightness = <1879>`、`ti,exponential-mode`，指數模式下 800 約只有滿刻度 4%。驅動在 initramfs 約 1.5 s 載入，到 rootfs 的 `systemd-backlight@backlight:lm36274-backlight` 還原（約 7 s）之間都停在 800。存檔與還原本身正常（DISP-04）。 |
| 解法 | DT 預設 800 → 1503（1879 的 80%）。維持「DT 預設值＋systemd-backlight 還原」的上游架構，不另寫服務。 |
| 補丁／套件 | 0218-arm64-dts-mediatek-begonia-raise-the-default-backlig.patch；kernel 7.3.7-r21（pmaports `502bd7a51a`，匯出 `pmaports-patches/linux-7.3/0023-linux-postmarketos-mediatek-mt6785-7.3.7-r21-brighter.patch`）；cherry-pick 到 `begonia-7.4`（`2068d7ffc6`）。 |
| 上游查證 | Linux 上游沒有其他 in-tree DT 用 `ti,lm36274-backlight`；800 來自 mt6785-mainline begonia「Enable backlight」提交（Dinolek）；pmOS initramfs 沒有亮度選項，唯一碰亮度的 `postmarketos-mkinitfs-hook-maximum-attention` 是除錯用，不適用。 |
| 驗證 | 先只換 dtb（cpp＋dtc 直接編，反編譯比對只差這個值）試 1315（70%）與 1503（80%），使用者選 80%；r21 安裝後 DT 預設 1503、系統還原 1503、`running`。備份 `local/backups/boot-r20-r19-pre-brightness.img`（sha256 `2dc5de87…`）、`boot-r20-1503test.img`。 |
| 狀態 | 已解決。使用者存的亮度若低於 80%，進系統時會從 80% 降下來；LK 的 Redmi 畫面亮度由 bootloader 決定，不在範圍。 |
| 原始紀錄 | [docs/28](../28-開機亮度-2026-12-07.md) |

### DISP-06 LK 跳進 kernel 前關背光

| 項目 | 內容 |
| --- | --- |
| 症狀 | 交棒後到 kernel 背光驅動起來前畫面全黑。 |
| 根因 | LK 在跳進 kernel 前關背光（`leds_deinit: LEDS off`）。 |
| 解法 | 無需修改；不能用背光亮否判斷 kernel 是否在跑。背光驅動放在 initramfs（約 1.2～1.5 s 起來）。 |
| 補丁／套件 | 無。 |
| 上游查證 | 無。 |
| 驗證 | 觀察 LK log。 |
| 狀態 | 已知行為 |
| 原始紀錄 | [docs/18](../18-Linux7.3-rebase-2026-12-03.md) 第六節 |

### DISP-07 開機偶發沒畫面：mtk-smi larb NULL 解參考

| 項目 | 內容 |
| --- | --- |
| 症狀 | 約 5 次開機 1 次停在 bootloader logo，`/dev/fb0` 沒出現，buffyboard 一直重啟，電源鍵無作用；`mtk_smi_larb_config_port_gen2_general` NULL 解參考（呼叫來源 `mediatek_drm` probe 的 `pm_runtime_get_suppliers()`，同時 mtk-iommu 正在綁定 larb）。當機後 `systemctl reboot` 也卡在關機。 |
| 根因 | `larb->mmu` 要在 IOMMU 綁定後才設定，DRM 先把 larb 喚醒就 oops。 |
| 解法 | 原樣移植 linux-next `dfadc8ba7d2d`「memory: mtk-smi: fail larb runtime resume until component bind」（Canonical，MT8183／MT8188 同堆疊，Yong Wu 審過，標 stable）。 |
| 補丁／套件 | 0134-memory-mtk-smi-fail-larb-runtime-resume-until-compon.patch（7.1 的 0018，kernel 7.1-r11）。 |
| 上游查證 | linux-next `dfadc8ba7d2d`（當時主線 7.1 尚無）。 |
| 驗證 | r11 連續 6 次重開正常；以 1/5 機率而言只是改善證據，之後的 100 輪交接測試（BOOT-09）也沒再出現。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/11](../11-已知問題修正-2026-12-01.md)「開機偶發沒有畫面」 |

### DISP-08 IOMMU 接手時讀不到 LK 開機畫面（lk-splash 直接對映）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 開機約 10 筆 `mtk-iommu: fault type=0x5 … larb=0 port=3`、`larb=1 port=2`；`IOMMU driver was not able to establish FW requested direct mapping`。 |
| 根因 | LK 讓 OVL0／OVL0_2L 持續讀開機畫面（0x7d9b0000，實體位址），IOMMU 接手後到 DRM 重設前都讀不到；`mtk_iommu` 沒有回報 DT 描述的保留區，且 domain 頁表建立前無法建立直接對映。 |
| 解法 | 7.1-r34：`mtk_iommu_get_resv_regions()` 呼叫 `iommu_dma_get_resv_regions()`，讓 DT `iommu-addresses` 生效，並讓 map／unmap／iova_to_phys 在頁表建立前不存取 NULL；DT 在根節點下加 `lk-splash@7d9b0000`（`reg`＋`iommu-addresses`，status disabled），ovl0／ovl_2l0 用 `memory-region` 參照。7.3.7-r16：domain 配置時就建好 page table，消掉 direct mapping 提示。過程：r31／r32 把節點放 `/reserved-memory` 時無限重開（當時推測 LK 解析衝突，事後判斷很可能是同期 vapu 重置與 r33 oops 疊加，LK 推測未證實），節點仍放根節點以避免與 LK mblock 重疊；r33 節點移到根節點後 `mtk_iommu_probe()` → `iommu_create_device_direct_mappings()` → `mtk_iommu_iova_to_phys()` NULL 解參考（pstore 留下完整 oops），r34 補 NULL 檢查。 |
| 補丁／套件 | 0153-iommu-mediatek-add-the-reserved-regions-described-in.patch（7.1 的 0038）、0154-arm64-dts-mediatek-mt6785-xiaomi-begonia-map-the-boo…（7.1 的 0039）、0186-iommu-mediatek-set-up-the-page-table-when-the-domain.patch（7.3.7-r16）。 |
| 上游查證 | 主線 apple-dart、arm-smmu、virtio-iommu 的 resv regions 做法；`iommu_setup_default_domain()` 註解（attach 後重試直接對映）。 |
| 驗證 | IOMMU group 有 `0x7d9b0000–0x7fbfffff direct`，開機 iommu 錯誤 0；warn/err 65 → 56 行；r16 起 direct mapping 提示消失。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/15](../15-dmesg清查-2026-12-01.md)「iommu 開機畫面對映」；[docs/16](../16-交接-2026-12-02.md) 待辦第 3 項；[docs/20](../20-開機黑屏-2026-12-03.md) 第八節；[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) 第四節 |

### DISP-09 偶發開機黑屏與交接閃爍（摘要）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 約 1/12～1/36 開機 `vblank wait timed out`、只亮背光沒畫面；修正過程中出現 Redmi 字樣重疊的閃爍。 |
| 根因 | `clk_disable_unused` 在 mediatek-drm 接手前關掉 SMI／larb 與顯示引擎時脈，LK 畫面仍在讀記憶體。 |
| 解法 | simple-framebuffer＋simpledrm 持有 12 個顯示時脈與 MM 電源域直到 mediatek-drm 接手。完整推論、r3／r4 嘗試與驗證見 BOOT-07～BOOT-09。 |
| 補丁／套件 | 0177、0178、`MTK_MMSYS=y`、`MTK_CMDQ=y`、`DRM_SIMPLEDRM=y`（kernel 7.3.7-r5）。 |
| 上游查證 | 見 BOOT-08、BOOT-09。 |
| 驗證 | 100 輪 0/100（7.3.7-r5）。 |
| 狀態 | 已解決（7.4 上 100 輪未重跑） |
| 原始紀錄 | [docs/20](../20-開機黑屏-2026-12-03.md)；[docs/17](../17-參考原廠補齊硬體-2026-12-02.md)；[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### DISP-10 simpledrm 副作用：DRM 卡號互換，Xorg `no screens found`

| 項目 | 內容 |
| --- | --- |
| 症狀 | r5 之後 lightdm 起不來，螢幕停在空白 tty7、觸控無反應，Xorg `no screens found`。當時有人從 ssh 裝了 XFCE／lightdm／RustDesk、停掉 buffyboard、設 `graphical.target`。 |
| 根因 | simpledrm 先占 minor 0，mediatek-drm 變 `card1`；simpledrm 移除後 panfrost（約 6.7 s）拿到 `card0`（r5 前是 mediatek `card0`、panfrost `card1`）。Xorg 把 `card0`（panfrost，沒有輸出）當主要裝置。 |
| 解法 | 當下 `chvt 1`＋啟動 buffyboard 恢復 console。正式修正：device 新增 `-x11` 子套件（`install_if` xorg-server），內容與 pmaports `soc-mediatek-mt8183` 的 `11-modesetting.conf`、`13-panfrost-swapped-dri-nodes.conf`（`kmsdev` `/dev/dri/card1`、`PrimaryGPU`、`AutoAddGPU off`）相同。注意 `card1` 寫死，前提是 simpledrm 先註冊（r5 起成立）；若之後拿掉 simpledrm 要一起改。 |
| 補丁／套件 | device-xiaomi-begonia 7-r11 `-x11` 子套件（pmaports `101bf58720`，匯出 `pmaports-patches/linux-7.3/0006-device-xiaomi-begonia-add-an-x11-subpackage-for-swapped-DRM-nodes.patch`）。 |
| 上游查證 | pmaports `soc-mediatek-mt8183` 的 xorg.conf.d（同樣的卡號互換處理）。 |
| 驗證 | 重開後 lightdm 自動啟動，Xorg `using drv /dev/dri/card1`、glamor 用 Mali-G76；使用者確認登入畫面與觸控可用。7.4 Xfce 自動旋轉測試通過。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/20](../20-開機黑屏-2026-12-03.md) 第十節 |

### DISP-11 熄屏／亮屏（DPMS）時 vblank 逾時、DSI 忙碌與第一次熄屏整機卡死

| 項目 | 內容 |
| --- | --- |
| 症狀 | 每次 DPMS 切換（X 的 `xset dpms`、console 熄屏）都有一次 `vblank wait timed out`（`drm_atomic_connector_commit_dpms`）並延遲數秒，偶有 `polling dsi wait not busy timeout`（7.3.7-r8 開機 50 分鐘：10 次＋1 次）。第一版修正（r9，只有 0183／0184）第一次熄屏就整機卡死：I2C（vddneg）與 UFS 逾時、每個命令 2 秒「wait not busy」。 |
| 根因 | (1) cmdq 已停掉 plane 後 crtc 仍在等 vblank。(2) DSI 中斷處理的 RACK 迴圈在 BUSY 卡住時於 hard IRQ 無限迴圈，餓死 CPU0 的中斷。(3) `prepare_prev_first`（DISP-03）讓面板比 DSI post_disable 先 unprepare，關閉命令在 video mode 下逐一切換送出。 |
| 解法 | 0183：cmdq 已停 plane 後不再等 vblank；0195：RACK 迴圈加上限（20000 次 × 1 µs）；0196：面板關閉前先離開 video mode。另外 0193 nt36672a reset 脈衝改用原廠 {1,5},{0,5},{1,1},{0,11}、0194 LCD bias 對齊原廠（vboost 5.8 V、vpos／vneg 5.5 V），提高亮屏可靠性（原始紀錄沒有寫具體症狀）。 |
| 補丁／套件 | 0183-drm-mediatek-crtc-do-not-wait-for-a-vblank-after-cmd.patch、0195-drm-mediatek-dsi-bound-the-read-acknowledge-loop-in-.patch、0196-drm-mediatek-dsi-leave-video-mode-before-the-panel-i.patch、0193-drm-panel-novatek-nt36672a-use-the-vendor-reset-puls.patch、0194-arm64-dts-mediatek-mt6785-xiaomi-begonia-fix-the-LCD.patch；kernel 7.3.7-r16（pmaports `8fb57f2c4c`，匯出 `pmaports-patches/linux-7.3/0012-linux-postmarketos-mediatek-mt6785-display-power-off-runtime-PM-cpuidle.patch`）。 |
| 上游查證 | 0195 前例 masterxq `9063cf747384`；0193／0194 依原廠 kernel；其餘提交訊息記有來源（docs/23 未逐一列出）。 |
| 驗證 | r12 起 10 輪 DPMS，熄屏約 0～1 秒；r20 開機 6 小時 dmesg 無 vblank 逾時；到場測試（kernel r15＝r13 程式碼、device 7-r16）電源鍵熄屏／亮屏與亮屏後觸控通過；7.4_rc5-r0 電源鍵短按 ×3 無 kernel 訊息、亮度維持 1503；7.4_rc5-r2 DPMS 12 輪（使用者持續觸控）。 |
| 狀態 | 已解決（7.3.7-r16 起） |
| 原始紀錄 | [docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)「XFCE 下電源鍵」；[docs/13](../13-硬體盤點-2026-12-01.md)「有驅動但不正常」；[docs/14](../14-已知問題第二輪-2026-12-01.md)；[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) 第一、六節；[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### DISP-12 熄屏時 MM 電源域關不掉；dither／postmask 沒有驅動

| 項目 | 內容 |
| --- | --- |
| 症狀 | (1) 開機後 `sync_state() pending due to 14012000.dither / 14021000.postmask`，md、audio、cam、isp、venc、vdec、mfg 電源域一直開著。(2) 熄屏時 MM 電源域不關（`still busy`）。(3) 強制 sync_state 後 ISP、VDEC、VENC 仍開著，kprobe 顯示關閉時匯流排保護等 ack 逾時（-110）。 |
| 根因 | (1) dither、postmask 節點沒有自己的驅動，fw_devlink 一直等待。(2) genpd 只有在所有掛上的裝置都 suspend 時才關電源域，沒有 runtime PM 的顯示元件被當成使用中。(3) ISP／VDEC／VENC 的 larb／main／GALS 時脈沒人持有，被 `clk_disable_unused` 關掉，匯流排保護無法完成。 |
| 解法 | 早期（device 7-r8）cmdline `fw_devlink.sync_state=timeout` 強制 sync_state（印「Timed out. Forcing sync_state()」）。7.1-r29：比照主線 mt8183／mt8192 在 ISP／VDEC／VENC 電源域節點加子系統時脈。7.3.7-r16（0184）：aal／ccorr／color／gamma／dsi／mutex 啟用 runtime PM，dither、postmask 用一個只開 runtime PM 的 stub 驅動接上 genpd；device 7-r16 拿掉 `fw_devlink.sync_state=timeout`。 |
| 補丁／套件 | 0146-arm64-dts-mediatek-mt6785-add-subsys-clocks-to-the-I…（7.1 的 0031）、0184-drm-mediatek-soc-mediatek-let-the-display-power-doma…；device-xiaomi-begonia 7-r16。 |
| 上游查證 | 主線 mt8183／mt8192 DT（子系統時脈）；kernel 內建 `fw_devlink.sync_state=timeout`。0184 的來源記在提交訊息，docs/23 未列。 |
| 驗證 | 7.1-r29：md、audio、cam、isp、vdec、venc、mfg_core0～3 開機後都 off，仍開的是 mm、conn、mfg／mfg_async。r16：10 輪 DPMS，熄屏時 MM 電源域關閉，`still busy`、逾時 0。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/11](../11-已知問題修正-2026-12-01.md) 最後；[docs/13](../13-硬體盤點-2026-12-01.md)「沒有驅動」；[docs/14](../14-已知問題第二輪-2026-12-01.md)「電源域一直開著」；[docs/15](../15-dmesg清查-2026-12-01.md)「不修」；[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) 第一、四節 |

### DISP-13 偶發 `late IOMMU probe at driver bind` WARN

| 項目 | 內容 |
| --- | --- |
| 症狀 | 7.1 r42 的 23 輪中 2 次 `late IOMMU probe at driver bind`（`drivers/iommu/iommu.c` `__iommu_probe_device()` 的 dev_WARN）。 |
| 根因 | deferred probe 的 OVL 在綁定驅動後才做 iommu probe，probe 順序競態。 |
| 解法 | 未處理。 |
| 補丁／套件 | — |
| 上游查證 | 無。 |
| 驗證 | 之後 OVL 仍正常加入 iommu group，顯示正常。7.3／7.4 文件沒有再提到此訊息（是否仍出現未確認）。 |
| 狀態 | 未解決（無害） |
| 原始紀錄 | [docs/17](../17-參考原廠補齊硬體-2026-12-02.md)「r42 重開驗證」 |

### DISP-14 console 字型變回 8×16

| 項目 | 內容 |
| --- | --- |
| 症狀 | 改由套件產生 boot.img 後字型回到 8×16；`systemd-vconsole-setup` 顯示 "All allocated virtual consoles are busy" 而略過字型。 |
| 根因 | 6.16 測試時靠手動 boot.img 的 `vconsole.font=`；開機時 plymouth 佔住 tty1。 |
| 解法 | 先在 `console-local.service` 用 `setfont -C /dev/tty1`（`ter-v32n`）；docs/12 清查後改為上游做法：kernel `CONFIG_FONTS=y`、`CONFIG_FONT_TER16x32=y`，device `kernel-cmdline.conf` 加 `fbcon=font:TER16x32`，在 plymouth 之前生效；移除 setfont 與 `rootfs-local/etc/vconsole.conf`。 |
| 補丁／套件 | kernel 7.1-r21 config；device-xiaomi-begonia 7-r7 cmdline。 |
| 上游查證 | pmaports pinephonepro、beepy、dior 等裝置同做法。 |
| 驗證 | 使用者確認 16×32 可以；`/proc/cmdline` 確認，tty1 48×67（鍵盤上方）。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/03](../03-WiFi與OTG最小整合-2026-11-30.md)；[docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)；[docs/12](../12-自寫機制清查-2026-12-01.md) |

### DISP-15 console 熄屏：時間設定與核心行為

| 項目 | 內容 |
| --- | --- |
| 症狀 | console 不會自動熄屏（一度誤判為 `consoleblank` 預設 0）。另外：`setterm --blank force` 熄的屏只有電源鍵能叫醒；用 `TIOCL_BLANKSCREEN` 強制熄屏後任何按鍵都喚不醒。 |
| 根因 | postmarketos-base 用 `/etc/issue` 的 `\033[9;5]` 設 5 分鐘熄屏，但這版 agetty（util-linux 2.42.4）預設不讀 `/etc/issue`（需 `--issue-file`，實測）。核心 fbcon 行為：`setterm --blank` 讓 DSI DPMS 變 Off、背光 `bl_power=4`；`--blank force` 與 `TIOCL_BLANKSCREEN` 會設 `ignore_poke`，只有計時熄屏可被輸入喚醒。 |
| 解法 | 先在 `console-local` 用 `setterm --blank 1`（1 分鐘）；docs/12 後改核心參數 `consoleblank=300`（與上游原意 5 分鐘相同）。電源鍵處理用 keyd＋`console-power-key`（DPMS On 就 `setterm --blank force`，否則 `poke` 點亮並送 `SIGUSR1` 給 buffyboard）。測試熄屏喚醒要用 `consoleblank` 計時，不要用 `TIOCL_BLANKSCREEN`。 |
| 補丁／套件 | device-xiaomi-begonia 7-r7（`consoleblank=300`）；`device-xiaomi-begonia-buffyboard`（`/usr/libexec/console-power-key`、`/etc/keyd/begonia-power-key.conf`）。 |
| 上游查證 | postmarketos-base `/etc/issue`、util-linux agetty；pmOS 沒有 console UI 的電源鍵處理（logind `HandlePowerKey=ignore`）。agetty 問題待回報上游。 |
| 驗證 | 實測 `consoleblank` 300；7.1-r4 使用者確認電源鍵按一下關、再按一下開。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)；[docs/12](../12-自寫機制清查-2026-12-01.md)「可改用上游」；[docs/13](../13-硬體盤點-2026-12-01.md)「已知問題」；[docs/14](../14-已知問題第二輪-2026-12-01.md)「觸碰喚醒多送一個字」 |

### DISP-16 console 喚醒後 buffyboard 鍵盤被 fbcon 蓋掉；喚醒閃一下

| 項目 | 內容 |
| --- | --- |
| 症狀 | 觸控或藍牙滑鼠點擊自動喚醒後，螢幕鍵盤被 fbcon 蓋掉；電源鍵喚醒時鍵盤區短暫閃一下（面板先顯示舊畫面、fbcon 重繪清掉鍵盤區、buffyboard 再畫回來）。 |
| 根因 | 核心對任何輸入事件都會自動 unblank，但只有電源鍵腳本會叫 buffyboard 重畫；fbcon 喚醒時會清掉 console 以外的區域。buffybox 不處理 unblank。 |
| 解法 | `console-unblank-watch`：每秒讀 DSI connector 的 `dpms`，Off→On 時送 `SIGUSR1`（`dpms` 屬性不能 poll，只能輪詢）；device 7-r12 進 `-buffyboard` 子套件（`/usr/libexec/`、`/usr/lib/systemd/system/`，preset 啟用）。閃一下需改 kernel 才能根除，使用者接受、不處理。 |
| 補丁／套件 | `device-xiaomi-begonia-buffyboard`（device 7-r12 起）。 |
| 上游查證 | buffybox 3.6.0 原始碼；建議向 buffybox 提「收到 `VT_EVENT_UNBLANK` 就重畫」，上游有了再移除（未送出）。試過 buffyboard `fbdev_force_refresh=true`（pmOS 給 unl0kr／f0rmz 的 quirk）反而更糟。 |
| 驗證 | 藍牙滑鼠點擊喚醒後 1 秒內送出 `SIGUSR1`；檔案皆屬套件、服務啟動。 |
| 狀態 | 已解決（自寫輪詢機制，待回饋上游）；閃一下：使用者決定不做 |
| 原始紀錄 | [docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)「設定內容」「已知限制」；[docs/12](../12-自寫機制清查-2026-12-01.md)「保留」「寫回套件」 |

### DISP-17 熄屏方式陷阱：`fb0/blank` 與 DPMS 不同

| 項目 | 內容 |
| --- | --- |
| 症狀 | (1) 關機充電 r21 用 `fb0/blank` 熄屏，unblank 時 fbcon 把主控台重畫在開機畫面上。(2) 觸控中斷順序問題用 `fb0/blank` 3 次都沒重現。 |
| 根因 | 寫 `/sys/class/graphics/fb0/blank` 走 fbcon blank 路徑：unblank 會重畫 console，也不會觸發觸控重新啟動（SPI 中斷數不變）；DPMS（`xset dpms force off/on` 或 console 熄屏）才會走 DRM connector 關開與面板／觸控重啟。 |
| 解法 | 只想關燈時只寫背光 `bl_power`（關機充電 hook 做法）；要測熄屏／亮屏路徑用 DPMS。 |
| 補丁／套件 | device 7-r22（只關背光）；觸控修正 0222 見[觸控頁](INPUT-SENSORS.md)。 |
| 上游查證 | — |
| 驗證 | r22 實機；7.4_rc5-r2 以 DPMS 對照 SPI 中斷數。 |
| 狀態 | 已記錄陷阱 |
| 原始紀錄 | [docs/25](../25-關機充電調查-2026-12-06.md) 第七節；[docs/29](../29-Linux7.4上機測試-2026-12-07.md)「觸控中斷順序修正」 |

### DISP-18 XFCE 下的熄屏設定

| 項目 | 內容 |
| --- | --- |
| 症狀 | 手機改為 XFCE＋lightdm（graphical.target）後，buffyboard console 的電源鍵／熄屏設定不適用；XFCE 熄屏後按電源鍵要按很多次才亮。 |
| 根因 | keyd 獨占電源鍵後只執行 `console-power-key`，它只對 tty1 `setterm`，X 收不到按鍵；XFCE 熄屏是 xfce4-power-manager 的 DPMS（電池 2 分鐘、接電 5 分鐘）。 |
| 解法 | `console-power-key` 在作用中 VT 不是 tty1 時，找該 VT 的 Xorg，取 `:N` 與 `-auth`，以 `xset dpms force off／on` 切換。DPMS 本身的 vblank 逾時已由 DISP-11 修正。 |
| 補丁／套件 | `device-xiaomi-begonia-buffyboard`（`console-power-key`）。 |
| 上游查證 | — |
| 驗證 | root 執行腳本，`card1-DSI-1/dpms` Off→On→Off→On 正常（2026-12-04）。 |
| 狀態 | 已解決；XFCE 熄屏時背光是否關閉文件沒有明確結論（未確認） |
| 原始紀錄 | [docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)「XFCE 下電源鍵」；[docs/20](../20-開機黑屏-2026-12-03.md) 第十節 |

### DISP-19 Panfrost GPU 與測試方法

| 項目 | 內容 |
| --- | --- |
| 症狀 | 需要確認 GPU 可用；從 ssh 跑 kmscube 印「user interrupted!」立刻結束。 |
| 根因 | kmscube 從 ssh 執行時 stdin 可讀，視為使用者中斷。 |
| 解法 | mt6785-mainline 的 0067／0068 支援 Mali-G76 MP4。測試時給不會送資料的 stdin，例如 `sleep 40 \| kmscube -c 300`。 |
| 補丁／套件 | 0067-dt-bindings-gpu-mali-bifrost-Add-support-for-MT6785.patch、0068-drm-panfrost-Add-support-for-Mali-G76-MP4-on-the-Med….patch；Mesa 26.3.1。 |
| 上游查證 | mt6785-mainline。 |
| 驗證 | `eglinfo`：Mali-G76 MC4 (Panfrost)、OpenGL ES 3.1／OpenGL 3.1；`kmscube -c 300` 54.5 fps 穩定；繪圖時 mfg_core 電源域開、結束後關；7.4_rc5 DRM DSI-1＋panfrost；Xorg glamor 用 Mali-G76。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/13](../13-硬體盤點-2026-12-01.md)「可用」表；[docs/14](../14-已知問題第二輪-2026-12-01.md)「GPU 3D」；[docs/16](../16-交接-2026-12-02.md)「四、重要陷阱」；[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### DISP-20 GPU OPP 過多（devfreq 統計表過大）

| 項目 | 內容 |
| --- | --- |
| 症狀 | devfreq `trans_stat` 統計表過大。 |
| 根因 | DT 的 GPU OPP 過多。 |
| 解法 | 只留原廠的 16 個 OPP（270～900 MHz）。 |
| 補丁／套件 | 0192-arm64-dts-mediatek-mt6785-use-the-vendor-s-16-GPU-op.patch（kernel 7.3.7-r16）。 |
| 上游查證 | 原廠 OPP 表。 |
| 驗證 | `trans_stat` 正常。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/13](../13-硬體盤點-2026-12-01.md)；[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) 第二節；[docs/24](../24-周邊收尾-2026-12-05.md) 第八節 |

### DISP-21 GPU `js fault DATA_INVALID_FAULT`

| 項目 | 內容 |
| --- | --- |
| 症狀 | Firefox 播影片時出現過一次 `js fault DATA_INVALID_FAULT`。 |
| 根因 | 未確認。 |
| 解法 | 無。 |
| 補丁／套件 | — |
| 上游查證 | 未記載。 |
| 驗證 | 7.3.7-r18 `glmark2-es2 --off-screen` 全套（分數 623）無 GPU 錯誤，無法重現。另：2026-12-06 一次 USB 重新接上後約 7 秒出現約 5 秒的 panfrost `gpu sched timeout`，同時 UFS、thermal、xhci 也逾時，原因未確認、之後 5 輪無法重現（屬系統層級停頓，不一定是 GPU 問題）。 |
| 狀態 | 未解決（無法重現） |
| 原始紀錄 | [docs/13](../13-硬體盤點-2026-12-01.md)「有驅動但不正常」；[docs/24](../24-周邊收尾-2026-12-05.md) 第八節；[docs/25](../25-關機充電調查-2026-12-06.md) 第五節 |

### DISP-22 開機訊息：`mediatek-mipi-tx: can't get nvmem_cell_get`、lm36274 DMA mask

| 項目 | 內容 |
| --- | --- |
| 症狀 | dmesg `mediatek-mipi-tx: can't get nvmem_cell_get`；`platform …: DMA mask not set`（mt6360 各子裝置、lm36274）。 |
| 根因 | mipi-tx：DSI PHY 阻抗校正值在 efuse，位置只有 LK 知道；原廠 kernel 也不讀 efuse，只備份 LK 寫好的阻抗暫存器、斷電後寫回（`ddp_dsi.c` `backup_mipitx_impedance`）。DMA mask：MFD 子裝置的父裝置沒有 DMA 能力。 |
| 解法 | mipi-tx：不處理（使用預設值，畫面正常）。DMA mask：0188 給 DMA-incapable 父裝置的子裝置明確的 0 mask。 |
| 補丁／套件 | 0188-mfd-core-give-cells-of-DMA-incapable-parents-an-expl….patch（7.3.7-r16）。 |
| 上游查證 | 原廠 `ddp_dsi.c`。 |
| 驗證 | 畫面正常；r16 後 DMA mask 訊息消失。 |
| 狀態 | mipi-tx：不處理；DMA mask：已解決 |
| 原始紀錄 | [docs/15](../15-dmesg清查-2026-12-01.md)「不修」「可再處理」；[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md) 第四節；[docs/29](../29-Linux7.4上機測試-2026-12-07.md) dmesg 對照表 |

### DISP-23 影片硬體解碼評估

| 項目 | 內容 |
| --- | --- |
| 症狀 | 影片只能 CPU 軟體解碼：Firefox 的 RDD 程序以 libavcodec／dav1d／libvpx 解碼約 80% CPU（畫面合成走 GPU）；RDD 載入 libva 但沒有 VA 驅動、沒有 `/dev/video*`。7.4_rc5 mpv 約 270% CPU，連同 RustDesk 與充電，大核 90 °C。 |
| 根因 | kernel 已編 `CONFIG_VIDEO_MEDIATEK_VCODEC=m`，但 mt6785.dtsi 沒有解碼器節點；上游 vcodec 解碼器只支援 mt8173（VPU 韌體）與 mt8183／8186／8188／8192／8195（SCP 韌體），沒有 mt6785、也沒有無韌體模式；原廠走 VCU，把命令轉給閉源 `/vendor/bin/vpud`。 |
| 解法 | 唯一候選：masterxq/linux 7.3 分支（Moto G60s lisbon，MT6785）的無韌體解碼器：`899552ac66` 共用、`c5c530499a` H.264／HEVC、`6b5ef2b821` MPEG-2／VP8／VP9／MPEG-4／H.263、`f2a7863058` MDP 轉換、`b5517054d5` 編碼器、`9f1e04b8ec` JPEG、`cd8a9f354a` mmsys／mutex、`3c02003dfc`、`b6702f3c9f` DT、`bcb6d9275c` binding，加上同作者 libva-v4l2_request fork。移植需要 larb2／larb3／larb6 節點與 VDEC 電源域時脈前置提交；mmsys／mutex 修改與開機畫面交接（BOOT-09）重疊，需重測閃爍；Firefox 只走 VA-API，RDD 沙箱能否開 `/dev/video*` 未確認。風險：約 1.2 萬行、單一作者、一個月內寫成、未經上游審查、暫存器資料來源未寫明。**2026-12-07 使用者決定不做**，列為獨立專案。 |
| 補丁／套件 | 無。 |
| 上游查證 | Linux 上游 `drivers/media/platform/mediatek/vcodec`；原廠 begonia-r-oss（VCU＋vpud）；masterxq；pmOS（mt8183 有走 SCP 的 MR）；上游郵件列表（未找到）；2026-12-07 再搜 kalpakprod/mt6785-linux、Lenovomarchy（Yoga Tab 11，標示 missing）、pmOS wiki、mtk-mainline 其他 Helio 樹、mt8189、vpud 逆向專案——仍只有 masterxq 一套。 |
| 驗證 | 未實作。 |
| 狀態 | 🚫 使用者決定不做 |
| 原始紀錄 | [docs/21](../21-影片硬體解碼評估-2026-12-04.md)；[docs/24](../24-周邊收尾-2026-12-05.md) 第十一節 |
| 後續 | 後來改變決定：v0.1.2 起以 masterxq 解碼器實作（docs/31）；編碼器 kernel r8 起（docs/33）；Chromium 修正見 [docs/35](../35-發布前修正詳述-2026-12-18.md) 第 1～4 項。 |

## 試過但不採用的做法

- **buffyboard `fbdev_force_refresh=true`**：每次刷新呼叫 `FBIOPUT_VSCREENINFO`，fbcon 整個重繪並把 tty1 恢復全螢幕，鍵盤只剩按下的那一鍵短暫出現，更糟。MediaTek DRM 的 fbdev 不需要這個 quirk。（[docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)）
- **`console-local.service` 自寫設定**（setfont、`setterm --blank 1`、強制最大亮度）：全部被上游做法取代（核心字型、`consoleblank=300`、0145 固定背光 id），kernel 7.1-r27 後移除。（[docs/07](../07-console電源鍵熄屏字型-2026-12-01.md)、[docs/12](../12-自寫機制清查-2026-12-01.md)）
- **lk-splash 節點放 `/reserved-memory`**（7.1 r31／r32）：無限重開（原因未證實），改放根節點。（[docs/15](../15-dmesg清查-2026-12-01.md)）
- **以 `fw_devlink.sync_state=timeout` 長期繞過 dither／postmask**：device 7-r16 起改為 0184 讓顯示元件掛上 genpd，拿掉此參數。（[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md)）
- **OVL 軟體重置／fb blank-unblank 救回卡住的 OVL**：救不回（BOOT-07）。
- **反編譯原廠 vpud／`libvcodecdrv.so` 等閉源解碼函式庫**（合計約 3 MB）：工程量大且有授權問題。（[docs/21](../21-影片硬體解碼評估-2026-12-04.md)）
- **masterxq 無韌體解碼器**：使用者決定不做（DISP-23）。

## 未解決與待確認

- **Tianma 面板從未實測**（DISP-02），使用者決定不處理；有 Tianma 機器的人需回報。
- **開機畫面交接在 7.4 上 100 輪未重跑**（BOOT-09）。
- **GPU `DATA_INVALID_FAULT`** 無法重現（DISP-21）。
- **`late IOMMU probe at driver bind`** 未處理，7.3／7.4 是否仍出現未確認（DISP-13）。
- **DSI PHY 阻抗校正**：用預設值，efuse 位置未知（DISP-22）。
- **XFCE 熄屏時背光是否關閉**未確認（DISP-18）。
- **console 喚醒閃一下**（使用者接受）；`console-unblank-watch` 是輪詢機制，待向 buffybox 提 `VT_EVENT_UNBLANK` 重畫（DISP-16）。
- **待回饋上游**（需使用者同意）：ti-lmu 固定 id、0183／0184／0186／0195／0196 等 mediatek-drm／IOMMU 修正。
- **影片硬體解碼**：另立專案（DISP-23）。
- **agetty 不讀 `/etc/issue`**（`\033[9;5]` 無效、login 提示重複）：device 7-r39 以 `--issue-file` 處理（BOOT-29、[docs/35](../35-發布前修正詳述-2026-12-18.md) 第 15 項）；上游 util-linux master 已修，待 Alpine 更新後移除。

## 接手提示

- **熄屏測試一律用 DPMS**（console 計時熄屏、`xset dpms force off/on`、電源鍵），不要用 `fb0/blank` 或 `TIOCL_BLANKSCREEN`；每次改顯示驅動至少跑 10 輪 DPMS，檢查 dmesg 無 `vblank wait timed out`、`wait not busy`，`/sys/kernel/debug/pm_genpd` 中 MM 電源域熄屏時為 off。
- **改開機路徑或 mmsys／SMI／IOMMU 時**要重跑 docs/20 的 100 輪開機測試（vblank 逾時數、`14008000.ovl` 中斷數），並請使用者看交接是否閃爍。
- **Xorg 依賴 `card1` 寫死**：若移除 simpledrm（0178）或改 DRM 註冊順序，要同步改 `device-xiaomi-begonia-x11`。
- **kmscube 從 ssh 跑**要接一個不送資料的 stdin（`sleep 40 | kmscube …`）。
- **背光**：sysfs `/sys/class/backlight/lm36274-backlight/`，最大 1879，指數模式（數值與感受亮度不成線性）；`bl_power=4` 為關。
- **整機卡死伴隨 I2C／UFS 逾時**：先懷疑 hard IRQ 迴圈餓死 CPU0（0195 的前例）。
- **建議下一步**：7.4 上跑 100 輪開機交接測試；若要做影片解碼，先另開 worktree（注意 AGENTS.md 的空間規則），只開解碼器以 `v4l2-ctl`、GStreamer `v4l2slh264dec` 測 H.264。
