set(LX_BOARD_SRC_DIR "${CMAKE_CURRENT_LIST_DIR}")
idf_component_register(
    SRCS "${LX_BOARD_SRC_DIR}/board.c" "${LX_BOARD_SRC_DIR}/board_display.c" "${LX_BOARD_SRC_DIR}/board_touch.c" "${LX_BOARD_SRC_DIR}/board_audio.c" "${LX_BOARD_SRC_DIR}/board_rtc.c" "${LX_BOARD_SRC_DIR}/board_clock.c" "${LX_BOARD_SRC_DIR}/board_ethernet.c"
    INCLUDE_DIRS "${LX_BOARD_SRC_DIR}"
    REQUIRES bsp fatfs vfs sdmmc esp_driver_sdmmc esp_driver_gpio esp_driver_ledc esp_lcd esp_hw_support esp_mm esp_driver_i2c esp_driver_i2s eth_ip101 esp_hal_clock esp_hal_regi2c
    WHOLE_ARCHIVE       # implements the bsp.h contract: link every file, callers sit in any component
)
target_sources(${COMPONENT_LIB} PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../../../components/bsp/board/bsp_board_table.c")
target_compile_options(${COMPONENT_LIB} PRIVATE -include bsp_board_rename.h)
target_compile_definitions(${COMPONENT_LIB} PRIVATE BSP_BOARD_PREFIX=s7_)
# The RGB panel driver counts underruns instead of printing them from its interrupt (board_display.c)
idf_component_get_property(lcd_lib esp_lcd COMPONENT_LIB)
idf_component_get_property(lcd_dir esp_lcd COMPONENT_DIR)
if(NOT EXISTS "${lcd_dir}/rgb/esp_lcd_panel_rgb.c")
    message(FATAL_ERROR "guition_s31_7: esp_lcd has no rgb/esp_lcd_panel_rgb.c in this ESP-IDF")
endif()
set_source_files_properties("${lcd_dir}/rgb/esp_lcd_panel_rgb.c" TARGET_DIRECTORY ${lcd_lib}
    PROPERTIES COMPILE_OPTIONS "-include;${CMAKE_CURRENT_LIST_DIR}/rgb_underrun.h")
