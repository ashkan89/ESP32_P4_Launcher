/* Guition JC1060F570C_I_W_Y (ESP32-S31, 7" 1024x600 RGB panel, GT911, ES8389 + NS4150) pin map. */
#pragma once

#define BOARD_LCD_H_RES     1024
#define BOARD_LCD_V_RES     600
#define BOARD_LCD_BL_GPIO   52      /* PWM, MP3202 enable */
#define BOARD_LCD_PCLK      40
#define BOARD_LCD_DE        43
#define BOARD_LCD_HSYNC     44
#define BOARD_LCD_VSYNC     45
#define BOARD_LCD_DATA      { 36, 37, 38, 39, 46,   7, 35, 48, 49, 50, 51,   4, 5, 0, 1, 6 }   /* B0-4, G0-5, R0-4 */
/* As Guition's demos: 34 MHz = 40 Hz with the blanking in board_display.c */
#define BOARD_LCD_PCLK_HZ   34000000

#define BOARD_I2C_PORT      0       /* GT911, RX8025T, ES8389 */
#define BOARD_I2C_SDA       2
#define BOARD_I2C_SCL       3

#define BOARD_I2S_BCLK      54      /* no MCLK line: the codec clocks itself from BCLK */
#define BOARD_I2S_WS        47
#define BOARD_I2S_DOUT      56
#define BOARD_I2S_DIN       16
/* GPIO 55 is wired to the codec's data input too (R1, 0 ohm): never drive it */
#define BOARD_AUDIO_PA      42      /* NS4150 enable, high = on */
#define BOARD_AUDIO_RATE    48000
#define BOARD_MIC_GAIN_DB   30

/* Not used yet (schematic V1.0): touch reset 60, battery voltage 57, BOOT 61 */

/* IP101 on RMII, 50 MHz clock from the PHY; pins as in Guition's demo configuration */
#define BOARD_ETH_MDC       53
#define BOARD_ETH_MDIO      10
#define BOARD_ETH_RESET     17
#define BOARD_ETH_CLOCK     13
#define BOARD_ETH_TX_EN     12
#define BOARD_ETH_TXD0      8
#define BOARD_ETH_TXD1      9
#define BOARD_ETH_CRS_DV    15
#define BOARD_ETH_RXD0      19
#define BOARD_ETH_RXD1      18
#define BOARD_ETH_PHY_ADDR  -1      /* found at start-up */

/* SDMMC slot 0 on its own (IOMUX) pins; the card's supply is always on, no card-detect line */
#define BOARD_SD_CLK        24
#define BOARD_SD_CMD        25
#define BOARD_SD_D0         20
#define BOARD_SD_D1         21
#define BOARD_SD_D2         22
#define BOARD_SD_D3         23
