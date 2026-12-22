cmake_minimum_required(VERSION 3.25)

project(ByteChip8 VERSION 1.4.0 LANGUAGES CXX)

include(CTest)
include(FetchContent)
include(GNUInstallDirs)

option(CHIP8_BUILD_APP "Build the SDL desktop application" ON)
option(CHIP8_FETCH_SDL "Fetch pinned SDL2 when an exact system package is unavailable" ON)
option(CHIP8_WARNINGS_AS_ERRORS "Promote warnings in project code to errors" OFF)
option(CHIP8_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(CHIP8_ENABLE_COVERAGE "Instrument first-party targets for LLVM source coverage" OFF)
option(CHIP8_BUILD_FUZZERS "Build the emulator fuzz boundary" OFF)
set(CHIP8_FUZZ_ENGINE "libfuzzer" CACHE STRING "Fuzz driver: libfuzzer or standalone")
set_property(CACHE CHIP8_FUZZ_ENGINE PROPERTY STRINGS libfuzzer standalone)

if(CHIP8_ENABLE_SANITIZERS AND CHIP8_ENABLE_COVERAGE)
    message(FATAL_ERROR "Sanitizers and source coverage must use separate build directories")
endif()
if(CHIP8_BUILD_FUZZERS AND (CHIP8_ENABLE_SANITIZERS OR CHIP8_ENABLE_COVERAGE))
    message(FATAL_ERROR "Fuzzing supplies its own sanitizers and requires a separate build directory")
endif()
if(CHIP8_BUILD_FUZZERS AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    message(FATAL_ERROR "CHIP8_BUILD_FUZZERS requires Clang sanitizer support")
endif()
if(CHIP8_BUILD_FUZZERS AND NOT CHIP8_FUZZ_ENGINE MATCHES "^(libfuzzer|standalone)$")
    message(FATAL_ERROR "CHIP8_FUZZ_ENGINE must be libfuzzer or standalone")
endif()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(ProjectOptions)

add_library(chip8_core
    src/core/chip8.cpp
    src/core/compatibility.cpp
    src/core/disassembler.cpp
    src/core/rom_loader.cpp
    src/core/scheduler.cpp)
add_library(ByteChip8::core ALIAS chip8_core)
target_include_directories(chip8_core PUBLIC include)
target_compile_features(chip8_core PUBLIC cxx_std_20)
chip8_set_project_options(chip8_core)

add_library(chip8_bytepong
    src/bytepong/bytepong_program.cpp
    src/bytepong/rom_builder.cpp)
add_library(ByteChip8::bytepong ALIAS chip8_bytepong)
target_include_directories(chip8_bytepong PUBLIC include)
target_compile_features(chip8_bytepong PUBLIC cxx_std_20)
chip8_set_project_options(chip8_bytepong)

add_library(chip8_cli src/app/cli.cpp)
add_library(ByteChip8::cli ALIAS chip8_cli)
target_include_directories(chip8_cli PUBLIC src)
target_compile_features(chip8_cli PUBLIC cxx_std_20)
target_link_libraries(chip8_cli PUBLIC ByteChip8::core)
target_compile_definitions(chip8_cli PRIVATE BYTECHIP8_VERSION="${PROJECT_VERSION}")
chip8_set_project_options(chip8_cli)

add_executable(bytepong_builder tools/bytepong_main.cpp)
target_link_libraries(bytepong_builder PRIVATE ByteChip8::bytepong)
chip8_set_project_options(bytepong_builder)

set(BYTEPONG_GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(BYTEPONG_GENERATED_ROM "${BYTEPONG_GENERATED_DIR}/bytepong.ch8")
add_custom_command(
    OUTPUT "${BYTEPONG_GENERATED_ROM}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${BYTEPONG_GENERATED_DIR}"
    COMMAND bytepong_builder "${BYTEPONG_GENERATED_ROM}"
    DEPENDS bytepong_builder
    COMMENT "Generating BytePong ROM from typed source"
    VERBATIM)
add_custom_target(bytepong_rom ALL DEPENDS "${BYTEPONG_GENERATED_ROM}")

if(CHIP8_BUILD_FUZZERS)
    set(CHIP8_FUZZ_SOURCES tests/fuzz/chip8_fuzz.cpp)
    if(CHIP8_FUZZ_ENGINE STREQUAL "standalone")
        list(APPEND CHIP8_FUZZ_SOURCES tests/fuzz/fuzz_standalone_main.cpp)
    endif()
    add_executable(chip8_fuzz ${CHIP8_FUZZ_SOURCES})
    target_link_libraries(chip8_fuzz PRIVATE ByteChip8::core)
    if(CHIP8_FUZZ_ENGINE STREQUAL "libfuzzer")
        # ProjectOptions instruments every linked first-party object with fuzzer-no-link.
        # Only this driver supplies libFuzzer's process entry point.
        target_link_options(chip8_fuzz PRIVATE -fsanitize=fuzzer)
    endif()
    chip8_set_project_options(chip8_fuzz)

    if(BUILD_TESTING)
        add_test(
            NAME chip8.fuzz_smoke
            COMMAND "${CMAKE_COMMAND}"
                    "-DFUZZER=$<TARGET_FILE:chip8_fuzz>"
                    "-DSEED_ROM=${CMAKE_CURRENT_SOURCE_DIR}/roms/bytepong.ch8"
                    "-DDICTIONARY=${CMAKE_CURRENT_SOURCE_DIR}/tests/fuzz/chip8.dict"
                    "-DFUZZ_ENGINE=${CHIP8_FUZZ_ENGINE}"
                    "-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/fuzz-smoke"
                    -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/RunFuzzSmoke.cmake")
        set_tests_properties(chip8.fuzz_smoke PROPERTIES TIMEOUT 60)
    endif()
endif()

if(CHIP8_BUILD_APP)
    # SDL 2.32.10 is the final classic SDL2 maintenance release used by this project.
    find_package(SDL2 2.32.10 EXACT CONFIG QUIET)
    if(NOT SDL2_FOUND)
        if(NOT CHIP8_FETCH_SDL)
            message(FATAL_ERROR "SDL2 2.32.10 was not found and CHIP8_FETCH_SDL is OFF")
        endif()
        set(SDL_SHARED ON CACHE BOOL "" FORCE)
        set(SDL_STATIC OFF CACHE BOOL "" FORCE)
        set(SDL_TEST OFF CACHE BOOL "" FORCE)
        FetchContent_Declare(
            # Treat fetched SDL headers like installed dependencies under strict diagnostics.
            SDL2 SYSTEM
            URL https://github.com/libsdl-org/SDL/releases/download/release-2.32.10/SDL2-2.32.10.tar.gz
            URL_HASH SHA256=5f5993c530f084535c65a6879e9b26ad441169b3e25d789d83287040a9ca5165
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
        FetchContent_MakeAvailable(SDL2)
    endif()

    add_library(chip8_sdl src/platform/sdl_platform.cpp)
    add_library(ByteChip8::sdl ALIAS chip8_sdl)
    target_include_directories(chip8_sdl PUBLIC src)
    target_compile_features(chip8_sdl PUBLIC cxx_std_20)
    target_link_libraries(chip8_sdl PUBLIC ByteChip8::core SDL2::SDL2)
    chip8_set_project_options(chip8_sdl)

    function(bytechip8_configure_frontend target)
        add_dependencies(${target} bytepong_rom)
        target_include_directories(${target} PRIVATE src)
        target_compile_definitions(
            ${target} PRIVATE BYTEPONG_ROM_PATH="${BYTEPONG_GENERATED_ROM}")
        target_link_libraries(${target} PRIVATE ByteChip8::cli ByteChip8::sdl)
        if(TARGET SDL2::SDL2main)
            target_link_libraries(${target} PRIVATE SDL2::SDL2main)
        endif()
        chip8_set_project_options(${target})
    endfunction()

    add_executable(bytechip8 src/app/main.cpp)
    bytechip8_configure_frontend(bytechip8)

    if(APPLE)
        # Preserve the command-line binary for scripts while also producing a Finder-launchable
        # bundle whose embedded ROM makes the default experience self-contained.
        add_executable(bytechip8_app MACOSX_BUNDLE src/app/main.cpp)
        bytechip8_configure_frontend(bytechip8_app)
        set_target_properties(
            bytechip8_app
            PROPERTIES OUTPUT_NAME "ByteChip8"
                       MACOSX_BUNDLE_BUNDLE_NAME "ByteChip8"
                       MACOSX_BUNDLE_GUI_IDENTIFIER "dev.bytechip8.emulator"
                       MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
                       MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
                       MACOSX_BUNDLE_LONG_VERSION_STRING "ByteChip8 ${PROJECT_VERSION}"
                       MACOSX_BUNDLE_INFO_STRING "ByteChip8 ${PROJECT_VERSION}"
                       MACOSX_BUNDLE_COPYRIGHT "Copyright 2026 ByteChip8 contributors")
        add_custom_command(
            TARGET bytechip8_app
            POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E make_directory
                    "$<TARGET_BUNDLE_CONTENT_DIR:bytechip8_app>/Resources"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                    "${BYTEPONG_GENERATED_ROM}"
                    "$<TARGET_BUNDLE_CONTENT_DIR:bytechip8_app>/Resources/bytepong.ch8"
            COMMENT "Embedding BytePong in the macOS application bundle"
            VERBATIM)
    endif()
endif()

if(BUILD_TESTING)
    add_executable(chip8_tests
        tests/test_main.cpp
        tests/core_tests.cpp
        tests/opcode_tests.cpp
        tests/quirk_tests.cpp
        tests/scheduler_tests.cpp
        tests/cli_tests.cpp
        tests/disassembler_tests.cpp
        tests/bytepong_tests.cpp)
    add_dependencies(chip8_tests bytepong_rom)
    target_include_directories(chip8_tests PRIVATE tests)
    target_compile_definitions(chip8_tests PRIVATE
        BYTECHIP8_TEST_VERSION="${PROJECT_VERSION}"
        BYTEPONG_GENERATED_ROM="${BYTEPONG_GENERATED_ROM}"
        BYTEPONG_COMMITTED_ROM="${CMAKE_CURRENT_SOURCE_DIR}/roms/bytepong.ch8")
    target_link_libraries(chip8_tests PRIVATE ByteChip8::bytepong ByteChip8::cli)
    chip8_set_project_options(chip8_tests)
    add_test(NAME chip8.unit COMMAND chip8_tests)

    if(CHIP8_BUILD_APP)
        add_executable(chip8_sdl_tests tests/test_main.cpp tests/sdl_platform_tests.cpp)
        target_include_directories(chip8_sdl_tests PRIVATE tests)
        target_link_libraries(chip8_sdl_tests PRIVATE ByteChip8::sdl)
        chip8_set_project_options(chip8_sdl_tests)
        add_test(NAME chip8.sdl_platform COMMAND chip8_sdl_tests)
        set_tests_properties(
            chip8.sdl_platform
            PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy" TIMEOUT 10)

        add_test(NAME chip8.app_help COMMAND bytechip8 --help)
        add_test(NAME chip8.app_version COMMAND bytechip8 --version)
        add_test(NAME chip8.app_disassemble COMMAND bytechip8 --disassemble)
        set_tests_properties(
            chip8.app_disassemble PROPERTIES PASS_REGULAR_EXPRESSION "0200  00 E0  CLS")
        add_test(
            NAME chip8.bytepong_sdl_smoke
            COMMAND bytechip8 --mute --hz 5000 --scale 2
                    --screenshot "${CMAKE_CURRENT_BINARY_DIR}/bytepong-smoke.bmp"
                    --screenshot-after 1000 --exit-after-screenshot)
        set_tests_properties(
            chip8.bytepong_sdl_smoke
            PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy" TIMEOUT 10)

        if(APPLE)
            add_test(
                NAME chip8.bytepong_bundle_smoke
                COMMAND bytechip8_app --mute --hz 5000 --scale 2
                        --screenshot "${CMAKE_CURRENT_BINARY_DIR}/bytepong-bundle-smoke.bmp"
                        --screenshot-after 1000 --exit-after-screenshot)
            set_tests_properties(
                chip8.bytepong_bundle_smoke
                PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy" TIMEOUT 10)
        endif()
    endif()
endif()

if(CHIP8_BUILD_APP)
    install(TARGETS bytechip8 RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
    if(APPLE)
        install(TARGETS bytechip8_app BUNDLE DESTINATION ".")
    endif()
    install(FILES "${BYTEPONG_GENERATED_ROM}" DESTINATION "${CMAKE_INSTALL_DATADIR}/bytechip8")
    install(FILES README.md CHANGELOG.md CONTRIBUTING.md LICENSE SECURITY.md
                  THIRD_PARTY_NOTICES.md
            DESTINATION "${CMAKE_INSTALL_DOCDIR}")
    install(DIRECTORY docs/ DESTINATION "${CMAKE_INSTALL_DOCDIR}/docs")
endif()

set(CPACK_PACKAGE_NAME "ByteChip8")
set(CPACK_PACKAGE_VENDOR "ByteChip8 contributors")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "C++20 CHIP-8 emulator with the original BytePong game")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
set(CPACK_GENERATOR "ZIP")
include(CPack)
