/* Forced into esp_lcd's esp_lcd_panel_rgb.c, whose only ESP_EARLY_LOGE is "LCD underrun" in its interrupt */
#pragma once
#include "esp_log.h"
void lx_lcd_underrun(void);
#undef ESP_EARLY_LOGE
#define ESP_EARLY_LOGE(tag, ...) lx_lcd_underrun()
