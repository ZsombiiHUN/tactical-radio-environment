cmake_minimum_required (VERSION 3.10)

set(ACRE_NAME "ACRE2Core")

acre_set_linker_options()

file(GLOB SOURCES *.h *.hpp *.c *.cpp)
file(GLOB DSP_SOURCES DspFilters/*.h DspFilters/*.hpp DspFilters/*.c DspFilters/*.cpp)

add_library( ${ACRE_NAME} STATIC ${SOURCES} ${GLOBAL_SOURCES} ${DSP_SOURCES})
target_link_libraries( ${ACRE_NAME} ACRE2Shared)
set_target_properties(${ACRE_NAME} PROPERTIES FOLDER ACRE2)

# Build stock radio sounds into the plugin so playback works before any RPC uploads.
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(sound_dir "${PROJECT_SOURCE_DIR}/../addons/sys_sounds")
file(GLOB_RECURSE sound_files CONFIGURE_DEPENDS "${sound_dir}/sounds/*.b64")
set(sound_bank "${CMAKE_CURRENT_BINARY_DIR}/SoundBank.inc")
add_custom_command(OUTPUT "${sound_bank}"
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/build_sound_bank.py" "${sound_dir}" "${sound_bank}"
    DEPENDS build_sound_bank.py "${sound_dir}/CfgAcreSounds.hpp" ${sound_files}
    VERBATIM)
target_sources(ACRE2Core PRIVATE "${sound_bank}")
target_include_directories(ACRE2Core PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
