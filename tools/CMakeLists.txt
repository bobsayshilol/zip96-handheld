#
# Helper for converting audio.
#
set(_TOOLS_ENCODER_EXE "${CMAKE_CURRENT_BINARY_DIR}/adpcm_encoder" CACHE INTERNAL "adpcm encoder")
set(_TOOLS_ENCODED_DATA "${CMAKE_CURRENT_BINARY_DIR}/adpcm_data" CACHE INTERNAL "encoded data")
find_program(FFMPEG_EXE "ffmpeg" REQUIRED)

# Natively compile the encoder.
add_custom_command(
    COMMENT
        "Building ADPCM encoder"
    DEPENDS
        adpcm_encoder.cxx
        ../utils/include/utils/adpcm.h
    COMMAND
        g++
        -Wall -Wextra
        -O3 -g
        adpcm_encoder.cxx
        -o ${_TOOLS_ENCODER_EXE}
    WORKING_DIRECTORY
        ${CMAKE_CURRENT_SOURCE_DIR}
    OUTPUT
        ${_TOOLS_ENCODER_EXE}
    VERBATIM
)
add_custom_target(tools_adpcm_encoder DEPENDS ${_TOOLS_ENCODER_EXE}) # needed for dependencies to work

# Helper to create a new target that holds the encoded form of the input.
# Makes a target named TARGET with header ${TARGET}.h
# Any input should be accepted because ffmpeg does a conversion.
function(convert_audio TARGET INPUT)
    set(TARGET_DATA "${_TOOLS_ENCODED_DATA}/${TARGET}")

    if (NOT EXISTS ${INPUT})
        message(FATAL_ERROR "Can't find ${INPUT}")
    endif()

    # Convert to the required WAV format.
    add_custom_command(
        COMMENT
            "Converting WAV for ${TARGET}: ${INPUT}"
        DEPENDS
            ${INPUT}
        COMMAND
            ${FFMPEG_EXE}
            -y
            -hide_banner -nostats -loglevel error # quieter
            -i ${INPUT}
            -ar 32000 -ac 1 # expected format
            -filter:a "volume=-2dB" # quiet a bit to avoid clipping. TODO: why is the encoder overflowing?
            ${TARGET_DATA}/${TARGET}.wav
        OUTPUT
            ${TARGET_DATA}/${TARGET}.wav
        VERBATIM
    )

    # Encode the WAV.
    add_custom_command(
        COMMENT
            "Encoding ADPCM for ${TARGET}"
        DEPENDS
            ${_TOOLS_ENCODER_EXE}
            ${TARGET_DATA}/${TARGET}.wav
        COMMAND
            ${_TOOLS_ENCODER_EXE}
            ${TARGET_DATA}/${TARGET}.wav
            ${TARGET}
        WORKING_DIRECTORY
            ${TARGET_DATA}
        OUTPUT
            ${TARGET_DATA}/${TARGET}.h
            ${TARGET_DATA}/${TARGET}.cxx
        VERBATIM
    )

    # Make the library.
    add_library(${TARGET}
        ${TARGET_DATA}/${TARGET}.h
        ${TARGET_DATA}/${TARGET}.cxx
    )
    target_include_directories(${TARGET} PUBLIC ${TARGET_DATA})
endfunction()
