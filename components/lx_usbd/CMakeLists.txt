if(IDF_TARGET STREQUAL "esp32s31")
    # The S31's USB controller is the host port; the serial/JTAG port can't be anything else: no HIDD, no USB SD mode
    idf_component_register(SRCS "lx_usbd_none.c" INCLUDE_DIRS "include" REQUIRES papp_abi sdmmc)
    return()
endif()
idf_component_register(SRCS "lx_usbd.c" "lx_msc.c"
                       INCLUDE_DIRS "include"
                       PRIV_INCLUDE_DIRS "tusb"
                       REQUIRES papp_abi sdmmc
                       PRIV_REQUIRES espressif__tinyusb usb esp_hw_support esp_system esp_timer hal soc lx_common lx_devlink fatfs)
# TinyUSB finds its configuration (tusb/tusb_config.h) on its own include path.
idf_component_get_property(tusb_lib espressif__tinyusb COMPONENT_LIB)
target_include_directories(${tusb_lib} PUBLIC "${CMAKE_CURRENT_LIST_DIR}/tusb")
