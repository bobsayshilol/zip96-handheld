option(ENABLE_SEQUENCER "Enable sequencer" OFF)
option(ENABLE_BAD_APPLE "Enable bad apple" OFF)
option(ENABLE_MUSIC_DEMO "Enable music demo" OFF)
option(ENABLE_STREAM_VIEWER "Enable stream viewer" OFF)

# Make the game
add_executable(game
    apple.cxx
    battery.cxx
    font.cxx
    main.cxx
    menu.cxx
    scenes.cxx
    sequencer.cxx
    splash.cxx
    stream_viewer.cxx
    test_motor.cxx
    test_sensors.cxx
)

target_link_libraries(game
    hw
)

# Sequencer.
if (ENABLE_SEQUENCER)
    convert_audio(sound_kick "${CMAKE_CURRENT_SOURCE_DIR}/data/kick (sfx agh).wav")
    convert_audio(sound_snare "${CMAKE_CURRENT_SOURCE_DIR}/data/snare (sfx ha).wav")
    convert_audio(sound_hihat "${CMAKE_CURRENT_SOURCE_DIR}/data/hihat (sfx gotcha).wav")
    convert_audio(sound_mmmm "${CMAKE_CURRENT_SOURCE_DIR}/data/mmmm (sfx mmmm).wav")
    target_link_libraries(game sound_kick sound_snare sound_hihat sound_mmmm)
endif()
target_compile_definitions(game PRIVATE ENABLE_SEQUENCER=$<BOOL:${ENABLE_SEQUENCER}>)

# Bad Apple.
if (ENABLE_BAD_APPLE)
    if (NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/data/apple/apple_data.cxx")
        message(FATAL_ERROR "Need to run data/apple.py to generate video and audio data")
    endif()
    convert_audio(sound_apple "${CMAKE_CURRENT_SOURCE_DIR}/data/apple/apple.opus")
    target_sources(game PRIVATE data/apple/apple_data.cxx)
    target_link_libraries(game sound_apple)
    target_include_directories(game PRIVATE data/apple)
endif()
target_compile_definitions(game PRIVATE ENABLE_BAD_APPLE=$<BOOL:${ENABLE_BAD_APPLE}>)

# Music demo thingy for testing.
if (ENABLE_MUSIC_DEMO)
    convert_audio(adpcm0 ${CMAKE_CURRENT_SOURCE_DIR}/../adpcm_0.opus)
    convert_audio(adpcm1 ${CMAKE_CURRENT_SOURCE_DIR}/../adpcm_1.opus)
    target_link_libraries(game adpcm0 adpcm1)
endif()
target_compile_definitions(game PRIVATE ENABLE_MUSIC_DEMO=$<BOOL:${ENABLE_MUSIC_DEMO}>)

# Stream viewer.
target_compile_definitions(game PRIVATE ENABLE_STREAM_VIEWER=$<BOOL:${ENABLE_STREAM_VIEWER}>)

# enable usb output, disable uart output
pico_enable_stdio_usb(game 1)
pico_enable_stdio_uart(game 0)

# create map/bin/hex/uf2 file etc.
pico_add_extra_outputs(game)

