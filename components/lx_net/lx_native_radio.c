/*
 * Chips with their own radio (ESP32-S31): the C6 calls of lx_c6.h / lx_espnow.h / lx_net_hosted_start answer
 * "nothing there". Wi-Fi goes straight to esp_wifi (lx_net.c). ESP-NOW for apps (ESPN) is not ported yet: it
 * would call esp_now here instead of the C6's extension.
 */
#include "lx_c6.h"
#include "lx_espnow.h"
#include "lx_net.h"

#include <stdio.h>
#include "esp_log.h"

const char *lx_c6_version(void)        { return ""; }
const char *lx_c6_host_version(void)   { return "-"; }
const char *lx_c6_fw_version(void)     { return ""; }
bool lx_c6_update_supported(void)      { return false; }
int lx_c6_update_percent(void)         { return -1; }
const char *lx_c6_update_error(void)   { return ""; }
void lx_c6_query(void)                 { }
void lx_c6_update(const char *path)    { }

bool lx_c6_check_image(const char *path, char *version, size_t vlen, char *why, size_t wlen)
{
    if (vlen) version[0] = 0;
    snprintf(why, wlen, "this board has no separate Wi-Fi chip");
    return false;
}

esp_err_t lx_espnow_probe(uint8_t hello[12])            { return ESP_ERR_NOT_SUPPORTED; }
int       lx_espnow_ext_version(void)                   { return 0; }
void      lx_espnow_set_event_cb(lx_espnow_event_cb_t cb) { }
esp_err_t lx_espnow_send(uint16_t id, const uint8_t mac[6], const void *data, size_t len) { return ESP_ERR_NOT_SUPPORTED; }
esp_err_t lx_espnow_cmd(uint8_t cmd, const void *args, size_t n, uint8_t *reply, size_t *rlen, uint32_t timeout_ms)
{
    return ESP_ERR_NOT_SUPPORTED;
}

/* No C6 to start. The radio's own driver logs its rate tables at every start (hundreds of lines): errors only. */
void lx_net_hosted_start(void) { esp_log_level_set("wifi", ESP_LOG_ERROR); }
