cmake_minimum_required(VERSION 3.20)

# Pull in SDK (must be before project)
include(pico_sdk_import.cmake)

# Setup project
project(zip96 C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 23)

# Initialize the SDK
pico_sdk_init()

# Check that TinyUSB was setup correctly
#if (NOT TARGET tinyusb_device)
#    message(FATAL_ERROR "TinyUSB submodule not initialized")
#endif()

# Grab the TinyUSB folder
#set(TINYUSB_ROOT "${PICO_SDK_PATH}/lib/tinyusb")
#get_filename_component(TINYUSB_ROOT "${TINYUSB_ROOT}" REALPATH)

add_compile_options(
    -Wall -Wextra
    # Too many warnings in the SDK
    #-pedantic
    # Lots of these in the SDK too
    -Wno-unused-parameter
    # Errors are good
    -Werror
    # Debug info doesn't affect the uf2 files, but bloaty gives better info
    -g
)

add_executable(game
    # TODO: separate lib
    board.cxx
    display.cxx
    input.cxx
    main.cxx
    sound.cxx
    vibrate.cxx

    # Game bit
    game.cxx
)

# Generate the PIO program
pico_generate_pio_header(
    game
    ${CMAKE_CURRENT_LIST_DIR}/ws2812.pio
    OUTPUT_DIR ${CMAKE_CURRENT_BINARY_DIR}/generated
)

# Pull in our pico_stdlib which aggregates commonly used features
target_link_libraries(game
    hardware_adc
    hardware_pio
    hardware_pwm
    hardware_watchdog
    pico_stdlib
)
if (PICO_CYW43_SUPPORTED)
    target_link_libraries(game pico_cyw43_arch_none)
endif()

# enable usb output, disable uart output
pico_enable_stdio_usb(game 1)
pico_enable_stdio_uart(game 0)

# create map/bin/hex/uf2 file etc.
pico_add_extra_outputs(game)

