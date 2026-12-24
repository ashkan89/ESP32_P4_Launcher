# Guition JC1060F570C (ESP32-S31, 7" 1024x600)

Board id `guition_s31_7`. First port to a chip other than the ESP32-P4. It has its own project, `launcher_s31/`, built
with **ESP-IDF 6.1.1** (5.5 doesn't know the S31); the P4 boards stay on 5.5.6. The sources are shared: `launcher/main`,
`components/`, `launcher/sdkconfig.defaults` and `launcher/partitions.csv`. P4 `.papp` files run unchanged.

## Build and flash

```powershell
# in a shell with ESP-IDF 6.1.1's export.ps1 loaded
cd launcher_s31
idf.py -DLX_BOARD=guition_s31_7 -p COM13 build flash
```

After flashing over USB the chip can stay in ROM download mode (strap register 0x48 instead of 0x58) and software resets
don't leave it: press RESET or replug the board. The same over JTAG: arm the LP watchdog (0x20801000) for a full reset.
Sometimes the USB link itself hangs after flashing (Windows: "A device attached to the system is not functioning"): the PC
never saw the board leave and keeps its old USB address, where nobody answers. Only a new connection helps: unplug every cable for
10 seconds (on 2026-12-23 a first RESET press changed nothing), or as administrator restart the device in Windows (`pnputil
/restart-device`, not tried yet). Seen 3 of 3 times after esptool ran with its stub, never with `--no-stub`
(what `idf.py flash` uses for this chip): always pass `--no-stub`. The ESP Tool web page uses the stub, so expect it there.

Releases (preview, from 0.53.0): `tools/make_release.py` takes `launcher_s31/build` and writes `lx_s31g7.bin` (Settings → Update,
`/usb/update/launcher.bin`) and `launcher_guition_s31_7_full.bin` (first install at 0x0). The update from a USB drive was tested
(0.52.1 -> 0.53.0, 2026-12-23), and so was the first install with empty settings: it starts, joins the Wi-Fi saved on the drive.

## State (2026-12-22)

| Part | State |
|---|---|
| Display, 2 frame buffers, PPA | works, 40 Hz |
| Touch (GT911, polled) | works |
| Apps (loading, threads, FAST memory) | smoke tests and `ppa_test` pass (`irq_test` has no free pins here); executable memory for JITs (gba) not tried |
| Wi-Fi (in the chip), NTP, Store catalogue | works |
| USB host: drives | works (high speed); a high-speed hub with a drive, a DualShock 4 and a keyboard: all found, port at full speed |
| Clock chip (RX8025T) | set and read back; not tried over a power cut |
| Audio (ES8389) | initialises and plays; not listened to |
| SD card | pins checked with the schematic, not tried with a card; without one, apps, setup, the Wi-Fi network and the launcher's own files live on a USB drive (docs/USB_DRIVES.md) |
| Microphone | not tried |
| Ethernet (IP101) | works: 29 Mbit/s down, 46-63 up, HTTPS 15 down; used before Wi-Fi |
| Bluetooth LE for apps | works: `ble_test` as central and as peripheral against a P4 board, all checks pass; Wi-Fi beside it too |
| Bluetooth gamepads | an 8BitDo Ultimate 2C (BLE) works; the list is saved on the SD card, else on the USB drive (/usb/config), and so are button mappings, the shared database and pictures, "Show FPS", the "At boot" app and DevLink over the network |
| Bluetooth speaker | built in (same code as with a USB dongle on the P4), not tried with a device; saved like the gamepads |
| ESP-NOW, battery, app header pins, camera, HIDD, USB SD mode | not there yet; apps get "unsupported" |

## What differs from the P4

- No L2 cache: 64-byte lines (`LX_CACHE_LINE`), `cache_autoload` unsupported.
- PSRAM is executable at its own address (`LX_PSRAM_EXEC`). A second executable mapping, as on the P4, ends in a fatal
  "MSPI PSRAM error".
- SIMD exists on core 1 only and isn't the P4's: `papp_chip_rev()` returns -1, so apps take their C code.
- Wi-Fi speed: ESP-IDF's default TCP window (5760 bytes) held internet downloads at 2 Mbit/s; `sdkconfig.board` now has
  large windows and enough receive buffers. The rest is the radio: the printed antenna sits flat behind the display and
  there is no connector for another. At -71..-79 dBm the board gets 2-5 Mbit/s where a 7" P4 beside it (-66..-70 dBm) gets
  5-12. The chip's counters show damaged and repeated packets, no full buffers. Measured: Wi-Fi 4 beats Wi-Fi 6 (used),
  running the display costs reception (up to 40%); LCD pin drive, PSRAM pin drive, PSRAM at 200 MHz, 15 dBm and a 40 MHz
  channel don't help. Not tried: close to the access point.
- Ethernet: IP101 on RMII through `components/eth_ip101` (driver from the espressif/ip101 package, IDF 6 has none). Its
  driver takes received packets from malloc, so from internal RAM: with the large TCP window a download left 748 bytes
  free. `eth_ip101/CMakeLists.txt` points that at PSRAM (P4 boards too); the low point is now ~37 KB with the USB drive
  busy as well (one run showed 8 KB, not explained or seen again). Open: a USB drive stopped answering ("Transfer
  failed: Status 3") around the time the cable was first plugged in, cured by a restart; DevLink `get` sometimes loses
  its reply while the network is busy. Pulling the cable puts the board back on Wi-Fi, DNS included.
- The Wi-Fi and Bluetooth radio is in the chip: no esp_hosted, `lx_native_radio.c` answers for the C6 calls.
- Bluetooth: `lx_bt_native.c` puts the chip's own dual-mode controller where the P4 has a USB dongle (`LX_BT_NATIVE`), so
  apps, speaker and gamepads share one stack. Wi-Fi goes into modem sleep while Bluetooth is on (the two share the radio)
  and back to full power after it.
- Bluetooth off switch: top right on the Bluetooth screen (`lx_bt_enable`, NVS "bt_off", `papp_dev.py bt on|off`; on by default).
  A saved gamepad or speaker keeps Bluetooth running all the time; off frees 69 KB of internal RAM at the home screen (54 -> 123 KB,
  the same after 4 rounds). To the rest it looks like an unplugged dongle: saved gamepads wait, apps get "no BLE". Right after
  switching off the largest free block is 22-36 KB (the freed RAM is in pieces), after a restart 86 KB.
- Internal RAM is the tight part: 116-120 KB free at the home screen, and Bluetooth takes ~66 KB while it runs. An app with
  Bluetooth, Wi-Fi and three threads once went down to 35 bytes. Hence: plain `malloc` from 2 KB goes to PSRAM (16 KB on the
  P4), fewer Wi-Fi and Bluetooth buffers, no radio sleep code in IRAM, and app stacks go to PSRAM when they would leave less
  than 100 KB (`lx_stack_to_psram`). The same app now keeps 30-37 KB. FAST memory (an app's FAST region, `PAPP_MEM_FAST`
  blocks from 1 KB) is refused when it would leave less than 40 KB (`lx_fast_refused`): SNES with Bluetooth on went down to
  15.7 KB, now 39.7 KB. It costs no speed: SNES runs at 59-60 fps and NES shows 39.8 fps (the panel's 40 Hz) with FAST in
  either memory. `min_internal` in `info` reads far too low here (IDF
  adds up each heap region's own minimum): poll `free_internal` instead.
- Where the internal RAM goes, against the 7" P4 v3 (~297 KB free at the home screen): the chip has 128 KB less, its own Wi-Fi
  takes ~55 KB and its own Bluetooth controller ~45 KB (on the P4 both run in the C6), and ~21 KB more is code and data, of
  which the radio code is the largest part. Wi-Fi receive buffers (static / window), free at the home screen / lowest in the
  first 30 s (sampled every 0.5 ms, Bluetooth on) / download from the local network at -72 dBm, 5 x 6 s a run:
  16/32 = 52 / 32.7 KB, 3.7 and 3.9 Mbit/s; 12/24 = 59 / 39.5 KB, 3.5; 8/16 (in use) = 66 / 46.5 KB, 3.8 and 3.4. Not measured
  close to the access point, where a small window could cost more.
- USB library 1.7.0 (IDF 6): a high-speed hub turned away by the launcher left the root port dead: the refused device is freed
  before the power-off, and the library never recovers a port whose disconnect finds no device. `port_power_retry` in
  lx_input_usb.c recovers it after 1 s (a one-off "Failed to issue root port reset" in the log is part of that).
- After `papp_dev.py reboot` (2 of 2; once after a JTAG reset too) DevLink looks dead although the board runs: commands arrive
  and are carried out, but no reply leaves (USB-Serial-JTAG: `serial_in_ep_data_free` stays 0, no IN_EMPTY interrupt; setting
  `wr_done` by hand does not help). A full reset (RESET, or the LP watchdog over JTAG) cures it. Cause not found.
- IDF 6: `json` and `usb` are managed components, mbedTLS 4 (PSA random numbers, private `sha256.h`: `lx_sha256.h`). The
  stock USB host claims whole interfaces only (`claim_endpoint` in lx_svc_usbh.c falls back to that).

## Display and PSRAM bandwidth

The RGB panel is scanned out of PSRAM all the time. When an app draws (PPA and CPU writes) the scan-out can run dry: the
picture jumps. IDF logs `LCD underrun` from its interrupt, also into the USB link, where it broke DevLink replies; the launcher
counts them instead (`rgb_underrun.h`): `lcd_underruns` in `papp_dev.py info`.

The cure is `mem_arb_req0_pri` in the PSRAM controller (SPIMEM2, 0x2050203C bit 10): reads before writes. IDF 6.1.1 has a
function for it but compiles it in for later chips only; on our v0.0 chip the bit works. Set in `board_display.c`.
Underruns in 5 s with Sprite Demo, alone / plus constant screen reads:

| Pixel clock | Reads first | Underruns |
|---|---|---|
| 43 MHz (50 Hz) | no | 0-4 / 42-73 |
| 43 MHz (50 Hz) | yes | 0 / 0 |
| 34 MHz (40 Hz, in use) | yes | 0 / 0 |

Stress runs of 2026-12-23 (34 MHz; full-screen drawing at 1024x600, counted with `lcd_underruns`):

| Load beside the drawing | Time | Underruns |
|---|---|---|
| none / 12 scaled sprites / sprites + sound + BLE scan / sprites + download + BLE scan | 40-60 s each | 0 |
| download + USB writes and reads + sound + BLE scan | 180 s | 0 |
| the same + sprites | 180 s | 0 |
| sprites + download + sound + BLE scan + 1 MB memory copies without pause | 600 s | 0 |
| all of it, copies and USB together | 180 / 180 / 120 s | 1 / 2 / 1 |
| the same without Bluetooth and sound | 90 s | 2 |
| check of the counter: that load with "reads first" off | 20 s | 75 |

34 MHz, the timings and the 64-byte DMA burst are those of Guition's own demos (JC1060F570C_I_W_Y.zip). PPA bursts are 32
bytes (`LX_PPA_BURST`); with 128 there were far more underruns. The interconnect's QoS priority changed nothing. Guition also runs
the PSRAM at 200 MHz and the code from PSRAM; we keep 250 MHz and flash. Changing the pixel clock to 36 MHz on the running
display (a test) left it in a permanent underrun: set it at start-up only.

## CPU at 360 MHz (Settings switch, off by default)

`board_clock.c`, `bsp_cpu_boost()`: the CPU's PLL at 40 MHz x 9 instead of x 8, switched while running. ESP-IDF supports 320 MHz
at most, so this is overclocking: tested on one board (2026-12-23, desk, chip at 38-47 C). PSRAM (250 MHz) and voltage unchanged.

| | 320 MHz | 360 MHz |
|---|---|---|
| CoreMark, 1 / 2 cores | 1144 / 2266 | 1289 / 2547 (+12.5%) |
| perf_bench 3D (plain C) | 34.8 fps | 37.3 fps (+7%) |

- The flash runs from the same PLL (320 / 4): it moves to the BBPLL (480 / 6) and stays at 80 MHz. The memory and system buses
  follow the CPU: 180 / 120 MHz, ESP-IDF's limits are 160 / 106.7 (the memory bus divider stops at 2). Ethernet has its own 50 MHz.
- 5 minutes of integer, float and memory work on both cores, every result compared: 0 errors. Drawing + USB files + Bluetooth scan +
  sound for 25 s: clean, 0 underruns. 380 and 400 MHz passed 40 s of the same work, so 360 has some margin.
- Off by itself after an error restart (panic, watchdog, brownout), or when the last start with it did not last 10 s (NVS "cpuboost",
  "cpub_try"). Before a restart the clocks go back to ESP-IDF's. `papp_dev.py info` shows `cpu_mhz`.

## Neo Geo (app 0.2.3)

Apps have ~11 MB of PSRAM here (P4 boards: over 20). Below 16 MB free the app plans smaller: sprite cache 4 MB at most, samples
256 KB, 68K block pool from 512 KB. Data file, saves and caches sit beside the games, so a USB drive alone works.
Of 32 games tried, 22 run. Ten are too big and say so: mslug3, mslug4, mslug5, kof97pls, kof98, kof2002, samsho4, shocktro,
s1945p, preisle2 (program ROM of 4 MB and more). The first start of a game writes its cache files (~18 s for a 2 MB one).

## Pins (schematic V1.0)

In `boards/guition_s31_7/board/board_pins.h`. Not used yet: touch reset 60, battery voltage 57, BOOT 61.
Ethernet RMII: 8 TXD0, 9 TXD1, 10 MDIO, 12 TXEN, 13 CLK, 15 RXDV, 17 reset, 18 RXD1, 19 RXD0, 53 MDC. GPIO 55 is tied to the codec's
data input (GPIO 56) by a 0 ohm resistor: never drive it. The factory firmware goes back with
`esptool --port COM13 write-flash 0x0 <16 MB backup>`.
