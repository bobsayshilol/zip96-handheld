# Make the game
add_executable(game
    battery.cxx
    font.cxx
    main.cxx
    menu.cxx
    scenes.cxx
    sequencer.cxx
    splash.cxx
    test_motor.cxx
    test_sensors.cxx
)

target_link_libraries(game
    hw
)

# enable usb output, disable uart output
pico_enable_stdio_usb(game 1)
pico_enable_stdio_uart(game 0)

# create map/bin/hex/uf2 file etc.
pico_add_extra_outputs(game)

