# 音效

[回移植文件索引](README.md)

目前版本：kernel `linux-postmarketos-mediatek-mt6785` 7.4_rc5-r3、`device-xiaomi-begonia` 7-r25；聲音伺服器是
PulseAudio 17.0（pmOS 預設後端 `postmarketos-base-ui-audio-backend-pulseaudio`）。

補丁編號注意：音效補丁 0044～0056 是 kernel **7.1 系列**編號（7.1-r38～r43）；0210、0221 是 **7.3／7.4 系列**編號。
7.3 rebase 後同一內容的提交在 VM 的 7.4 樹（`~/nura/eval/wt-74`）都找得到，下表一併列出提交雜湊。

## 現況一覽

| 功能 | 狀態 | 相關補丁／套件 | 最後驗證 |
| --- | --- | --- | --- |
| 音效卡 `mt6785-mt6359`（AFE＋機器驅動） | ✅ 可用 | 7.1 系列 0044～0046 | 7.4_rc5-r0 回歸 |
| 喇叭（TFA9874） | ✅ 可用（沒有喇叭保護，以限增益代替） | 7.1 系列 0051～0053 | 7.4_rc5-r0 使用者在場 |
| 耳機播放（MT6359 HP） | ✅ 可用 | 7.1 系列 0045、0046 | 7.4_rc5-r0 使用者在場 |
| 耳機插拔偵測（accdet） | ✅ 可用 | 7.1 系列 0048、0049、0054 | 7.4_rc5-r0（插入切耳機、拔出切喇叭） |
| 耳機線控按鍵 | ⚠️ 已實作未驗證（使用者決定不測） | 7.3 系列 0210 | — |
| 主麥克風、第二麥克風、耳機麥克風錄音 | ✅ 可用 | 7.1 系列 0056（mic-type DCC） | 7.4_rc5-r0 錄音成功 |
| `dmic-mode` 訊息 | ✅ 已修 | 7.4 系列 0221 | 7.4_rc5-r1 |
| MT6359 音效電源常開（vaud18、vrf18、vbif28） | ✅ 可用 | 7.1 系列 0047、0050、0055 | 7.1-r42 23 輪 |
| ALSA UCM（HiFi：Speaker／Headphones／Earpiece／Mic1／Mic2／Headset） | ✅ 可用 | device 7-r10、7-r26（Earpiece） | 7.4_rc5-r0 |
| 拔耳機後輸入切回內建麥克風 | ❌ 不會自動切回（使用者決定不查） | — | 7.4 只驗輸出會切回 |
| 錄音開頭爆音 | ⚠️ 查明為硬體暫態，不修 | — | 7.3.7-r19 |
| PulseAudio 登出中止 | ⚠️ 已修未在實際登出驗證 | `temp/pulseaudio` 999917.0-r0（2026-12-11 起照 pmaports fork 慣例用 `9999` 前綴；之前為 17.0-r99；修正在 `pulseaudio-bluez`） | 3 輪啟停 |
| 藍牙 A2DP | ✅ 可用 | — | docs/19 |
| 藍牙通話 HFP／BTCVSD | 🚫 不做（使用者決定） | 7.3.7-r2 開 RFCOMM（只讓 profile 出現） | — |
| 聽筒（receiver） | ✅ 可用（UCM `Earpiece`，需手動選） | device 7-r26 | 2026-12-09 在場：440 Hz 清楚 |

## 硬體與驅動

- **SoC AFE**：MT6785 audio front end，位於 audsys（mt6785-mainline 已有 `clk-mt6785-aud.c`、`mediatek,mt6785-audsys`
  與 `MT6785_POWER_DOMAIN_AUDIO`）。原廠 `sound/soc/mediatek/mt6785/mt6785-reg.h` 與主線 mt8192 的暫存器 offset 598 個中
  587 個相同（只差 `AFE_ASRC_2CH_CON12/13` 與幾個原廠獨有暫存器），所以用主線 mt8192 AFE 驅動加 `mediatek,mt6785-audio`。
- **機器驅動**：自寫 `sound/soc/mediatek/mt6785/mt6785-mt6359.c`（以 mt8192-mt6359 為底），MTKAIF protocol 2 校正。
  PCM：`pcmC0D0p`～`D3p`、`D4c`～`D6c`；播放用 `hw:0,0`（DL1），錄音用 `hw:0,4`（Capture_1，UL1）。
- **Codec**：PMIC MT6359 內建（主線 `SND_SOC_MT6359`，`mt6359-sound`），耳機放大器與三支類比麥克風：
  AIN0＝主麥克風（底部）、AIN2＝第二麥克風（聽筒旁）、AIN1＝耳機麥克風。全部是類比麥克風，用 DCC 模式。
- **耳機偵測**：MT6359 accdet（主線 `mt6359-accdet.c`），DT 節點放在 `pmic` 底下叫 `accdet`，參數取自原廠
  `xiaomi-mt6785-common.dtsi`（含 `mediatek,three-key-thr = <0 80 220 400>`）。按鍵電壓經 MT6359 AUXADC 的 ACCDET 通道
  （`in_resistance3`，0.439 mV/LSB）。
- **喇叭功放**：NXP（Goodix）TFA9874，i2c6 位址 0x34（`tfa9874 0-0034`），reset GPIO24、irq GPIO69；播放走 I2S3、
  電流／電壓回授走 I2S0（腳位已設、未使用）。晶片版本實測 0x0c74（驅動也含 0x0a74、0x0b74 的初始化表）。
  原廠容器 `/vendor/firmware/tfa98xx.cnt`（646 bytes）只有暫存器 bitfield 與 `speaker` profile，DSP patch 是
  `9874_dummy.patch`，**不需要韌體**。
- **藍牙語音**：MediaTek connsys 的 SCO 語音走 BTCVSD（與 connsys 共用記憶體），不走 HCI。
- **UCM**：device 套件內的 `ucm2/MediaTek/mt6785-begonia/`（原始檔 repo `device-files/ucm-begonia/`：
  `mt6785-begonia.conf`、`init.conf`、`HiFi.conf`），`conf.d/mt6785-mt6359/mt6785-mt6359.conf` 指向它。

## 問題與解法

### AUD-01 沒有 ALSA 音效卡（缺 MT6785 AFE）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 硬體盤點時沒有任何 ALSA 音效卡（喇叭、聽筒、耳機孔、麥克風都不能用）。 |
| 根因 | 主線與 linux-next `sound/soc/mediatek` 沒有 MT6785／MT6779 AFE（只有 mt8183、mt8186、mt8192 等）；MT6359 codec 有驅動，但沒有 AFE 無法運作。 |
| 解法 | 調查後以主線 mt8192 AFE 為底（暫存器 587／598 相同、原廠用同一套 mtk-afe 框架、檔案一一對應），拿掉原廠 ADSP／SCP／ION 掛勾。kernel 7.1-r38：0044 mt8192 AFE 驅動支援 MT6785（沒有 `mediatek,infracfg` 時略過 infracfg DCM，加 `mediatek,mt6785-audio`）；0045 新機器驅動 `mt6785-mt6359.c`（拿掉 RT5682 等，MTKAIF protocol 2 校正）；0046 `mt6785.dtsi` 加 AFE（audsys 子節點，時脈名稱對照 mt8192），begonia 加 sound 節點與 AUD 腳位。**不沿用 mt8192-mt6359 機器驅動**：它寫死 RT1015／RT5682 的 DAI 名稱，且 `mediatek,dai-link` 篩選只在有 ADSP 時作用。 |
| 補丁／套件 | 7.1 系列 0044～0046；7.4 樹 `b82d486379`、`0fd1761c42`、`18c874e711`。 |
| 上游查證 | 主線與 linux-next（無 MT6785 AFE）；主線 mt8192 AFE、mt8192-mt6359、mt8188-mt6359；lore 與 mt6785-mainline MR 頁被反機器人頁擋住，**有沒有別人的 MT6785 音效補丁未確認**；topckgen audio mux 與 APLL 是否齊全未確認。 |
| 驗證 | 7.1-r38：card0 `mt6785-mt6359`，`pcmC0D0p`～`D3p`、`D4c`～`D6c`；MTKAIF 校正相位 3/3/x（第三通道每次開機在 -1／0／1 間變動，屬正常）。7.4_rc5-r0 回歸：HiFi 可用，播放與錄音成功。 |
| 狀態 | 已解決（可回饋上游，尚未送出） |
| 原始紀錄 | [docs/13](../13-硬體盤點-2026-12-01.md)；[docs/17](../17-參考原廠補齊硬體-2026-12-02.md)；[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### AUD-02 MT6359 音效電源常開（vaud18、vrf18、vbif28）

| 項目 | 內容 |
| --- | --- |
| 症狀 | （1）`vaud18` 在開機 31.7 秒被 regulator late cleanup 關掉。（2）開機自動載入音效驅動後，偶發在 `vrf18: disabling` 或 `vbif28: disabling` 之後立刻重置（不是看門狗，pstore 空）。 |
| 根因 | （1）codec 只以 DAPM supply 名稱取用 vaud18，binding 沒有 supply 屬性，regulator 框架看不到使用者。（2）**未確認**：音效驅動載入時，late cleanup 關掉任何沒人用的 MT6359 LDO 都可能讓手機重置；不載音效或延後手動載入則不會。原廠 regulator 驅動本來就不關 `use_count == 0` 的電源。曾懷疑與 MTKAIF 第三通道相位有關，23 輪實驗證明是巧合。 |
| 解法 | 7.1-r39 0047 vaud18 常開（同 mt8395-genio）；r40 0050 vrf18 常開；r42 0055 vbif28 常開。完整說明與常開清單見 [POWER.md PM-04、PM-05](POWER.md)。 |
| 補丁／套件 | 7.1 系列 0047、0050、0055；7.4 樹 `8f7aa734ec`、`973f8c6a82`、`b0f888bca0`。 |
| 上游查證 | 主線 mt8395-genio DT；原廠 regulator 驅動行為。 |
| 驗證 | r42 全新開機 23 輪 0 次重置。 |
| 狀態 | 已解決（以常開迴避，重置根因未明） |
| 原始紀錄 | [docs/16](../16-交接-2026-12-02.md)；[docs/17](../17-參考原廠補齊硬體-2026-12-02.md) |

### AUD-03 accdet 綁不上任何裝置（耳機偵測）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 早期 dmesg `mt6359-accdet: Failed to locate of_node`（主線 `mt6359.dtsi` 也沒有 accdet 節點，所有 MT6359 機型都會印，docs/15 當時不修）；接上機器驅動後 r40 出現 `No sound component found from mediatek,accdet property`。 |
| 根因 | 上游 `mt6359-accdet.c` 沒有 `of_match_table`，驅動名稱 `pmic-codec-accdet` 又對不上 MFD 子裝置 `mt6359-accdet`。 |
| 解法 | 7.1-r40 0048、0049：機器驅動接 accdet headset jack（接法同 mt8188-mt6359），DT 加 accdet 節點（參數取自原廠）。r41 0054：只移植 Collabora 系列 v4 的 3/19（比對表，照 v3 審查意見加 static）。DT 節點照該系列 18/19 放在 `pmic` 底下叫 `accdet`，原廠參數仍寫在 DT；等上游 binding 定案再對齊。 |
| 補丁／套件 | 7.1 系列 0048、0049、0054；7.4 樹 `152410a8ac`、`2938d4a5bf`、`7a903e7ad5`。 |
| 上游查證 | Collabora「Get mt6359-accdet ready for usage in Devicetree」v4（2025-03，19 個補丁）：只有 MFD cell（2/19）被 Lee Jones 套用（我們的樹已有）；binding（1/19）被 DT 維護者要求改成不用子節點，之後沒有後續；其他（含 3/19、拿掉 DT 屬性改寫死）只有 Reviewed-by。mt8188-mt6359；原廠 `xiaomi-mt6785-common.dtsi`。 |
| 驗證 | r41 耳機插著開機：`accdet caps=125`，`Headset Jack` on，輸入裝置 `mt6785-mt6359 Headset Jack`（event4）；使用者在場拔插事件即時出現。7.4_rc5-r0：插入自動切 Headphones、拔出自動切回 Speaker。 |
| 狀態 | 已解決（上游 binding 未定案；開機仍有 accdet caps 訊息，屬驅動本身訊息，未處理） |
| 原始紀錄 | [docs/15](../15-dmesg清查-2026-12-01.md)；[docs/17](../17-參考原廠補齊硬體-2026-12-02.md)；[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md)；[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### AUD-04 開機前插著的耳機偵測不到、左右分不開（誤判：沒插緊）

| 項目 | 內容 |
| --- | --- |
| 症狀 | r43 耳機插著重開後 `Headset Jack` off、EVIOCGSW 0，50 秒後仍一樣；`ACCDET_EINT0` 中斷 0 次，`ACCDET_CON26`（0x26bc）= 0x00ff。另一次兩耳同時響、左右分不開，accdet 只回報 HEADPHONE（沒有 MICROPHONE）；耳機麥克風錄到 -88～-92 dBFS。 |
| 根因 | 4 極耳機沒插到底（共同地線接不上）；前一輪是異常重置後開機，重開前狀態沒讀到。 |
| 解法 | 不需修改驅動，插到底即可。調查時曾建打開 regmap debugfs 寫入的除錯 kernel（r44，未提交，驗證後移除並裝回 r43）。 |
| 補丁／套件 | — |
| 上游查證 | Collabora accdet v4、MT8188 accdet 系列都沒有相關修正。 |
| 驗證 | 開機途中插上偵測到（`ACCDET_CON26`=0x2001）；保持插著連續重開 7 輪＋裝回 r43 一輪，共 8/8 偵測到（每輪 `ACCDET_EINT0` 觸發 1 次）。插到底後回報 HEADPHONE＋MICROPHONE（插入過程 HEADPHONE 會 0/1 跳動，屬接觸彈跳）。 |
| 狀態 | 已解決（非 bug） |
| 原始紀錄 | [docs/16](../16-交接-2026-12-02.md)；[docs/17](../17-參考原廠補齊硬體-2026-12-02.md) |

### AUD-05 耳機播放

| 項目 | 內容 |
| --- | --- |
| 症狀 | r39 DAPM 已通到 `Headphone L/R`（`ADDA_DL_CH1 DL1_CH1`、`ADDA_DL_CH2 DL1_CH2` on，`DAC In Mux`=Normal Path，`HP Mux`=Audio Playback，`Headset Volume` 0 = -10 dB），但未實聽。 |
| 根因 | — |
| 解法 | 不需修改。 |
| 補丁／套件 | 7.1 系列 0045、0046 |
| 上游查證 | — |
| 驗證 | 使用者在場（`hw:0,0`，-30 dBFS）：左耳 500 Hz → 右耳 1 kHz → 兩耳，左右正確，最小音量就清楚、無雜音。PulseAudio：sink 40%（硬體 -10 dB）左右清楚，使用者要求之後耳機測試用 30%。7.4_rc5-r0：sink 30% 三段音＋左右聲道通過。（docs/16 第六節寫「尚未實聽」、第五節寫已實聽，同文件不一致，以已實聽為準。） |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/16](../16-交接-2026-12-02.md)；[docs/17](../17-參考原廠補齊硬體-2026-12-02.md)；[docs/19](../19-音效UCM-2026-12-03.md)；[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### AUD-06 TFA9874 喇叭功放沒有主線驅動

| 項目 | 內容 |
| --- | --- |
| 症狀 | 喇叭沒有聲音；主線沒有 TFA9874（TFA2 系列）驅動。 |
| 根因 | 主線 `tfa989x.c` 只支援 TFA1（9890／95／97）；TFA9873／74／94 在 qcom DT 裡只是註解。 |
| 解法 | 7.1-r40：0051 TFA9874 驅動（以 avicii-mainline 版為底：DSP bypass、增益上限；三個晶片版本 0x0a74／0x0b74／0x0c74 的初始化表都放進驅動；使用 begonia 值：TDM 槽位、電流／電壓感測開、DCMCC 12、DCTRIP2 6、DCVOS 63）；0052 機器驅動的 I2S3 從 DT 取 speaker codec；0053 i2c6／I2S0／I2S3 腳位與功放節點。r41 把上電時的時脈／狀態檢查改成 debug 訊息（AFE 在 DAPM 之後的 trigger 才送 BCK，那個時間點必定誤報）。 |
| 補丁／套件 | 7.1 系列 0051～0053；7.4 樹 `a99f368487`、`8cb7071844`、`e8dbbe1f98`。 |
| 上游查證 | 主線 `tfa989x.c`；avicii-mainline（OnePlus Nord，GPL-2.0，採用）；guacamole_nura（OnePlus 7 Pro，TDM 專用，未採用）；原廠容器檔。 |
| 驗證 | r40 晶片 0x0c74；播放中 0x10=0x0016、0x00=0x0018（AMPE＋DCA），TDM 0x20/21/22 = 64 BCK、32-bit 槽、24-bit 樣本；停止後 0x00=0x0011。使用者在場：音量 0、-30 dBFS 1 kHz／500 Hz／2 kHz 都清楚；音量 4、-20 dBFS 明顯較大、不破音。7.4_rc5-r0：PulseAudio sink 60%、-20 dBFS 三段兩輪清楚。**更大音量與長時間播放未測。** |
| 狀態 | 已解決（可回饋上游，尚未送出） |
| 原始紀錄 | [docs/17](../17-參考原廠補齊硬體-2026-12-02.md)；[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### AUD-07 沒有喇叭保護、喇叭音量沒有 dB 資訊

| 項目 | 內容 |
| --- | --- |
| 症狀 | 沒有喇叭保護；`Speaker Playback Volume` 沒有 dB 資訊。 |
| 根因 | 原廠喇叭保護在 audio DSP（以 I2S0 回授的電流／電壓計算），Linux 沒有；機器驅動的 I2S0 仍是 dummy codec。TFA9874 驅動的控制項是增益階（TDMSPKG，數值越大越小聲），沒有 dB 對照。 |
| 解法 | 驅動把增益上限設得比原廠小 3 階、預設小 7 階；UCM BootSequence 把 `Speaker Playback Volume` 固定為 4，由聲音伺服器做軟體音量。I2S0 腳位已設但未使用。 |
| 補丁／套件 | 7.1 系列 0051；device 7-r10（UCM） |
| 上游查證 | 原廠行為。 |
| 驗證 | 喇叭播放清楚、不破音（見 AUD-06）。 |
| 狀態 | 部分解決（以限增益代替保護） |
| 原始紀錄 | [docs/17](../17-參考原廠補齊硬體-2026-12-02.md)；[docs/19](../19-音效UCM-2026-12-03.md) |

### AUD-08 麥克風錄音全 0（mic-type 未設定 → DCC）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 耳機麥克風錄音（`PGA_L_Mux`=AIN1、`ADC_L_Mux`=Left Preamplifier、`UL1_CH1 ADDA_UL_CH1` on、`PGA1 Volume` 4、`arecord -D hw:0,4`）全 0；DAPM 從 AIN1 到 MTKAIF_TX、UL_SRC、UL1 都 On。 |
| 根因 | DT 沒有 `mediatek,mic-type-*`，主線預設 IDLE，PGA 設定等同 ACC，麥克風偏壓直流直接進前級放大器而飽和；SoC UL 高通把飽和值濾成 0（AIN0／AIN2 時 ADC 回滿刻度定值，AIN1 時兩聲道剛好 0）。原廠 accdet `accdet-mic-mode = <2>`（DCC）；原廠 codec mic type 由 Android HAL 執行時設定（`audio_device.xml` 的 `Mic_Type_Mux_*`、`PHONE_MIC_MODE`／`HEADSET_MIC_MODE`，值在 NVRAM），原廠 DT 沒有可抄的屬性。 |
| 解法 | 7.1-r43 補丁 0056：begonia DT `&mt6359codec { mediatek,mic-type-0/1/2 = <3>; }`（DCC）。內建麥克風用 DCC 是依飽和現象推定。 |
| 補丁／套件 | 7.1 系列 0056；7.4 樹 `7c6a6d55fc`。 |
| 上游查證 | 主線 `sound/soc/codecs/mt6359.c` 與 `mt6359.yaml`（mic-type 值）；主線 mt8390／mt8395-genio-common.dtsi（耳機麥克風 DCC = 3）；mt6785-mainline 與 postmarketOS（沒有 begonia 麥克風設定）；原廠 `xiaomi-mt6785-common.dtsi`、`mt6785-afe-clk.h`、`mt6785-mt6359.c`、`mt6785-dai-adda.c`、`mt6785-misc-control.c`、`mt6359.c`（逐項比對 UL 路由、`mt_adc_clk_gen`／`mt_pga_l`／`mt_adc_l`／`mt_mic_bias_1`／`mt_dcc_clk` 事件、init_reg、PMIC MISO GPIO 模式、暫存器位址皆一致）。 |
| 驗證 | 排除過程：用 `/dev/mem` 開 SoC sine 產生器注入 I3／I4（`AFE_SINEGEN_CON2`=2、`AFE_SINEGEN_CON0`=0x04ac2ac1）錄到 -9.9 dBFS → AFE 段正常；清 `AFE_ADDA_UL_SRC_CON0` bit10 看原始值：AIN1／AIN0 時 L 恆 0、R 恆 32375，PGA 選 None 時正常雜訊 → 飽和。r43 修正後：喇叭播 -20 dBFS 時主麥克風（AIN0）1 kHz -26.3 dBFS，靜音約 -76 dBFS；人聲 15 秒對底部說話 AIN0 比 AIN2 大 15～20 dB、對上方說話 AIN2 比 AIN0 大 7～10 dB；耳機麥克風說話 -45～-52 dBFS（雜訊底約 -86）。邊播邊錄 30 秒穩定 -42 dBFS、無 5 ms 以上全 0 段；`systemd-run` 背景錄 180 秒剛好 180.00 秒無斷訊。 |
| 狀態 | 已解決（**原廠內建麥克風是否也用 DCC 未確認**） |
| 原始紀錄 | [docs/16](../16-交接-2026-12-02.md)；[docs/17](../17-參考原廠補齊硬體-2026-12-02.md) |

### AUD-09 第二麥克風訊號偏弱（正常）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 喇叭測試音下 AIN2（Mic2）只有 -60～-82 dBFS。 |
| 根因 | 第二麥克風在聽筒旁（機身上方），離底部喇叭遠。 |
| 解法 | 不需修改。 |
| 補丁／套件 | — |
| 上游查證 | — |
| 驗證 | 人聲測試兩支各自獨立可錄（見 AUD-08）；docs/19 PulseAudio 測試 Mic2 1 kHz -74 dBFS、雜訊底約 -84，與 docs/17 一致。 |
| 狀態 | 已解決（非 bug） |
| 原始紀錄 | [docs/17](../17-參考原廠補齊硬體-2026-12-02.md)；[docs/19](../19-音效UCM-2026-12-03.md) |

### AUD-10 `mt6359-sound: failed to read dmic-mode`

| 項目 | 內容 |
| --- | --- |
| 症狀 | dmesg `mt6359-sound: failed to read dmic-mode`（codec 用預設 0）。 |
| 根因 | DT 沒寫 `mediatek,dmic-mode`；原廠 DT 也沒有（全部是類比 DCC 麥克風，數位麥克風接線模式用不到）。 |
| 解法 | 7.4 系列 0221：照上游 `mt6358.dtsi` 寫 `mediatek,dmic-mode = <0>`，值等於驅動預設，行為不變。 |
| 補丁／套件 | 7.4 系列 0221（kernel 7.4_rc5-r1，pmaports `78433e6fc7`，`pmaports-patches/linux-7.4/0026`）；7.4 樹 `b47c765efb`。7.3 套件**沒有**加入。 |
| 上游查證 | 上游 `mt6358.dtsi`；原廠 DT。 |
| 驗證 | 7.4_rc5-r1 實機訊息消失。 |
| 狀態 | 已解決（只在 7.4） |
| 原始紀錄 | [docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### AUD-11 耳機線控按鍵沒有事件

| 項目 | 內容 |
| --- | --- |
| 症狀 | 按耳機線控沒有任何按鍵事件。 |
| 根因 | 上游 `mt6359-accdet.c` 兩個錯誤：（1）回報 mask 只有 `MT6359_ACCDET_JACK_MASK`，不含 `SND_JACK_BTN_*` 位元，按鍵永遠送不出去；（2）`check_button()` 用的 `cali_voltage` 從來沒有量測，恆為 0。2025-03 Collabora 系列（v2～v4）曾提議「Drop dead code for button detection」，沒有人補上量電壓。 |
| 解法 | 7.3.7-r19 補丁 0210：ACCDET 狀態機回報按下（狀態 0 且已是 headset）時，經選用的 `accdet` IIO 通道讀 MT6359 AUXADC 的 ACCDET 通道（`in_resistance3`，1800 mV／4096）取 mV，照 DT `mediatek,three-key-thr = <0 80 220 400>` 分類，並把 BTN 位元加進 report mask。取樣時機同原廠 `accdet_get_auxadc()`；原廠 efuse 偏移（HPOffset，數 mV）未套用；沒有 `io-channels` 時行為不變（按鍵仍關閉）。 |
| 補丁／套件 | 7.3 系列 0210（`pmaports-patches/linux-7.3/0017`）；7.4 樹 `4cdc47b408`。 |
| 上游查證 | 主線／7.3 `mt6359-accdet.c`（錯誤仍在）；Collabora 2025-03 系列；`mt6359-auxadc.c` 已提供 ACCDET 通道；原廠 `drivers/misc/mediatek/accdet/mt6358/accdet.c` `accdet_get_auxadc()`／`key_check()`。 |
| 驗證 | 需使用者在場以 `evtest` 看 KEY_PLAYPAUSE／VOLUMEUP／VOLUMEDOWN；**2026-12-06 使用者決定不測**。 |
| 狀態 | 部分解決（已實作、未驗證） |
| 原始紀錄 | [docs/16](../16-交接-2026-12-02.md)；[docs/17](../17-參考原廠補齊硬體-2026-12-02.md)；[docs/24](../24-周邊收尾-2026-12-05.md) |

### AUD-12 begonia 沒有 UCM（自寫 UCM 放 device 套件）

| 項目 | 內容 |
| --- | --- |
| 症狀 | PulseAudio 只有 `stereo-fallback`（`hw:0,0`），沒有喇叭／耳機切換與麥克風選擇。 |
| 根因 | 上游 alsa-ucm-conf 沒有 mt6785。 |
| 解法 | device-xiaomi-begonia 7-r10 自寫 UCM，結構比照 mt8390-evk（同為 MT6359 codec）與 mt8192_mt6359，路由沿用 docs/17 實測。喇叭是板上 TFA9874，屬裝置特有，所以放 device 套件不放 alsa-ucm-conf；加 `alsa-ucm-conf` 相依（pmaports MR 6175 做法）。音效卡 driver 名稱 `mt6785-mt6359`：`conf.d/mt6785-mt6359/mt6785-mt6359.conf` → `MediaTek/mt6785-begonia/mt6785-begonia.conf`。路由：播放 `hw:0,0`——Speaker `I2S3_CH1/CH2 DL1_CH1/CH2`；Headphones `HP Mux`=Audio Playback、音量 `Headset`（-10～+8 dB）、JackControl `Headset Jack`。錄音 `hw:0,4`——Mic1 `PGA_L_Mux` AIN0（ADDA UL 第 1 聲道複製到兩聲道）、音量 `PGA1`；Mic2 `PGA_R_Mux` AIN2、UL1 兩聲道改接 ADDA UL 第 2 聲道、音量 `PGA2`；Headset `PGA_L_Mux` AIN1、JackControl `Headset Jack`。<br>**初版問題**：BootSequence 把 FE→BE 路由全關、由各裝置開啟，PulseAudio 探測 profile 時錄音 PCM 開不了，kernel 印 `Capture_1: ASoC: no backend DAIs enabled`（DPCM 沒有 BE 的 FE 會拒絕開啟）。改為 AFE 路由常開（同上游 mt8192_mt6359、mt8390-evk）：BootSequence 接好 `ADDA_DL_CH1/2 DL1_CH1/2`、`UL1_CH1/2 ADDA_UL_CH1`，裝置只切 codec 端（`HP Mux`、PGA mux）。 |
| 補丁／套件 | device 7-r10（VM pmaports `327f74e346`，`pmaports-patches/linux-7.3/0003-device-xiaomi-begonia-add-ALSA-UCM-for-the-mt6785-mt6359.patch`）；原始檔 `device-files/ucm-begonia/`。 |
| 上游查證 | alsa-ucm-conf 上游（2026-11-30，`4c6515d`，MediaTek 只有 mt8183／mt8192／mt8195／mt8365～mt8395）；pmaports 沒有 MediaTek 手機帶 UCM，前例 `device-amazon-biscuit`（MT8163，`ucm2/MediaTek/<裝置>/`＋`conf.d/<音效卡>/` 符號連結）、`device-acer-aspire1`（`-ucm` 子套件）；網路搜尋沒有 mt6785-mt6359 UCM。 |
| 驗證 | PulseAudio 17.0、使用者在場：喇叭 -20 dBFS 1 kHz／500 Hz／2 kHz、sink 60% 清楚；耳機左右清楚；喇叭播放同時錄音 Mic1 1 kHz -42 dBFS（雜訊底約 -82）；耳機麥克風說話段 -53～-61 dBFS（雜訊底約 -88）；拔出自動切喇叭、插回自動切耳機＋耳機麥克風。7.4_rc5-r0 回歸通過。 |
| 狀態 | 已解決 |
| 原始紀錄 | [docs/16](../16-交接-2026-12-02.md)；[docs/19](../19-音效UCM-2026-12-03.md)；[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### AUD-13 PulseAudio 17 的 profile 拆分與手動切換後不再自動切換

| 項目 | 內容 |
| --- | --- |
| 症狀 | （1）PulseAudio 17 對共用同一 PCM 的裝置一律拆成「一個輸出＋一個輸入」的 profile 組合，共 6 個。（2）用 `pactl set-card-profile` 手動切過後，插拔不再自動切換。 |
| 根因 | （1）PulseAudio 17 的行為；UCM 裡照 mt8390-evk 寫的 ConflictingDevice 有沒有寫結果相同。（2）PulseAudio 記住使用者選擇。 |
| 解法 | （1）已知行為，保留 ConflictingDevice。（2）清掉 `~/.config/pulse/*card-database*` 後恢復。 |
| 補丁／套件 | — |
| 上游查證 | mt8390-evk UCM。 |
| 驗證 | 6 個 profile；清除 card database 後自動切換恢復。 |
| 狀態 | 已知行為（有解法） |
| 原始紀錄 | [docs/19](../19-音效UCM-2026-12-03.md) |

### AUD-14 拔耳機後麥克風不切回內建

| 項目 | 內容 |
| --- | --- |
| 症狀 | 拔出耳機後 PulseAudio 選 `HiFi (Headset, Speaker)`：輸出切回喇叭，但輸入停在已不可用的耳機麥克風，預設 source 變成喇叭的 monitor，沒有自動改回 Mic1。 |
| 根因 | **未確認**。推測：PulseAudio 17 的 UCM profile 是「輸出＋輸入」組合，`module-switch-on-port-available` 只切到「另一側相同」的 profile；拔耳機時 Headphones 與 Headset 兩個 jack 同時消失，PA 一次處理一個，順序決定結果。 |
| 解法 | 無。到場收資料的步驟（未執行）：登入桌面後 `pacmd set-log-level 4`，插上再拔掉，收 `journalctl --user -t pulseaudio` 與 `pactl list cards`。 |
| 補丁／套件 | — |
| 上游查證 | PulseAudio 17 `module-switch-on-port-available` 行為。 |
| 驗證 | 2026-12-06 使用者決定不測。7.4_rc5-r0 只驗了輸出：拔出耳機自動切回 Speaker。 |
| 狀態 | 未解決（使用者決定不做） |
| 原始紀錄 | [docs/13](../13-硬體盤點-2026-12-01.md)；[docs/19](../19-音效UCM-2026-12-03.md)；[docs/24](../24-周邊收尾-2026-12-05.md)；[docs/29](../29-Linux7.4上機測試-2026-12-07.md) |

### AUD-15 錄音開頭爆音

| 項目 | 內容 |
| --- | --- |
| 症狀 | docs/19：錄音開頭 0.3 秒有約 -37 dBFS 的聲音（測試音尚未開始）。docs/24 細測：每次開始錄音約 5～10 ms 出現尖峰（最大 18361），之後直流偏移約 150 ms 才收斂。 |
| 根因 | 類比前級＋數位濾波器的啟動暫態。上游 mt6359 codec 與原廠的麥克風偏壓、前級 DCC precharge、ADC 開啟順序與延遲完全相同，AFE UL IIR 高通（35 Hz）也相同，原廠 kernel 一樣會有。Android 推測由 HAL 丟掉開頭資料（未確認）。 |
| 解法 | 不修。kernel 端沒有對應的上游機制，不自行發明；若要處理應在使用者空間（錄音程式丟掉前 150 ms）。 |
| 補丁／套件 | — |
| 上游查證 | 上游 mt6359 codec、原廠 codec、AFE。 |
| 驗證 | 暫停 PulseAudio source 後直接 `arecord -D hw:0,4` 也一樣，排除 PulseAudio。 |
| 狀態 | 查明，不修 |
| 原始紀錄 | [docs/19](../19-音效UCM-2026-12-03.md)；[docs/13](../13-硬體盤點-2026-12-01.md)；[docs/24](../24-周邊收尾-2026-12-05.md) |

### AUD-16 PulseAudio 登出／關機時中止（temp/pulseaudio r99）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 每次登出或關機，pulseaudio 在 `bluez5-util.c:2207 pa_bluetooth_discovery_hook` 引用計數 assertion 中止，留下 core dump。 |
| 根因 | `pa_upower_backend_free()` 釋放 UPower 後端時沒有移除 D-Bus filter 與 signal match，之後 UPower 訊號經 `filter_cb()` 存取已釋放的記憶體（use-after-free）。PulseAudio 17.0 與 master 的 `upower.c` 都是同樣程式碼；docs/23 時只判定為上游錯誤、未處理。 |
| 解法 | 自寫修正：釋放前先移除 matches 與 filter。以 Alpine APKBUILD 分支成 pmaports `temp/pulseaudio` 17.0-r99。建置問題：pmbootstrap 不展開 APKBUILD 裡 `case $CARCH` 的 makedepends，缺 `webrtc-audio-processing-1-dev`，改為直接列進 makedepends；memblock-test、srbchannel-test 需要可寫的 `/dev/shm`，pmbootstrap chroot 沒有，設 `options="!check"`（其他 49 項測試通過）。 |
| 補丁／套件 | `temp/pulseaudio` 17.0-r99（`pmaports-patches/linux-7.3/0018-temp-pulseaudio-fork-to-fix-the-abort-at-logout-17.0.patch`） |
| 上游查證 | PulseAudio 17.0 與 master `upower.c`（同樣問題）；Alpine community/pulseaudio 17.0-r10（沒有修正）。修正本身是自寫，尚未回報上游。 |
| 驗證 | 藍牙模組（module-bluetooth-discover）與 upowerd 都在時啟動／停止 3 輪，沒有新 core dump。**實際登出／關機尚待觀察。** |
| 狀態 | 部分解決（實際登出未驗證；之後 Alpine 修好可移除 temp 套件） |
| 原始紀錄 | [docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md)；[docs/24](../24-周邊收尾-2026-12-05.md) |

### AUD-17 「PipeWire 沒有 sink」與 pipewire／pulseaudio 並存（誤判）

| 項目 | 內容 |
| --- | --- |
| 症狀 | docs/18 驗證時 `wpctl status` 是空的，被記為「PipeWire 沒有 sink」；docs/23 記錄手機同時裝了 pipewire 與 pulseaudio。 |
| 根因 | 手機的音效後端是 PulseAudio（`postmarketos-base-ui-audio-backend-pulseaudio`）；`pulseaudio-wireplumber` 的 `51-pulseaudio.conf` 關閉 WirePlumber 的 `hardware.audio`／`hardware.bluetooth`，所以 wpctl 一定是空的。pipewire 只是 base-ui 的相依。 |
| 解法 | 不需處理；檢查音效改用 PulseAudio 工具（`pactl`、`paplay`）。同一原因，每次登入 journal 會有 `pipewire-pulse.socket: Socket service pipewire-pulse.service not loaded, refusing.` 與 `Failed to listen on PipeWire PulseAudio.`：`pipewire-systemd` 預設啟用這個使用者 socket，但 PulseAudio 後端不裝 `pipewire-pulse`。PulseAudio 由用戶端自動啟動（`pactl info` 正常回應 `/run/user/10000/pulse/native`），可忽略；這是 pmOS 套件組合本身的行為，維持原狀（2026-12-09 v0.1.0 實機確認）。 |
| 補丁／套件 | — |
| 上游查證 | pmOS `pulseaudio-wireplumber` 設定與預設後端。 |
| 驗證 | PulseAudio 看得到音效卡。 |
| 狀態 | 已排除（誤判，不需處理） |
| 原始紀錄 | [docs/19](../19-音效UCM-2026-12-03.md)；[docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md)；[docs/24](../24-周邊收尾-2026-12-05.md) |

### AUD-18 藍牙 A2DP 與通話（HFP／BTCVSD）

| 項目 | 內容 |
| --- | --- |
| 症狀 | （1）A2DP 第一次 connect 失敗：`a2dp-sink profile connect failed … Protocol not available`。（2）kernel 沒有 RFCOMM 時 bluetoothd 報 `Unable to connect Hands-Free Voice gateway: socket(STREAM, RFCOMM): Protocol not supported`。（3）開 RFCOMM 後切到 HFP：建立 16 kHz 單聲道 sink／source，btmon 看到 `Enhanced Setup Synchronous Connection`（Data Path = HCI）與 `Synchronous Connect Complete` 成功（eSCO、Air mode Transparent），但 `hciconfig` sco rx／tx 一直是 0，錄音沒有樣本。 |
| 根因 | （1）PulseAudio 預設閒置 20 秒自動結束，藍牙 MediaEndpoint 隨之註銷。（2）config 由 arm64 defconfig 衍生，沒開 RFCOMM／BNEP。（3）MediaTek connsys 的 SCO 語音走 BTCVSD（與 connsys 共用記憶體），不走 HCI；上游有 `sound/soc/mediatek/common/mtk-btcvsd.c`（`mediatek,mtk-btcvsd-snd`，有 binding、DT 參數可沿用原廠），但沒有任何 DTS／machine driver 接上它；即使接上也是獨立 ALSA PCM，而 PulseAudio 只支援經 HCI socket 的 SCO，不支援 SCO 走 PCM。 |
| 解法 | （1）測試時 `pulseaudio --start --exit-idle-time=-1` 並保持 ssh 連線。（2）kernel 7.3.7-r2 開 `BT_RFCOMM=m`、`BT_RFCOMM_TTY=y`、`BT_BNEP=m` 等（細節見[藍牙頁](CONNECTIVITY.md)）。（3）要用就得換 PipeWire（bluez5 SCO offload）或自寫橋接，屬架構選擇；**2026-12-05 使用者決定先不做**，音效後端維持 PulseAudio。 |
| 補丁／套件 | kernel 7.3.7-r2（`pmaports-patches/linux-7.3/0004`） |
| 上游查證 | 上游 `mtk-btcvsd.c` 與 binding、原廠 DT、PulseAudio／PipeWire 能力。 |
| 驗證 | A2DP：耳機 QCY T20，SBC，sink 30% 三段測試音清楚；A2DP 連播 3 分鐘同時 Wi-Fi scp 100 MB 不斷音。開 RFCOMM 後 PulseAudio 耳機 card 多了 `handsfree_head_unit`，但沒有聲音資料。 |
| 狀態 | A2DP 已解決；HFP 使用者決定不做 |
| 原始紀錄 | [docs/13](../13-硬體盤點-2026-12-01.md)；[docs/19](../19-音效UCM-2026-12-03.md)；[docs/24](../24-周邊收尾-2026-12-05.md) |

### AUD-19 其他開機訊息：`audio-routing not found: using legacy probe`、accdet caps

| 項目 | 內容 |
| --- | --- |
| 症狀 | dmesg `audio-routing not found: using legacy probe`；accdet 每次開機印 caps 訊息。 |
| 根因 | 前者是主線機器驅動對較新 DT 寫法的提示，與原廠無關；後者是驅動本身的訊息。 |
| 解法 | accdet：kernel r14 補丁 0254 改為 debug 等級。audio-routing：不處理（維護者 2026-12-17 決定先不動）。 |
| 補丁／套件 | kernel 7.4_rc5-r14 的 0254（accdet caps 改 `dev_dbg`，未發布）；audio-routing 無 |
| 上游查證 | 對照原廠 DT。 |
| 驗證 | 7.4 回歸音效正常；docs/23（7.3.7-r16）後 accdet caps 仍存在。 |
| 狀態 | accdet caps 已改等級；audio-routing 維持不處理 |
| 原始紀錄 | [docs/23](../23-熄屏省電與開機訊息清理-2026-12-05.md)；[docs/29](../29-Linux7.4上機測試-2026-12-07.md)；[docs/35](../35-發布前修正詳述-2026-12-18.md) 第 14 項 |

### AUD-20 聽筒（receiver）沒有 UCM 裝置

| 項目 | 內容 |
| --- | --- |
| 症狀 | 2026-12-09 發布前清查：聽筒從來沒有測過；`alsaucm` 只列出 Speaker／Headphones／Mic1／Mic2／Headset，沒有聽筒。 |
| 根因 | 驅動已有路徑（MT6359 codec：DACL → `RCV Mux` → `Receiver`，音量 `Handset Volume` 0～18，-10 dB 起每格 1 dB），但 device 套件的 UCM（AUD-12，自寫）沒有寫聽筒裝置。 |
| 解法 | device 7-r26：`ucm2/HiFi.conf` 新增 `SectionDevice."Earpiece"`（Enable 設 `RCV Mux` 為 `Voice Playback`、Disable 設回 `Open`；`PlaybackPriority 50`，比 Speaker 低，所以預設輸出仍是喇叭；`PlaybackMixerElem "Handset"`），與 Speaker、Headphones 互斥；`ucm2/init.conf` 開機時把 `RCV Mux` 設 `Open`、`Handset Volume` 設 8。要用聽筒時手動選（例如 `pactl set-sink-port` 或 `alsaucm set _enadev Earpiece`）。 |
| 補丁／套件 | device-xiaomi-begonia 7-r26（repo `pmaports-patches/linux-7.4/0029-…`）。 |
| 上游查證 | alsa-ucm-conf 沒有 begonia／MT6785 的 UCM（AUD-12）；控制項名稱來自主線 `sound/soc/codecs/mt6359.c`；裝置名 `Earpiece` 沿用 alsa-ucm-conf 常見命名。 |
| 驗證 | 2026-12-09：先在 r25 手機上暫換 UCM 播放靜音，DAPM 顯示 `RCV Mux`、`Receiver`、DACL 上電，無錯誤；`alsaucm` 可列出並切換 Earpiece。裝 r26 後在場測試：`alsaucm set _enadev Earpiece` 後 `RCV Mux`＝Voice Playback，`speaker-test` 440 Hz 約 9 秒，**使用者確認聽筒聲音清楚、音量合理**；停用後 `RCV Mux` 回到 Open。 |
| 狀態 | ✅ 已解決 |
| 原始紀錄 | [docs/29](../29-Linux7.4上機測試-2026-12-07.md) 發布前修正一節 |

### AUD-21 沒有在手機上登入時沒有聲音（預設帳號不在 `audio` 群組）

| 項目 | 內容 |
| --- | --- |
| 症狀 | 2026-12-14 v0.1.3 刷機後，從 RustDesk 用無頭 X11 Xfce（`xfce-x11-remote`，開機由 systemd 使用者服務啟動）播放沒有聲音：`pactl` 只有 `auto_null`，`aplay -l` 顯示 `no soundcards found`，但 `/proc/asound/cards` 有 `mt6785-mt6359`。 |
| 根因 | `/dev/snd/*` 是 `root:audio 0660`，存取權靠 logind 的 uaccess ACL，只發給 seat0 上的 active session。預設帳號不在 `audio` 群組（`pmaports.cfg` 的 `install_user_groups=netdev,plugdev,wheel`），無頭桌面與 SSH 都沒有 seat session，所以 PulseAudio 開不了音效卡。刷機前用 LightDM 登入時有 seat session，所以沒遇過。 |
| 解法 | **照上游，映像不加 `audio` 群組**（使用者決定）；在 INSTALL.md／INSTALL.en.md 第 8 節與首頁說明狀況與處理方式：需要時 `sudo addgroup user audio` 後重開機，並寫明代價。維護者測試機已手動加入。 |
| 補丁／套件 | 無（只改文件）。 |
| 上游查證 | pmbootstrap `pmb/install/_install.py` `set_user()`：群組取自 `pmaports.cfg` 的 `install_user_groups`（pmbootstrap 自己的預設值含 audio、video），再加 UI 套件的 `_pmb_groups`；pmaports `63713ff744`（Aster Boese，2026-06-12，MR 8803）以安全為由從 `install_user_groups` 移除 audio、video。 |
| 驗證 | 測試機 `addgroup user audio` 並重開後，PulseAudio 預設 sink 為 `HiFi__Speaker__sink`；4 秒 1 kHz -20 dBFS 播放中 TFA9874 0x00=0x0018、0x10=0x0016，使用者確認喇叭有聲音。本機 seat session 下不加群組的播放仍未實測（見「未解決與待確認」）。 |
| 狀態 | ✅ 已記錄（照上游，文件說明處理方式） |
| 原始紀錄 | docs/32 第 9a 節（無頭桌面）；本條 |

## 試過但不採用的做法

- **沿用主線 mt8192-mt6359 機器驅動**：寫死 RT1015／RT5682 的 DAI 名稱，`mediatek,dai-link` 篩選只在有 ADSP 時作用；改寫 `mt6785-mt6359.c`（AUD-01）。
- **完整移植 Collabora accdet 系列**：binding（1/19）被 DT 維護者要求改寫、沒有後續，其餘只有 Reviewed-by；只取 3/19 比對表（AUD-03）。
- **guacamole_nura 的 TFA 驅動**：TDM 專用，改用 avicii-mainline 版（AUD-06）。
- **UCM BootSequence 關掉所有 FE→BE 路由、由裝置開啟**：DPCM 拒絕開沒有 BE 的 FE，改為 AFE 路由常開（AUD-12）。
- **用 codec 的 Sgen 判斷錄音問題**：主線 MT6359 的 `AIF Out Mux` 沒有 Sgen 的 DAPM 路由，codec sine 產生器根本沒開，錄到 0 曾讓人誤判「不是麥克風或類比端問題」；改用 SoC 端 sine 產生器注入（AUD-08）。
- **「MTKAIF 第三通道相位與重置相關」**：23 輪實驗推翻（AUD-02）。
- **kernel 端處理錄音爆音**：沒有上游機制，不自行發明（AUD-15）。
- **HFP 改用 PipeWire 或自寫 BTCVSD 橋接**：架構選擇，使用者決定不做（AUD-18）。

## 未解決與待確認

- 耳機線控按鍵（0210）已實作但沒驗證；原廠 efuse 偏移未套用（AUD-11）。
- 拔耳機後輸入不切回內建麥克風，根因未確認（AUD-14）。
- PulseAudio 修正（`temp/pulseaudio` r99）在實際登出／關機下尚待觀察；修正尚未回報上游（AUD-16）。
- 本機 seat session（buffyboard 或桌面登入）下的音效實際使用未測：所有 docs/19 測試都在 ssh 下暫時開放權限進行。
- 喇叭更大音量與長時間播放未測；沒有喇叭保護（AUD-06、AUD-07）。
- 內建麥克風用 DCC 是推定，原廠實際值未確認（AUD-08）。
- 聽筒只驗證了 ALSA 直接播放；在 PulseAudio 下切換 port、通話情境未測（本專案不做通話）。
- 音效驅動載入時關 LDO 為何會重置：未確認（AUD-02）。
- `amixer` 需要 sudo（使用者不在 `audio` 群組，見接手提示與 AUD-21）。
- 可回饋上游（尚未送出，需使用者同意）：MT6785 AFE／機器驅動、TFA9874 驅動、mt6359-accdet 比對表與按鍵修正、PulseAudio UPower 修正。
- 0221（dmic-mode）沒有加進 7.3 套件；7.3 已不再維護。

## 接手提示

- **ssh 下看不到音效卡是正常的**：`/dev/snd/*` 是 `root:audio 0660`，權限靠 logind 的 uaccess，只給本機 seat session（無頭桌面也一樣，見 AUD-21；使用者文件在 INSTALL.md 第 8 節）。測試時暫時 `chmod o+rw /dev/snd/*`（重開即恢復），或 `sudo amixer`。
- **ssh 測試時保持連線**：最後一個 ssh 斷線約 10 秒後 user manager 會停止，PulseAudio 與背景錄音一起結束；用 `nohup` 也會被 session 結束砍掉。長時間錄音用 `systemd-run`。測藍牙時 PulseAudio 加 `--exit-idle-time=-1`。
- **amixer 讀 jack 狀態要加 `iface=CARD`**：`amixer cget iface=CARD,name="Headset Jack"`；少了 `iface=CARD` 會讀回空值（曾因此把 50 輪空值誤記為「每輪都是 on」）。jack 狀態也可用 EVIOCGSW 或 `evtest` 看 `mt6785-mt6359 Headset Jack`。
- **耳機要插到底**：沒插到底會左右不分、只偵測到 HEADPHONE、麥克風無聲，很容易誤判成驅動問題。
- **用 PulseAudio 工具檢查**，不要用 `wpctl`（WirePlumber 的 audio 被關閉，一定是空的）。
- 手動 `pactl set-card-profile` 後自動切換會失效，清 `~/.config/pulse/*card-database*`。
- 測試音量慣例：喇叭 sink 60%、-20 dBFS 1 kHz／500 Hz／2 kHz；耳機 sink 30%（使用者要求）。
- 直接驗 AFE：`aplay -D hw:0,0`、`arecord -D hw:0,4`；錄音問題可用 SoC sine 產生器（`AFE_SINEGEN_CON0/2`）注入分段排除，**不要用 codec Sgen**。
- 改 DT 測試（例如 mic-type）可只換 dtb；只換 dtb 時要放 `/boot/dtbs/mediatek/` 再重跑 `mkinitfs`。
- 音效相關的偶發重置驗證至少 10 輪以上，當初以 23 輪全新開機定案。
- 建議的下一步：在本機 seat session 實際用一次（播放、錄音、插拔）；若要繼續，收集 AUD-14 的 PulseAudio debug log，以及請使用者在場以 `evtest` 驗證線控按鍵。
