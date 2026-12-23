/*
 * Settings "360 MHz": the CPU above ESP-IDF's 320 MHz, switched while running. Measurements: docs/PORT_ESP32_S31.md.
 *
 * CPU clock = CPLL = 40 MHz * fb_div / ref_div. The flash runs from the CPLL too (320 / 4), so it moves to the BBPLL
 * (480 / 6 = the same 80 MHz) while the CPU is faster. The memory and system buses follow the CPU (180 / 120 MHz, ESP-IDF's
 * limits are 160 / 106.7): the memory bus divider only goes to 2. PSRAM (MPLL) and voltage stay as they are.
 */
#include "bsp.h"
#include "freertos/FreeRTOS.h"
#include "esp_attr.h"
#include "esp_cpu.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "esp_system.h"
#include "esp_private/esp_clk_tree_common.h"
#include "esp_private/regi2c_ctrl.h"
#include "esp_private/periph_ctrl.h"
#include "hal/clk_tree_ll.h"
#include "soc/hp_sys_clkrst_struct.h"
#include "soc/lp_clkrst_struct.h"

#define BOOST_FB    9           /* 40 MHz * 9 */
#define STOCK_FB    8
#define FLASH_BBPLL 1           /* reg_flash_clk_src_sel */
#define FLASH_CPLL  2

static const char *TAG = "board";
static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;
static bool s_on;

static inline __attribute__((always_inline)) bool cpll_set(int fb)
{
    HAL_FORCE_MODIFY_U32_REG_FIELD(LP_CLKRST.cpll_div, cpll_fb_div, fb);
    LP_CLKRST.cpll_div.cpll_ref_div = 1;
    clk_ll_cpll_calibration_start();
    int n = 0;
    while (!clk_ll_cpll_calibration_is_done() && n < 400000) n++;
    esp_rom_delay_us(20);
    clk_ll_cpll_calibration_stop();
    return n < 400000;
}

/* In IRAM with the other core stalled: nobody reads the flash while its clock or the CPU's changes */
static IRAM_ATTR __attribute__((noinline)) bool cpu_switch(int fb)
{
    const int other = !esp_cpu_get_core_id();
    portENTER_CRITICAL(&s_lock);
    esp_cpu_stall(other);
    esp_rom_delay_us(10);                       /* a cache line on its way in is finished */
    HAL_FORCE_MODIFY_U32_REG_FIELD(HP_SYS_CLKRST.flash_ctrl0, reg_flash_core_clk_div_num, 6 - 1);
    HP_SYS_CLKRST.flash_ctrl0.reg_flash_clk_src_sel = FLASH_BBPLL;
    __asm__ volatile("fence");
    esp_rom_delay_us(5);
    /* the crystal drives the CPU while the PLL changes */
    clk_ll_cpu_set_divider(1, 0, 0);
    clk_ll_mem_set_divider(1);
    clk_ll_sys_set_divider(1);
    clk_ll_apb_set_divider(1);
    clk_ll_cpu_set_src(SOC_CPU_CLK_SRC_XTAL);
    clk_ll_bus_update();
    esp_rom_set_cpu_ticks_per_us(40);
    const bool ok = cpll_set(fb);
    if (!ok) {
        fb = STOCK_FB;
        cpll_set(fb);
    }
    if (fb == STOCK_FB) {                       /* the flash back where ESP-IDF has it: the slower step first */
        HP_SYS_CLKRST.flash_ctrl0.reg_flash_clk_src_sel = FLASH_CPLL;
        HAL_FORCE_MODIFY_U32_REG_FIELD(HP_SYS_CLKRST.flash_ctrl0, reg_flash_core_clk_div_num, 4 - 1);
        __asm__ volatile("fence");
        esp_rom_delay_us(5);
    }
    clk_ll_cpu_set_divider(1, 0, 0);
    clk_ll_mem_set_divider(2);
    clk_ll_sys_set_divider(3);
    clk_ll_apb_set_divider(2);
    clk_ll_cpu_set_src(SOC_CPU_CLK_SRC_CPLL);
    clk_ll_bus_update();
    esp_rom_set_cpu_ticks_per_us(40 * fb);
    esp_cpu_unstall(other);
    portEXIT_CRITICAL(&s_lock);
    return ok;
}

int bsp_cpu_boost_mhz(void) { return 40 * BOOST_FB; }

/* The next start (ROM, bootloader) finds the clocks as ESP-IDF leaves them */
static void before_restart(void) { bsp_cpu_boost(false); }

esp_err_t bsp_cpu_boost(bool on)
{
    if (on == s_on) return ESP_OK;
    static bool prepared;
    if (!prepared) {
        esp_err_t err = esp_clk_tree_enable_src(SOC_MOD_CLK_BBPLL, true);       /* kept: the flash may need it */
        if (err == ESP_OK) err = esp_register_shutdown_handler(before_restart);
        if (err != ESP_OK) return err;
        prepared = true;
    }
    ANALOG_CLOCK_ENABLE();
    const bool ok = cpu_switch(on ? BOOST_FB : STOCK_FB);
    ANALOG_CLOCK_DISABLE();
    s_on = on && ok;
    ESP_LOGI(TAG, "CPU at %d MHz%s", (int)esp_rom_get_cpu_ticks_per_us(), ok ? "" : ": the PLL did not lock");
    return ok ? ESP_OK : ESP_FAIL;
}
