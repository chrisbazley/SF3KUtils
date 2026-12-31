find_package(Python3 3.8 REQUIRED COMPONENTS Interpreter)
find_program(UCSIM_Z80_EXECUTABLE NAMES ucsim_z80)
if(NOT UCSIM_Z80_EXECUTABLE)
    message(FATAL_ERROR "SDCC tests require ucsim_z80 on PATH")
endif()

function(sf3k_add_sdcc_test target entry library source)
    FetchContent_GetProperties(CBUtil)
    add_executable(${target} "${source}" "${cbutil_SOURCE_DIR}/tests/sdcc/runtime.c")
    target_compile_definitions(${target} PRIVATE TEST_FUNCTION=${entry})
    target_link_libraries(${target} PRIVATE ${library})
    set(timeout 60)
    if(ARGC GREATER 4)
        set(timeout "${ARGV4}")
    endif()
    math(EXPR ctest_timeout "${timeout} + 5")
    add_test(NAME ${target}
        COMMAND "${Python3_EXECUTABLE}" "${cbutil_SOURCE_DIR}/tests/sdcc/run.py"
            "${UCSIM_Z80_EXECUTABLE}" "$<TARGET_FILE:${target}>" --timeout "${timeout}")
    set_tests_properties(${target} PROPERTIES TIMEOUT "${ctest_timeout}")
endfunction()

# Find the shared compact <assert.h> normally, so source files can change NDEBUG.
function(sf3k_use_sdcc_assert target visibility)
    FetchContent_GetProperties(CBUtil)
    target_include_directories(${target} BEFORE ${visibility} "${cbutil_SOURCE_DIR}/tests/sdcc")
    # The Z80 library does not declare abort; the shared runtime supplies it.
    target_compile_options(${target} ${visibility}
        "-Wp-include,${cbutil_SOURCE_DIR}/tests/sdcc/runtime.h"
        "SHELL:--disable-warning 126")
endfunction()

FetchContent_Declare(CB GIT_REPOSITORY https://github.com/chrisbazley/CBLibrary.git
    GIT_TAG 99f6b8cb7e01814e14180c342c1ba47754464557 SOURCE_SUBDIR unused-on-z80)
FetchContent_Declare(CBPseudo GIT_REPOSITORY https://github.com/chrisbazley/CBPseudoLib.git
    GIT_TAG fd18b2bd6c3337e85359d4c380fe8a813d464ca7 SOURCE_SUBDIR unused-on-z80)
FetchContent_Declare(OptionalAcornC GIT_REPOSITORY https://github.com/chrisbazley/OptionalAcornC.git
    GIT_TAG e74d4fcd3af38bdeda762efe6ee79a824c3add61)
FetchContent_Declare(SF3K GIT_REPOSITORY https://github.com/chrisbazley/SF3KLib.git
    GIT_TAG main SOURCE_SUBDIR unused-on-z80)
FetchContent_MakeAvailable(CB CBPseudo OptionalAcornC SF3K)

# Compile real application sources with the same headers as the host builds.
# No RISC OS libraries are needed at link time because these are object targets.
function(sf3k_add_sdcc_compile_check target)
    cmake_parse_arguments(CHECK "" "" "EXCLUDE" ${ARGN})
    set(sources ${CHECK_UNPARSED_ARGUMENTS})
    list(REMOVE_ITEM sources ${CHECK_EXCLUDE})

    FetchContent_GetProperties(CBOS)
    FetchContent_GetProperties(CBDebug)

    add_library(${target} OBJECT ${sources})
    target_link_libraries(${target} PRIVATE Stream CBUtil OptionalAcornC)
    target_include_directories(${target} PRIVATE
        "${cb_SOURCE_DIR}" "${cbpseudo_SOURCE_DIR}" "${sf3k_SOURCE_DIR}"
        "${cbos_SOURCE_DIR}" "${cbdebug_SOURCE_DIR}")
    sf3k_use_sdcc_assert(${target} PRIVATE)
    target_compile_definitions(${target} PRIVATE PER_VIEW_SELECT=$<BOOL:${PER_VIEW_SELECT}>)
endfunction()
