# Make the game
add_executable(game
    apple.cxx
    data/apple/apple_data.cxx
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

convert_audio(sound_kick "${CMAKE_CURRENT_SOURCE_DIR}/data/kick (sfx agh).wav")
convert_audio(sound_snare "${CMAKE_CURRENT_SOURCE_DIR}/data/snare (sfx ha).wav")
convert_audio(sound_hihat "${CMAKE_CURRENT_SOURCE_DIR}/data/hihat (sfx gotcha).wav")
convert_audio(sound_mmmm "${CMAKE_CURRENT_SOURCE_DIR}/data/mmmm (sfx mmmm).wav")
convert_audio(sound_apple "${CMAKE_CURRENT_SOURCE_DIR}/data/apple/apple.opus")

target_link_libraries(game
    hw
    sound_kick sound_snare sound_hihat sound_mmmm
    sound_apple
)
target_include_directories(game
    PRIVATE
        data/apple
)

# enable usb output, disable uart output
pico_enable_stdio_usb(game 1)
pico_enable_stdio_uart(game 0)

# create map/bin/hex/uf2 file etc.
pico_add_extra_outputs(game)

