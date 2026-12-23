#include "lx_cfg.h"
#include "bsp.h"
#include <stdio.h>
#include <sys/stat.h>

bool lx_cfg_path(const char *file, bool write, char *out, size_t size)
{
    static const char *const k_usb[] = { "/usb", "/usb1", "/usb2", "/usb3" };
    struct stat st;
    if (bsp_sdcard_mounted()) {
        if (write) mkdir("/sd/config", 0775);
        snprintf(out, size, "/sd/config/%s", file);
        return true;
    }
    for (int pass = 0; pass <= (int)write; pass++) {        /* where it is already, then any drive */
        for (size_t i = 0; i < sizeof(k_usb) / sizeof(k_usb[0]); i++) {
            snprintf(out, size, "%s/config", k_usb[i]);
            if (pass) {
                mkdir(out, 0775);
                if (stat(out, &st) != 0) continue;
            }
            snprintf(out, size, "%s/config/%s", k_usb[i], file);
            if (pass || stat(out, &st) == 0) return true;
        }
    }
    out[0] = 0;
    return false;
}
