/*
 * Settings "440 MHz" (rev v3.x chips only: built by guition_p4_7_v3): the CPU above ESP-IDF's 400 MHz, switched while
 * running. Measurements: docs/BENCHMARK_V1_V3.md.
 *
 * CPU clock = CPLL = 40 MHz * div. Flash (SPLL), PSRAM (MPLL) and the peripherals don't use the CPLL. The memory / system
 * and APB buses follow the CPU: 220 / 110 MHz, ESP-IDF's limits are 200 / 100. The core voltage stays under the chip's
 * own control (CONFIG_ESP_ENABLE_PVT).
 */
#include "bsp.h"
#include "freertos/FreeRTOS.h"
#include "esp_attr.h"
#include "esp_cpu.h"
#include "esp_log.h"
#include "esp_rom_regi2c.h"
#include "esp_rom_sys.h"
#include "esp_system.h"
#include "esp_private/regi2c_ctrl.h"
#include "hal/clk_tree_ll.h"
#include "hal/regi2c_ctrl_ll.h"

#define BOOST_DIV   11          /* 40 MHz * 11 */
#define STOCK_DIV   10

static const char *TAG = "board";
static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;
static bool s_on;

/* The steps of ESP-IDF's rtc_clk_cpll_configure() / clk_ll_cpll_set_config(), which know 360 and 400 MHz only */
static inline __attribute__((always_inline)) bool cpll_set(int div)
{
    regi2c_ctrl_ll_cpll_calibration_start();
    esp_rom_regi2c_write(I2C_CPLL, I2C_CPLL_HOSTID, I2C_CPLL_OC_REF_DIV, 5 << I2C_CPLL_OC_DCHGP_LSB);
    esp_rom_regi2c_write(I2C_CPLL, I2C_CPLL_HOSTID, I2C_CPLL_OC_DIV_7_0, div);
    esp_rom_regi2c_write(I2C_CPLL, I2C_CPLL_HOSTID, I2C_CPLL_OC_DCUR,
                         (1 << I2C_CPLL_OC_DLREF_SEL_LSB) | (3 << I2C_CPLL_OC_DHREF_SEL_LSB) | 3);
    int n = 0;
    while (!regi2c_ctrl_ll_cpll_calibration_is_done() && n < 400000) n++;
    esp_rom_delay_us(20);
    regi2c_ctrl_ll_cpll_calibration_stop();
    return n < 400000;
}

static IRAM_ATTR __attribute__((noinline)) bool cpu_switch(int div)
{
    const int other = !esp_cpu_get_core_id();
    REGI2C_ENTER_CRITICAL();                    /* before the stall: the other core must not be holding it */
    portENTER_CRITICAL(&s_lock);
    esp_cpu_stall(other);
    esp_rom_delay_us(10);
    /* the crystal drives the CPU while the PLL changes */
    clk_ll_cpu_set_src(SOC_CPU_CLK_SRC_XTAL);
    clk_ll_cpu_set_divider(1, 0, 0);
    clk_ll_mem_set_divider(1);
    clk_ll_sys_set_divider(1);
    clk_ll_apb_set_divider(1);
    clk_ll_bus_update();
    esp_rom_set_cpu_ticks_per_us(40);
    const bool ok = cpll_set(div);
    if (!ok) {
        div = STOCK_DIV;
        cpll_set(div);
    }
    /* the slower buses first, as ESP-IDF does */
    clk_ll_apb_set_divider(2);
    clk_ll_bus_update();
    clk_ll_sys_set_divider(1);
    clk_ll_bus_update();
    clk_ll_mem_set_divider(2);
    clk_ll_bus_update();
    clk_ll_cpu_set_divider(1, 0, 0);
    clk_ll_bus_update();
    clk_ll_cpu_set_src(SOC_CPU_CLK_SRC_CPLL);
    esp_rom_set_cpu_ticks_per_us(40 * div);
    esp_cpu_unstall(other);
    portEXIT_CRITICAL(&s_lock);
    REGI2C_EXIT_CRITICAL();
    return ok;
}

int bsp_cpu_boost_mhz(void) { return 40 * BOOST_DIV; }

/* The next start (ROM, bootloader) finds the clocks as ESP-IDF leaves them */
static void before_restart(void) { bsp_cpu_boost(false); }

esp_err_t bsp_cpu_boost(bool on)
{
    if (on == s_on) return ESP_OK;
    static bool prepared;
    if (!prepared) {
        esp_err_t err = esp_register_shutdown_handler(before_restart);
        if (err != ESP_OK) return err;
        prepared = true;
    }
    ANALOG_CLOCK_ENABLE();
    const bool ok = cpu_switch(on ? BOOST_DIV : STOCK_DIV);
    ANALOG_CLOCK_DISABLE();
    s_on = on && ok;
    ESP_LOGI(TAG, "CPU at %d MHz%s", (int)esp_rom_get_cpu_ticks_per_us(), ok ? "" : ": the PLL did not lock");
    return ok ? ESP_OK : ESP_FAIL;
}
