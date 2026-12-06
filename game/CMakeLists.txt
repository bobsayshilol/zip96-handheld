# Make the game
add_executable(game
    game.cxx
    main.cxx
)

target_link_libraries(game
    hw
)

# enable usb output, disable uart output
pico_enable_stdio_usb(game 1)
pico_enable_stdio_uart(game 0)

# create map/bin/hex/uf2 file etc.
pico_add_extra_outputs(game)

