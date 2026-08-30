include_guard(GLOBAL)

# Applies strict diagnostics only to first-party targets; third-party SDL sources keep
# their upstream warning policy and therefore cannot destabilize verification builds.
function(chip8_set_project_options target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
        if(CHIP8_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE /WX)
        endif()
    else()
        target_compile_options(
            ${target}
            PRIVATE
                -Wall
                -Wextra
                -Wpedantic
                -Wconversion
                -Wsign-conversion
                -Wshadow
                -Wold-style-cast
                -Wnon-virtual-dtor)
        if(CHIP8_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE -Werror)
        endif()
    endif()

    if(CHIP8_BUILD_FUZZERS)
        if(MSVC)
            message(FATAL_ERROR "CHIP8_BUILD_FUZZERS is not supported with MSVC")
        endif()
        # The real engine uses fuzzer-no-link so libraries receive coverage feedback without
        # injecting a main function. The portable fallback retains identical ASan/UBSan checks.
        if(CHIP8_FUZZ_ENGINE STREQUAL "libfuzzer")
            target_compile_options(
                ${target}
                PRIVATE -fsanitize=fuzzer-no-link,address,undefined -fno-omit-frame-pointer)
        else()
            target_compile_options(
                ${target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        endif()
        target_link_options(${target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    elseif(CHIP8_ENABLE_SANITIZERS)
        if(MSVC)
            message(FATAL_ERROR "CHIP8_ENABLE_SANITIZERS is not supported with MSVC")
        endif()
        target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(${target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    endif()

    if(CHIP8_ENABLE_COVERAGE)
        if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
            message(FATAL_ERROR "CHIP8_ENABLE_COVERAGE requires Clang or Apple Clang")
        endif()
        target_compile_options(
            ${target} PRIVATE -O0 -g -fprofile-instr-generate -fcoverage-mapping)
        target_link_options(${target} PRIVATE -fprofile-instr-generate -fcoverage-mapping)
    endif()
endfunction()
