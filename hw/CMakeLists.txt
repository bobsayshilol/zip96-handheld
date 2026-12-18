# Make the library
add_library(hw
    board.cxx
    display.cxx
    input.cxx
    sound.cxx
    vibrate.cxx
)

# Give access to our public includes.
target_include_directories(hw
    PUBLIC include
    PUBLIC ${CMAKE_CURRENT_LIST_DIR}/lwipopts # for lwipopts.h
)

# Generate the PIO program
pico_generate_pio_header(
    hw
    ${CMAKE_CURRENT_LIST_DIR}/ws2812.pio
    OUTPUT_DIR ${CMAKE_CURRENT_BINARY_DIR}/generated
)

# Pull in our pico_stdlib which aggregates commonly used features
target_link_libraries(hw
    PUBLIC
        utils
        hardware_adc
        hardware_pio
        hardware_pwm
        hardware_watchdog
        pico_stdlib
)
if (PICO_CYW43_SUPPORTED)
    target_sources(hw PRIVATE wifi.cxx)
    target_link_libraries(hw PUBLIC pico_cyw43_arch_lwip_poll pico_lwip_http)
endif()

# enable usb output, disable uart output
pico_enable_stdio_usb(hw 1)
pico_enable_stdio_uart(hw 0)

