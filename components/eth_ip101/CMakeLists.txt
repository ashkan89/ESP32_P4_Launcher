# IP101 RMII Ethernet for boards that have it (bsp_ethernet_init / bsp_ethernet_info)
idf_component_register(SRCS "eth_ip101.c" INCLUDE_DIRS "include" REQUIRES bsp esp_eth esp_netif esp_event)

# Received packets go to PSRAM: esp_eth's malloc() per packet lands in internal RAM (SPIRAM_MALLOC_ALWAYSINTERNAL), and a
# download with our large TCP window queued so many that 748 bytes were left (USB transfers and TLS failed)
idf_component_get_property(eth_lib esp_eth COMPONENT_LIB)
idf_component_get_property(eth_dir esp_eth COMPONENT_DIR)
set(eth_dma_src "${eth_dir}/src/mac/esp_eth_mac_esp_dma.c")
if(NOT EXISTS "${eth_dma_src}")
    message(FATAL_ERROR "eth_ip101: esp_eth has no src/mac/esp_eth_mac_esp_dma.c in this ESP-IDF")
endif()
set_source_files_properties("${eth_dma_src}" TARGET_DIRECTORY ${eth_lib} PROPERTIES COMPILE_DEFINITIONS "malloc=lx_eth_rx_malloc")
