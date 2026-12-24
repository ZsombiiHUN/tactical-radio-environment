cmake_minimum_required (VERSION 3.10)

# TRE for Manpack (https://github.com/ZsombiiHUN/manpack), next to the TeamSpeak plugin: the same radio engine
# (ACRE2Core) behind another voice app. Manpack is 64-bit only.
set(ACRE_NAME "ACRE2Manpack")

acre_set_build_output()
acre_set_linker_options()

file(GLOB_RECURSE SOURCES *.h *.cpp)

add_library( ${ACRE_NAME} MODULE ${SOURCES} ${GLOBAL_SOURCES})
target_include_directories(${ACRE_NAME} PRIVATE inc)
target_link_libraries(${ACRE_NAME} ACRE2Core ACRE2Shared xaudio2 shlwapi)
set_target_properties(${ACRE_NAME} PROPERTIES FOLDER ACRE2)
target_compile_features(${ACRE_NAME} PRIVATE cxx_std_17)

if(NOT TRE_TEST_BUILD)
    add_custom_command(TARGET ${ACRE_NAME} POST_BUILD
        # Copy DLL to plugins
        COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:${ACRE_NAME}> ${PROJECT_SOURCE_DIR}/../plugin/tre_manpack.dll
        # Copy PDB to symbols
        COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE_DIR:${ACRE_NAME}>/${ACRE_NAME}.pdb ${PROJECT_SOURCE_DIR}/../symbols/${ACRE_ARCH}/${ACRE_NAME}.pdb
    )
endif()
