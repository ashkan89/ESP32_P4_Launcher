# The launcher for ESP32-S31 boards: the sources of launcher/ and components/, built with ESP-IDF 6.1.1.
# A project of its own because managed_components/ and dependencies.lock belong to a project folder, and the
# P4 images stay on ESP-IDF 5.5.6 with other component versions. docs/PORT_ESP32_S31.md
#   idf.py -DLX_BOARD=<board_id> build      (default: guition_s31_7)
cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED LX_BOARD)
    set(LX_BOARD "guition_s31_7")
endif()
get_filename_component(LX_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
if(NOT EXISTS "${LX_ROOT}/boards/${LX_BOARD}/board/CMakeLists.txt")
    message(FATAL_ERROR "Unknown board '${LX_BOARD}' (no boards/${LX_BOARD}/board)")
endif()

# Left out: components/usb (IDF 5.5's USB host stack; IDF 6 has it as a managed component, espressif/usb) and
# eth_ip101 (IDF 6 moved the IP101 driver out; the board's Ethernet is not ported yet)
set(EXTRA_COMPONENT_DIRS "${LX_ROOT}/launcher/main" "${LX_ROOT}/boards/${LX_BOARD}")
file(GLOB LX_COMPONENTS LIST_DIRECTORIES true "${LX_ROOT}/components/*")
foreach(d ${LX_COMPONENTS})
    if(EXISTS "${d}/CMakeLists.txt" AND NOT d MATCHES "/(usb|eth_ip101)$")
        list(APPEND EXTRA_COMPONENT_DIRS "${d}")
    endif()
endforeach()

# The common options, without the P4's target line
file(READ "${LX_ROOT}/launcher/sdkconfig.defaults" LX_COMMON)
string(REPLACE "CONFIG_IDF_TARGET=\"esp32p4\"" "" LX_COMMON "${LX_COMMON}")
string(REPLACE "\"partitions.csv\"" "\"../launcher/partitions.csv\"" LX_COMMON "${LX_COMMON}")
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/sdkconfig.common" CONTENT "${LX_COMMON}" @ONLY)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${LX_ROOT}/launcher/sdkconfig.defaults")
set(SDKCONFIG_DEFAULTS "${CMAKE_CURRENT_LIST_DIR}/sdkconfig.defaults;${CMAKE_BINARY_DIR}/sdkconfig.common;${LX_ROOT}/boards/${LX_BOARD}/sdkconfig.board")
set(SDKCONFIG "${CMAKE_CURRENT_LIST_DIR}/sdkconfig.${LX_BOARD}")
set(ENV{IDF_COMPONENT_CHECK_NEW_VERSION} 0)

set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${LX_ROOT}/components/lx_common/include/lx_common.h")
file(STRINGS "${LX_ROOT}/components/lx_common/include/lx_common.h" LX_VER_LINE REGEX "LX_LAUNCHER_VERSION")
string(REGEX MATCH "\"([^\"]+)\"" _ "${LX_VER_LINE}")
set(PROJECT_VER "${CMAKE_MATCH_1}")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
if(IDF_VERSION_MAJOR LESS 6)
    message(FATAL_ERROR "The ESP32-S31 launcher needs ESP-IDF 6.1.1 (this is ${IDF_VERSION_MAJOR}.${IDF_VERSION_MINOR})")
endif()
project(launcher_${LX_BOARD})
