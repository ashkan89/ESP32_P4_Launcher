#pragma once
#include <stdbool.h>
#include <stddef.h>

/* Where the launcher keeps its own files (screenshots, updates, crash reports, recent files): "/sd", or without
 * an SD card the first mounted USB drive ("/usb".."/usb3"). False: neither. out: 8 bytes are enough. */
bool lx_volume(char *out, size_t size);

/* Where the launcher's settings file ("bt_pads.txt", or a folder such as "pads") is: /sd/config, or without
 * an SD card /config on a USB drive: the one that has it, with write else the first drive (folder made).
 * False: nowhere. USB drives mount after start-up: what is read at boot looks again when
 * lx_usbdisk_generation() changes. out: LX_CFG_PATH bytes are enough. */
#define LX_CFG_PATH 48
bool lx_cfg_path(const char *file, bool write, char *out, size_t size);
