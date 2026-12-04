# Generated Cmake Pico project file

cmake_minimum_required(VERSION 3.24)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Initialise pico_sdk from installed location
# (note this can come from environment, CMake cache etc)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.2.0)
set(toolchainVersion 14_2_Rel1)
set(picotoolVersion 2.2.0-a4)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD pico2_w CACHE STRING "Board type")

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

set(FREERTOS_KERNEL_PATH ${CMAKE_CURRENT_LIST_DIR}/external/FreeRTOS-Kernel)
set(FREERTOS_CONFIG_FILE_DIRECTORY ${CMAKE_CURRENT_LIST_DIR}/src)
project(mimic_z_pico C CXX ASM)
include(${CMAKE_CURRENT_LIST_DIR}/cmake/version.cmake)
mimic_z_pico_get_version(${CMAKE_CURRENT_SOURCE_DIR} MIMIC_Z_PICO_VERSION)
if(PICO_BOARD STREQUAL "pico_w")
    set(MIMIC_Z_PICO_FREERTOS_PORT RP2040)
    set(MIMIC_Z_PICO_OUTPUT_NAME mimic_z_pico_w-${MIMIC_Z_PICO_VERSION})
elseif(PICO_BOARD STREQUAL "pico2_w")
    set(MIMIC_Z_PICO_FREERTOS_PORT RP2350_ARM_NTZ)
    set(MIMIC_Z_PICO_OUTPUT_NAME mimic_z_pico2_w-${MIMIC_Z_PICO_VERSION})
else()
    message(FATAL_ERROR "MimicZ-Pico supports Pico W and Pico 2 W")
endif()
include(${FREERTOS_KERNEL_PATH}/portable/ThirdParty/GCC/${MIMIC_Z_PICO_FREERTOS_PORT}/FreeRTOS_Kernel_import.cmake)

pico_sdk_init()

add_executable(mimic_z_pico src/main.c src/usb_msc.c src/usb_descriptors.c
    src/mimic_bridge.c src/config_file.c src/config_store.c src/storage.c src/volume.c)
set_target_properties(mimic_z_pico PROPERTIES OUTPUT_NAME ${MIMIC_Z_PICO_OUTPUT_NAME})
file(CONFIGURE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/mimic_z_pico_version.h
    CONTENT "#define GIT_REPO_VERSION \"@MIMIC_Z_PICO_VERSION@\"\n" @ONLY)
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/mimic_z_pico_version.txt
    "${MIMIC_Z_PICO_VERSION}\n")
target_compile_definitions(mimic_z_pico PRIVATE MIMIC_Z_PICO_BOARD=\"${PICO_BOARD}\")
option(ML_BLE_TRACE "Log BLE MIDI diagnostics to UART" OFF)
target_compile_definitions(mimic_z_pico PRIVATE ML_BLE_TRACE=$<BOOL:${ML_BLE_TRACE}>)
target_compile_definitions(mimic_z_pico PRIVATE PICO_HEAP_SIZE=0x17800)
pico_btstack_make_gatt_header(mimic_z_pico PRIVATE ${CMAKE_CURRENT_LIST_DIR}/src/mimicx_ble_midi.gatt)
target_compile_definitions(mimic_z_pico PRIVATE ENABLE_BLE=1 CYW43_LWIP=0)
target_sources(mimic_z_pico PRIVATE
    ${PICO_BTSTACK_PATH}/src/ble/att_db.c
    ${PICO_BTSTACK_PATH}/src/ble/att_db_util.c
    ${PICO_BTSTACK_PATH}/src/ble/att_dispatch.c
    ${PICO_BTSTACK_PATH}/src/ble/att_server.c
    ${PICO_BTSTACK_PATH}/src/ble/le_device_db_memory.c
    ${PICO_BTSTACK_PATH}/src/ble/le_device_db_tlv.c
    ${PICO_BTSTACK_PATH}/src/ble/sm.c)

pico_set_program_name(mimic_z_pico "MimicZ-Pico")
pico_set_program_version(mimic_z_pico "${MIMIC_Z_PICO_VERSION}")

# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(mimic_z_pico 1)
pico_enable_stdio_usb(mimic_z_pico 0)

target_link_libraries(mimic_z_pico pico_stdlib hardware_flash pico_flash tinyusb_device pico_unique_id
    pico_cyw43_arch_sys_freertos pico_btstack_cyw43 FreeRTOS-Kernel FreeRTOS-Kernel-Heap3)

target_include_directories(mimic_z_pico PRIVATE ${CMAKE_CURRENT_BINARY_DIR} src)

pico_add_extra_outputs(mimic_z_pico)

# Keep the legacy settings slots and reserve a separate bank for BLE bonds.
if(PICO_BOARD STREQUAL "pico_w")
    set(flash_size 2097152)
else()
    set(flash_size 4194304)
endif()
math(EXPR MIMIC_Z_PICO_FLASH_LIMIT "${flash_size} - 4 * 4096")
target_compile_definitions(mimic_z_pico PRIVATE
    PICO_FLASH_BANK_STORAGE_OFFSET=${MIMIC_Z_PICO_FLASH_LIMIT})
add_custom_command(TARGET mimic_z_pico POST_BUILD
    COMMAND ${CMAKE_COMMAND} -DBIN=$<TARGET_FILE_DIR:mimic_z_pico>/${MIMIC_Z_PICO_OUTPUT_NAME}.bin
            -DLIMIT=${MIMIC_Z_PICO_FLASH_LIMIT}
            -P ${CMAKE_CURRENT_LIST_DIR}/cmake/check_flash_size.cmake
    VERBATIM)

