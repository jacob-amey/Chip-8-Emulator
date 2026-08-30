# Runs a deterministic, bounded fuzz session from a fresh writable corpus directory.
foreach(required_variable FUZZER SEED_ROM DICTIONARY FUZZ_ENGINE WORK_DIR)
    if(NOT DEFINED ${required_variable})
        message(FATAL_ERROR "RunFuzzSmoke requires ${required_variable}")
    endif()
endforeach()

set(fuzz_runs 5000)
if(DEFINED ENV{CHIP8_FUZZ_RUNS})
    if(NOT "$ENV{CHIP8_FUZZ_RUNS}" MATCHES "^[1-9][0-9]*$")
        message(FATAL_ERROR "CHIP8_FUZZ_RUNS must be a positive integer")
    endif()
    set(fuzz_runs "$ENV{CHIP8_FUZZ_RUNS}")
endif()

set(corpus_dir "${WORK_DIR}/corpus")
set(artifact_dir "${WORK_DIR}/artifacts")
file(REMOVE_RECURSE "${WORK_DIR}")
file(MAKE_DIRECTORY "${corpus_dir}" "${artifact_dir}")
file(COPY_FILE "${SEED_ROM}" "${corpus_dir}/bytepong.ch8" ONLY_IF_DIFFERENT)

if(FUZZ_ENGINE STREQUAL "libfuzzer")
    execute_process(
        COMMAND "${FUZZER}"
                "-seed=200"
                "-runs=${fuzz_runs}"
                "-max_len=3584"
                "-timeout=2"
                "-rss_limit_mb=2048"
                "-dict=${DICTIONARY}"
                "-artifact_prefix=${artifact_dir}/"
                "${corpus_dir}"
        RESULT_VARIABLE fuzz_result
        COMMAND_ECHO STDOUT)
elseif(FUZZ_ENGINE STREQUAL "standalone")
    execute_process(
        COMMAND "${FUZZER}" "${SEED_ROM}" "${fuzz_runs}"
        RESULT_VARIABLE fuzz_result
        COMMAND_ECHO STDOUT)
else()
    message(FATAL_ERROR "unsupported FUZZ_ENGINE: ${FUZZ_ENGINE}")
endif()
if(NOT fuzz_result EQUAL 0)
    message(FATAL_ERROR "bounded fuzz session failed with status ${fuzz_result}")
endif()

message(STATUS "CHIP-8 fuzz smoke passed ${fuzz_runs} generated inputs")
