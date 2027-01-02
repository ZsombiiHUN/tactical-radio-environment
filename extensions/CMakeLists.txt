cmake_minimum_required (VERSION 3.10)
project (ACRE)

# Arma 3 and TeamSpeak 3 are 64-bit only. Checked on the compiler, so that it also holds for generators without -A (Ninja).
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "TRE only supports 64-bit builds. Use -A x64, or an x64 command prompt for Ninja, in a new build folder.")
endif()

set(CMAKE_MODULE_PATH ${PROJECT_SOURCE_DIR}/CMakeModules)
include(${PROJECT_SOURCE_DIR}/CMakeModules/cxx_compiler_functions.cmake)

option(USE_STATIC_LINKING "USE_STATIC_LINKING" ON)
# Test build: separate pipe names (never meets a real game or TeamSpeak), outputs stay in the build folder
# instead of being copied into the mod, and the test tools in tests/ are built.
option(TRE_TEST_BUILD "Build for the automated tests" OFF)

set(CMAKE_BUILD_TYPE "RelWithDebInfo")

# X3DAudio comes from the Windows SDK (XAudio2 2.9, part of Windows 10 and later); the old DirectX SDK is not needed

if(USE_STATIC_LINKING)
    message("WARNING: Linking statically")
    set(ACRE_LINK_TYPE "static")
else()
    message("WARNING: Linking dynamically")
    set(ACRE_LINK_TYPE "dynamic")
endif()

message("GENERATOR USED: ${CMAKE_GENERATOR}")

set(CMAKE_CL_64 ON) # Read by FindDirectX.cmake
set(ACRE_ARCH "x64")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/build/win64/")
if(TRE_TEST_BUILD)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/")
endif()

if(TRE_TEST_BUILD)
    option(TRE_SECOND_CLIENT "Use isolated pipes for the second audio test client" OFF)
    if(TRE_SECOND_CLIENT)
        add_compile_definitions(ACRE_PIPE_SUFFIX="_tretestB")
    else()
        add_compile_definitions(ACRE_PIPE_SUFFIX="_tretest")
    endif()
endif()

if(MSVC)
    # Link-time code generation (/GL, /LTCG) for the optimized configurations: inlining and dead code removal across
    # source files and the static libraries (ACRE2Core, ACRE2Shared) linked into each DLL.
    include(CheckIPOSupported)
    check_ipo_supported(RESULT TRE_IPO_SUPPORTED OUTPUT TRE_IPO_ERROR LANGUAGES CXX)
    if(TRE_IPO_SUPPORTED)
        message("INFO: Link-time code generation enabled")
        set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
        set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELWITHDEBINFO ON)
    else()
        message(WARNING "Link-time code generation not supported: ${TRE_IPO_ERROR}")
    endif()
    # RelWithDebInfo links with /DEBUG, which turns off removal of unused code and folding of identical code, and
    # links incrementally (ignored with /LTCG, with a warning). Restore what a release build does.
    foreach(TRE_LINK_TYPE SHARED MODULE EXE)
        set(CMAKE_${TRE_LINK_TYPE}_LINKER_FLAGS_RELWITHDEBINFO
            "${CMAKE_${TRE_LINK_TYPE}_LINKER_FLAGS_RELWITHDEBINFO} /INCREMENTAL:NO /OPT:REF /OPT:ICF")
    endforeach()
endif()

set(CMAKE_INCLUDE_CURRENT_DIR ON)
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

# Windows file details
if(MSVC)
    string(TIMESTAMP ACRE_BUILDSTAMP "%Y-%m-%dT%H:%M:%SZ")
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/src/ACRE2Arma/common/acre_version_win32.rc.in"
        "${CMAKE_CURRENT_BINARY_DIR}/src/ACRE2Arma/common/acre_version_win32.rc"
      @ONLY)
    set(GLOBAL_RC ${CMAKE_CURRENT_BINARY_DIR}/src/ACRE2Arma/common/acre_version_win32.rc)
    set(GLOBAL_SOURCES ${GLOBAL_RC})
endif()

include_directories(src/ACRE2Shared)
include_directories(src/ACRE2Core)

# ACRE2 Core Functionality
add_subdirectory(src/ACRE2Shared)
add_subdirectory(src/ACRE2Core)

add_subdirectory(src/ACRE2Arma)
add_subdirectory(src/ACRE2Steam)

add_subdirectory(src/ACRE2TS)

#Extras
add_subdirectory(src/Wav2B64)
if(TRE_TEST_BUILD)
    add_subdirectory(tests)
endif()
#add_subdirectory(src/ACRE2DistortionTestPlugin)
