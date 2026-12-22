/* The ESP32-S31's answers for lx_usbd.h: its USB controller is the host port, and the USB serial/JTAG port can't be
 * another device, so apps get no USB HID device (HIDD) and there is no USB SD card mode. */
#include "lx_usbd.h"

static int  hidd_start(const papp_hidd_cfg_t *cfg) { return PAPP_E_UNSUPPORTED; }
static void hidd_stop(void) { }
static int  hidd_report(uint8_t id, const void *data, uint8_t len, uint16_t wait_ms) { return PAPP_E_UNSUPPORTED; }
static uint8_t hidd_leds(void) { return 0; }
static int  hidd_state(void) { return 0; }

const papp_if_hidd_t lx_if_hidd = {
    .hdr = { PAPP_IF_HIDD, PAPP_IF_HIDD_VER, sizeof(papp_if_hidd_t) },
    .start = hidd_start,
    .stop = hidd_stop,
    .report = hidd_report,
    .leds = hidd_leds,
    .state = hidd_state,
};

void lx_usbd_end_run(void) { }

esp_err_t lx_usbd_msc_start(sdmmc_card_t *card) { return ESP_ERR_NOT_SUPPORTED; }
void lx_usbd_msc_poll(void) { }
void lx_usbd_msc_stop(void) { }
bool lx_usbd_msc_connected(void) { return false; }
bool lx_usbd_msc_ejected(void) { return false; }
bool lx_usbd_msc_activity(uint32_t *generation, bool *failed) { *generation = 0; *failed = false; return false; }
