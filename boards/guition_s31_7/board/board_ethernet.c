/* Guition S31 7": bsp_ethernet_* = the on-board IP101 (components/eth_ip101) */
#include "board_pins.h"
#include "eth_ip101.h"

esp_err_t bsp_ethernet_init(void)
{
    static const eth_ip101_pins_t pins = {
        .mdc = BOARD_ETH_MDC, .mdio = BOARD_ETH_MDIO, .reset = BOARD_ETH_RESET,
        .clock = BOARD_ETH_CLOCK, .phy_addr = BOARD_ETH_PHY_ADDR,
        .tx_en = BOARD_ETH_TX_EN, .txd0 = BOARD_ETH_TXD0, .txd1 = BOARD_ETH_TXD1,
        .crs_dv = BOARD_ETH_CRS_DV, .rxd0 = BOARD_ETH_RXD0, .rxd1 = BOARD_ETH_RXD1,
    };
    return eth_ip101_start(&pins);
}

bool bsp_ethernet_info(bsp_ethernet_info_t *out) { return eth_ip101_info(out); }
