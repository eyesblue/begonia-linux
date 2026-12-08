# Hardware support and verification

[繁體中文](HARDWARE.md) · [Home](../README.md) · [Porting docs index](porting/README.md) (Chinese)

Applies to: Xiaomi Redmi Note 8 Pro (begonia), SoC MediaTek MT6785 (Helio G90T).
Last updated: kernel `7.4_rc5-r4`, `device-xiaomi-begonia` 7-r26 (2026-12-09). The test device has a **CSOT panel**.

Status symbols: ✅ works and tested · ⚠️ partly works or has known issues · ❔ driver exists but unverified · ❌ not supported · 🚫 decided not to do

## Summary table

| Feature | Chip | Bus/address | Driver | Status | Notes |
| --- | --- | --- | --- | --- | --- |
| Display panel (CSOT) | Novatek NT36672A | DSI | mediatek-drm, panel-novatek-nt36672a | ✅ | [DISPLAY](porting/DISPLAY.md) (Chinese) |
| Display panel (Tianma) | Novatek NT36672A | DSI | same as above | ❔ | No Tianma unit to test; init sequence matches the original firmware |
| Backlight / panel bias | TI LM36274 | i2c-1 0x11 | ti-lmu, lm36274 | ✅ | Boot brightness 1503 |
| GPU | Mali-G76 MC4 | — | panfrost | ✅ | GLES 3.1, kmscube about 54 fps |
| Touch | Novatek NT36672A (TDDI) | SPI1 `spi1.0` | novatek-nvt-ts-spi | ✅ | Up to 5 fingers; r2 fixes interrupt ordering |
| Power and volume keys | MT6359/GPIO | — | mtk-pmic-keys, gpio-keys | ✅ | Power key handled by keyd |
| Vibration motor | — | — | regulator-haptic | ✅ | |
| Accelerometer + gyroscope | Bosch BMI120 | SPI0 `spi0.0` | bmi160_spi | ✅ | mount-matrix configured |
| Magnetometer | AKM AK09918 | i2c-2 0x0c | ak8975 | ✅ | mount-matrix measured (r1) |
| Proximity sensor | Sensortek STK3332 | i2c-2 0x47 | stk3310 | ✅ | Proximity only; ALS reading is always 0 |
| Ambient light sensor | TSL2591-compatible chip | i2c-2 0x39 | tsl2591 | ✅ | Interrupt pin unknown, uses polling |
| Wi-Fi | MT6785 CONNSYS | — | vendor WMT + gen4m (`wlan_gen4m`) | ✅ | 2.4/5 GHz; power saving on by default |
| Bluetooth | MT6785 CONNSYS | BTIF | btmtk_wmt | ✅ | LE and A2DP tested; HFP not planned |
| GPS, FM | CONNSYS | — | none | 🚫 | |
| USB device mode | MT6785 SSUSB | — | mtu3 | ✅ | USB networking `172.16.42.1` |
| USB OTG / dock | MT6785 SSUSB | — | xhci-mtk, tcpci_mt6360 | ✅ | USB stick, card reader, RTL8153, mouse, charging through the dock |
| microSD | — | MSDC1 (mmc0) | mtk-msdc | ✅ | UHS-I SDR104 |
| Internal storage | UFS | — | ufshcd-mtk | ✅ | |
| Charger / Type-C | MT6360 | i2c-4 0x34 | mt6360_charger, tcpci_mt6360 | ✅ | 5 V only; charging stops outside 0 to 50 °C |
| Second charger chip | SMB1351 | i2c-8 0x1d | none | ❌ | No upstream driver; 9 V fast charging not supported |
| Battery level | MT6359 AUXADC | — | generic-adc-battery, adc-battery-helper | ✅ | Estimated from voltage and current |
| Temperature | LVTS, battery/charger NTC | — | lvts_thermal, generic-adc-thermal | ✅ | 19 thermal zones; throttling at battery 45 °C |
| Notification LED | MT6360 | — | leds-mt6360 | ✅ | |
| IR transmitter | — | PWM | pwm-ir-tx | ✅ | |
| Audio AFE | MT6785 AFE | — | mt6785-mt6359 machine | ✅ | [AUDIO](porting/AUDIO.md) (Chinese) |
| Audio codec | MT6359 | PWRAP | mt6359, mt6359-accdet | ✅ | Headphone, microphone (DCC), headset detection |
| Speaker amplifier | NXP TFA9874 | i2c-0 0x34 | tfa9874 | ✅ | No speaker protection algorithm |
| Headset inline-remote buttons | MT6359 accdet | — | mt6359-accdet | ❔ | Implemented; the user decided not to test |
| NFC | NXP | i2c-3 0x28 | nxp-nci_i2c | ❔ | Driver binds; not verified with a tag |
| RTC | MT6359 | — | rtc-mt6397 | ✅ | |
| Watchdog | TOPRGU | — | mtk_wdt | ✅ | systemd feeds it every 30 seconds |
| Suspend | — | PSCI | s2idle | ✅ | deep unavailable (SPM missing) |
| Charging while off | — | — | initramfs hook | ✅ | Shows `Charging NN%` |
| Camera | — | — | none | 🚫 | |
| Modem (calls, SMS, mobile data) | MT6785 modem | — | none | 🚫 | |
| Fingerprint | — | — | none | 🚫 | Requires TEE |
| APU (AI accelerator) | — | — | none | 🚫 | |
| Hardware video decoding | VDEC | — | none | 🚫 | Evaluated and decided not to do |

The reasons for unsupported and not-planned features are in [NOT-SUPPORTED](porting/NOT-SUPPORTED.md) (Chinese).

## 7.4_rc5 on-device verification record

Automated regression (checked over SSH after boot, compared against 7.3.7-r21):

| Item | Result |
| --- | --- |
| Boot state | `running`, no failed services |
| Loaded modules | 97 |
| Wi-Fi | Connected, 5745 MHz, 433 Mbit/s, 0% loss pinging the gateway |
| Bluetooth | `hci0 UP RUNNING` |
| Backlight | 1503 |
| Display / GPU | DSI-1 connected, panfrost |
| Sensors | 9 IIO devices; accelerometer, light, proximity, and magnetometer all give readings |
| Audio | UCM HiFi works; ALSA playback and recording succeed |
| Charging | mt6360 online, Charging |
| Stability | SSH read uptime every minute, increasing continuously for 28 minutes; there is also a 3-hour continuous-operation record |

Tests with the user present:

| Item | Method | Result |
| --- | --- | --- |
| Touch | `evtest` recording for 2 minutes: four corners, center, swipes, multi-finger | 61 touches, up to 5 fingers |
| Touch (r2) | DPMS off/on for 12 rounds while touching continuously | Touch normal, 0 `slot N` warnings |
| Speaker | -20 dBFS 1 kHz / 500 Hz / 2 kHz | All three tones clear (two rounds) |
| Headphone | Insert: auto-switch to headphone, left/right channels | Correct; unplugging switches back to speaker |
| Earpiece (r26) | Select Earpiece in UCM, 440 Hz for about 9 seconds | Clear, reasonable volume |
| Screen off / on | Power key short press x3 | Normal, brightness kept |
| s2idle | `rtcwake -m freeze -s 15` x3 | 3/3 succeeded (woken by Wi-Fi after about 1.2 seconds, same as 7.3) |
| USB OTG | USB stick, card reader | Mounted read-only, read files at 38/30 MB/s |
| USB-C dock | Hub + card reader + RTL8153 + mouse + USB stick | Charging through the dock; wired network, storage, and mouse all normal |
| SD card | 32 GB SDHC | SDR104, read 80 MB/s |
| Power off | `systemctl poweroff` | Powers off normally; long-press power key boots it again |
| Magnetometer | Compare to geomagnetic north after hard-iron calibration | Measured mount-matrix, correct heading |

For the detailed process see [docs/29](29-Linux7.4上機測試-2026-12-07.md) (Chinese).
