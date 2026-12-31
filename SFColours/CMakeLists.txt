cmake_minimum_required(VERSION 3.11)
project(SFColours C)

option(PER_VIEW_SELECT "Keep a separate selection in each editing window" ON)

include(FetchContent)

set(SOURCES
    Picker.c ColsIO.c ExpColFile.c ColMap.c Editor.c EditWin.c SFCInit.c
             SFCIconbar.c Utils.c SFCSaveBox.c DCS_dialogue.c SFCFileInfo.c
             Menus.c PreQuit.c
)

if(CMAKE_C_COMPILER_ID STREQUAL "SDCC")
    include(SDCC.cmake)
    # Exclude sources that need hosted I/O or do not yet compile on SDCC.
    sf3k_add_sdcc_compile_check(SFColoursGUI ${SOURCES}
        EXCLUDE ColsIO.c EditWin.c SFCInit.c PreQuit.c ColMap.c Editor.c)
    return()
endif()

FetchContent_Declare(strb GIT_REPOSITORY https://github.com/chrisbazley/strb_t.git
    GIT_TAG main)

FetchContent_Declare(CBUtil GIT_REPOSITORY https://github.com/chrisbazley/CBUtilLib.git GIT_TAG main)
FetchContent_Declare(CBOS GIT_REPOSITORY https://github.com/chrisbazley/CBOSLib.git
    GIT_TAG bdd7ac0edbdfb3dde7d3e7ae543a71f6b8081abb)
FetchContent_Declare(CB GIT_REPOSITORY https://github.com/chrisbazley/CBLibrary.git GIT_TAG 99f6b8cb7e01814e14180c342c1ba47754464557)
FetchContent_Declare(CBDebug GIT_REPOSITORY https://github.com/chrisbazley/CBDebugLib.git GIT_TAG main)
FetchContent_Declare(CBPseudo GIT_REPOSITORY https://github.com/chrisbazley/CBPseudoLib.git GIT_TAG fd18b2bd6c3337e85359d4c380fe8a813d464ca7)
FetchContent_Declare(OptionalAcornC GIT_REPOSITORY https://github.com/chrisbazley/OptionalAcornC.git GIT_TAG e74d4fcd3af38bdeda762efe6ee79a824c3add61)
FetchContent_Declare(SF3K GIT_REPOSITORY https://github.com/chrisbazley/SF3KLib.git GIT_TAG main)

FetchContent_MakeAvailable(strb CBUtil CB CBDebug CBPseudo OptionalAcornC SF3K)

set(CMAKE_C_STANDARD 99)
set(CMAKE_XCODE_ATTRIBUTE_RUN_CLANG_STATIC_ANALYZER "YES")

if(MSVC)
    # MSVC equivalent of -Wall -Wextra is /W4
    add_compile_options(/W4 /wd4200 /wd4996 /wd4130 /wd4815)
else()
    # For GCC and Clang
    add_compile_options(-Wall -Wextra -Wsign-compare -pedantic)
endif()

if(ENABLE_CLANG_TIDY)
    if(NOT CMAKE_C_COMPILER_ID MATCHES "Clang|AppleClang")
        message(FATAL_ERROR "ENABLE_CLANG_TIDY requires Clang")
    endif()

    find_program(CLANG_TIDY_EXE
        NAMES clang-tidy
        HINTS "/opt/homebrew/opt/llvm/bin"
    )

    if(NOT CLANG_TIDY_EXE)
        message(FATAL_ERROR
            "ENABLE_CLANG_TIDY is ON, but clang-tidy was not found")
    endif()

    set(CLANG_TIDY_ARGS "${CLANG_TIDY_EXE};-checks=-*,clang-analyzer-*,-clang-analyzer-security.insecureAPI.*;--warnings-as-errors=clang-analyzer-*")

    if(APPLE)
        execute_process(COMMAND xcrun --show-sdk-path OUTPUT_VARIABLE MAC_SDK_PATH OUTPUT_STRIP_TRAILING_WHITESPACE)
        list(APPEND CLANG_TIDY_ARGS "--extra-arg=-isysroot" "--extra-arg=${MAC_SDK_PATH}")
    endif()

    set(CMAKE_C_CLANG_TIDY "${CLANG_TIDY_ARGS}")
    message(STATUS "Clang-Tidy Static Analyzer enabled automatically.")
endif()

file(GLOB PRIVATE_HEADERS "*.h")

add_library(SFColours ${SOURCES} ${PRIVATE_HEADERS})

target_link_libraries(SFColours PUBLIC
    strb
    CB
    CBDebug
    CBPseudo
    OptionalAcornC
    SF3K
)

target_compile_definitions(SFColours PRIVATE
    $<$<CONFIG:Debug>:DEBUG_OUTPUT>
    PER_VIEW_SELECT=$<BOOL:${PER_VIEW_SELECT}>
)

message(STATUS "SFColours per-view selection: ${PER_VIEW_SELECT}")

string(TOUPPER "${CMAKE_SYSTEM_NAME}" SYSTEM_NAME_UPPER)

if(SYSTEM_NAME_UPPER STREQUAL "RISCOS")
  # RISC OS: The only platform where it links and runs
  add_executable(SFColoursApp Main.c)
else()
  # Other platforms: Compile only (no linking) to catch errors
  add_library(SFColoursApp OBJECT Main.c)
endif()

target_link_libraries(SFColoursApp PRIVATE
    SFColours
)

include(CTest)

if(IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/tests")
  add_subdirectory(tests)
endif()
