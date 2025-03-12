# Generated Cmake Pico project file

cmake_minimum_required(VERSION 3.13)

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
set(sdkVersion 2.0.0)
set(toolchainVersion 13_2_Rel1)
set(picotoolVersion 2.0.0)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD pico CACHE STRING "Board type")
set(PICO_EXTRAS_PATH ${CMAKE_CURRENT_LIST_DIR}/pico-extras)

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

# We also need PICO EXTRAS
include(${PICO_EXTRAS_PATH}/external/pico_extras_import.cmake)

project(rp_pico_audio_recorder C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

add_subdirectory(./no-OS-FatFS-SD-SDIO-SPI-RPi-Pico/src build)

# Add executable. Default name is the project name, version 0.1

add_executable(rp_pico_audio_recorder rp_pico_audio_recorder.c hw_config.c set_rtc.c)

# Declare that we have a PIO program, hello.pio, which we want to be built into a C header
# for use with our program
pico_generate_pio_header(rp_pico_audio_recorder ${CMAKE_CURRENT_LIST_DIR}/i2s_microphone.pio)

pico_set_program_name(rp_pico_audio_recorder "rp_pico_audio_recorder")
pico_set_program_version(rp_pico_audio_recorder "0.1")

# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(rp_pico_audio_recorder 1)
pico_enable_stdio_usb(rp_pico_audio_recorder 1)

# Add the standard library to the build
target_link_libraries(rp_pico_audio_recorder
        hardware_pio
        hardware_dma
        hardware_rtc
        hardware_i2c
        hardware_adc
        hardware_sleep
        hardware_irq
        no-OS-FatFS-SD-SDIO-SPI-RPi-Pico
        pico_stdlib)

# Add the standard include files to the build
target_include_directories(rp_pico_audio_recorder PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
)

pico_add_extra_outputs(rp_pico_audio_recorder)

