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

## State (2026-12-22)

| Part | State |
|---|---|
| Display, 2 frame buffers, PPA | works, 50 Hz |
| Touch (GT911, polled) | works |
| Apps (loading, threads, FAST memory) | smoke tests and `ppa_test` pass (`irq_test` has no free pins here); executable memory for JITs (gba) not tried |
| Wi-Fi (in the chip), NTP, Store catalogue | works |
| USB host: drives | works (high speed); gamepads, keyboards and hubs not tried |
| Clock chip (RX8025T) | set and read back; not tried over a power cut |
| Audio (ES8389) | initialises and plays; not listened to |
| SD card | pins checked with the schematic, not tried with a card |
| Microphone | not tried |
| Bluetooth, ESP-NOW, Ethernet, battery, app header pins, camera, HIDD, USB SD mode | not there yet; apps get "unsupported" |

## What differs from the P4

- No L2 cache: 64-byte lines (`LX_CACHE_LINE`), `cache_autoload` unsupported.
- PSRAM is executable at its own address (`LX_PSRAM_EXEC`). A second executable mapping, as on the P4, ends in a fatal
  "MSPI PSRAM error".
- SIMD exists on core 1 only and isn't the P4's: `papp_chip_rev()` returns -1, so apps take their C code.
- The Wi-Fi and Bluetooth radio is in the chip: no esp_hosted, `lx_native_radio.c` answers for the C6 calls.
- IDF 6: `json` and `usb` are managed components, mbedTLS 4 (PSA random numbers, private `sha256.h`: `lx_sha256.h`). The
  stock USB host claims whole interfaces only (`claim_endpoint` in lx_svc_usbh.c falls back to that).

## Display and PSRAM bandwidth

The RGB panel is scanned out of PSRAM all the time. When the PPA and the CPU use the PSRAM too, the scan-out can run dry:
the driver logs `lcd.rgb: LCD underrun` from its interrupt, on the UART and into the USB link, where it breaks DevLink
replies (a failing `papp_dev.py shot` is the symptom). Underruns in 5 s with an app drawing / plus constant screen reads:

| Setting | Physics Playground |
|---|---|
| 51.2 MHz (60 Hz), PPA bursts 128 bytes | about 1000 / not measured |
| 51.2 MHz, PPA bursts 32 | 9 / 600 |
| 43 MHz (50 Hz), PPA bursts 32 (in use) | 0 / 0 |

Sprite Demo, the heaviest one, still has 0-8 / 29-83 at 43 MHz. DMA burst 128 instead of 64 helped little, the
interconnect's QoS priority not at all, and the PSRAM controller's read priority bit (IDF allows it from chip v3.0) hung
the board.

## Pins (schematic V1.0)

In `boards/guition_s31_7/board/board_pins.h`. Not used yet: touch reset 60, battery voltage 57, BOOT 61, Ethernet RMII
8 TXD0, 9 TXD1, 10 MDIO, 12 TXEN, 13 CLK, 15 RXDV, 17 reset, 18 RXD1, 19 RXD0, 53 MDC. GPIO 55 is tied to the codec's
data input (GPIO 56) by a 0 ohm resistor: never drive it. The factory firmware goes back with
`esptool --port COM13 write-flash 0x0 <16 MB backup>`.
