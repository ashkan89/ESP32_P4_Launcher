/*
 * 1024x600 RGB565 panel on the LCD_CAM peripheral, scanned out of two PSRAM frame buffers.
 * Handing esp_lcd one of its own buffers relinks the DMA to it at the end of the running frame.
 */
#include "board_internal.h"
#include "board_pins.h"

#include <string.h>
#include "esp_attr.h"
#include "esp_cache.h"
#include "esp_check.h"
#include "esp_log.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_rgb.h"
#include "driver/ledc.h"
#include "soc/spi_mem_s_struct.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

static const char *TAG = "display";

#define NUM_FBS 2

static esp_lcd_panel_handle_t s_panel;
static uint16_t *s_fbs[NUM_FBS];
static SemaphoreHandle_t s_vsync, s_flip;
static volatile int s_visible;
static volatile bool s_flip_pending;

static bool IRAM_ATTR on_vsync(esp_lcd_panel_handle_t p, const esp_lcd_rgb_panel_event_data_t *e, void *ctx)
{
    BaseType_t hp = pdFALSE;
    xSemaphoreGiveFromISR(s_vsync, &hp);
    return hp == pdTRUE;
}

/* The DMA has read the last pixel of a frame and moved on to the buffer linked next */
static bool IRAM_ATTR on_frame_done(esp_lcd_panel_handle_t p, const esp_lcd_rgb_panel_event_data_t *e, void *ctx)
{
    BaseType_t hp = pdFALSE;
    xSemaphoreGiveFromISR(s_flip, &hp);
    return hp == pdTRUE;
}

static void backlight_init(void)
{
    ledc_timer_config_t t = {
        .speed_mode = LEDC_LOW_SPEED_MODE, .duty_resolution = LEDC_TIMER_10_BIT, .timer_num = LEDC_TIMER_0,
        .freq_hz = 20000, .clk_cfg = LEDC_AUTO_CLK,
    };
    ledc_channel_config_t c = {
        .gpio_num = BOARD_LCD_BL_GPIO, .speed_mode = LEDC_LOW_SPEED_MODE, .channel = LEDC_CHANNEL_0,
        .timer_sel = LEDC_TIMER_0,
    };
    ledc_timer_config(&t);
    ledc_channel_config(&c);
}

esp_err_t bsp_display_init(void)
{
    if (s_panel) return ESP_OK;
    backlight_init();
    s_vsync = xSemaphoreCreateBinary();
    s_flip = xSemaphoreCreateBinary();
    if (!s_vsync || !s_flip) return ESP_ERR_NO_MEM;

    /* PSRAM controller: reads before writes. The scan-out reads all the time, and an app drawing (PPA, CPU
     * writes) held it up until its FIFO ran dry: "LCD underrun", the picture jumps. (IDF's own function,
     * psram_ctrlr_ll_set_axi_req_priority, is compiled in for later chips only; the bit works on v0.0.) */
    SPIMEM2.mem_cache_fctrl.mem_arb_req0_pri = 1;

    esp_lcd_rgb_panel_config_t cfg = {
        .clk_src = LCD_CLK_SRC_DEFAULT,
        .timings = {
            .pclk_hz = BOARD_LCD_PCLK_HZ, .h_res = BOARD_LCD_H_RES, .v_res = BOARD_LCD_V_RES,
            .hsync_pulse_width = 24, .hsync_back_porch = 160, .hsync_front_porch = 136,
            .vsync_pulse_width = 1, .vsync_back_porch = 23, .vsync_front_porch = 11,
            .flags = { .pclk_active_neg = 1 },
        },
        .data_width = 16,
        .in_color_format = LCD_COLOR_FMT_RGB565,
        .out_color_format = LCD_COLOR_FMT_RGB565,
        .num_fbs = NUM_FBS,
        .dma_burst_size = 64,
        .hsync_gpio_num = BOARD_LCD_HSYNC, .vsync_gpio_num = BOARD_LCD_VSYNC, .de_gpio_num = BOARD_LCD_DE,
        .pclk_gpio_num = BOARD_LCD_PCLK, .disp_gpio_num = -1,
        .data_gpio_nums = BOARD_LCD_DATA,
        .flags = { .fb_in_psram = 1 },
    };
    esp_lcd_panel_handle_t panel;
    ESP_RETURN_ON_ERROR(esp_lcd_new_rgb_panel(&cfg, &panel), TAG, "panel");
    esp_lcd_rgb_panel_event_callbacks_t cbs = { .on_vsync = on_vsync, .on_frame_buf_complete = on_frame_done };
    ESP_RETURN_ON_ERROR(esp_lcd_rgb_panel_register_event_callbacks(panel, &cbs, NULL), TAG, "callbacks");
    void *fb0 = NULL, *fb1 = NULL;
    ESP_RETURN_ON_ERROR(esp_lcd_rgb_panel_get_frame_buffer(panel, NUM_FBS, &fb0, &fb1), TAG, "fbs");
    s_fbs[0] = fb0;
    s_fbs[1] = fb1;
    /* Black in both before the backlight comes on (no white flash) */
    size_t bytes = BOARD_LCD_H_RES * BOARD_LCD_V_RES * 2;
    for (int i = 0; i < NUM_FBS; i++) {
        memset(s_fbs[i], 0, bytes);
        esp_cache_msync(s_fbs[i], bytes, ESP_CACHE_MSYNC_FLAG_DIR_C2M | ESP_CACHE_MSYNC_FLAG_UNALIGNED);
    }
    ESP_RETURN_ON_ERROR(esp_lcd_panel_reset(panel), TAG, "reset");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_init(panel), TAG, "init");
    s_panel = panel;
    bsp_display_show(0);
    bsp_display_backlight(100);
    board_set_cap(BSP_CAP_DISPLAY);
    ESP_LOGI(TAG, "RGB %dx%d up at %d kHz, fb0=%p fb1=%p", BOARD_LCD_H_RES, BOARD_LCD_V_RES,
             BOARD_LCD_PCLK_HZ / 1000, fb0, fb1);
    return ESP_OK;
}

/* esp_lcd's interrupt calls this instead of printing (rgb_underrun.h, CMakeLists.txt): its message from the
 * interrupt went into the USB link too and broke DevLink replies. papp_dev.py info: "lcd_underruns" */
static volatile int s_underruns;
void IRAM_ATTR lx_lcd_underrun(void) { s_underruns = s_underruns + 1; }
int bsp_display_underruns(void) { return s_underruns; }

int bsp_display_fb_count(void) { return s_panel ? NUM_FBS : 0; }

uint16_t *bsp_display_fb(int index)
{
    return (s_panel && index >= 0 && index < NUM_FBS) ? s_fbs[index] : NULL;
}

esp_err_t bsp_display_show(int index)
{
    if (!s_panel || index < 0 || index >= NUM_FBS) return ESP_ERR_INVALID_ARG;
    esp_err_t err = esp_lcd_panel_draw_bitmap(s_panel, 0, 0, BOARD_LCD_H_RES, BOARD_LCD_V_RES, s_fbs[index]);
    if (err == ESP_OK) {
        s_visible = index;
        xSemaphoreTake(s_flip, 0);
        s_flip_pending = true;
    }
    return err;
}

bool bsp_display_wait_flip(uint32_t timeout_ms)
{
    if (!s_flip_pending) return true;
    bool ok = xSemaphoreTake(s_flip, pdMS_TO_TICKS(timeout_ms)) == pdTRUE;
    if (ok) s_flip_pending = false;
    return ok;
}

int bsp_display_visible(void) { return s_visible; }

bool bsp_display_wait_vsync(uint32_t timeout_ms)
{
    if (!s_panel) return false;
    xSemaphoreTake(s_vsync, 0);     /* drop a stale edge */
    return xSemaphoreTake(s_vsync, pdMS_TO_TICKS(timeout_ms)) == pdTRUE;
}

void bsp_display_backlight(int percent)
{
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 1023 * percent / 100);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}
