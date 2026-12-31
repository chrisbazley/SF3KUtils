cmake_minimum_required(VERSION 3.11)
project(SFSkyEdit C)

option(PER_VIEW_SELECT "Keep a separate selection in each editing window" ON)

include(FetchContent)

set(SOURCES
    Picker.c SkyIO.c EditWin.c SFSInit.c ParseArgs.c SFSIconbar.c Utils.c
    SFSSaveBox.c DCS_dialogue.c SFSFileInfo.c Menus.c Layout.c
    Sky.c Editor.c Export.c Interpolate.c Insert.c PreQuit.c Preview.c
    PrevUMenu.c SavePrev.c ScalePrev.c Goto.c OptsMenu.c
)

if(CMAKE_C_COMPILER_ID STREQUAL "SDCC")
    FetchContent_GetProperties(SF3K)
    FetchContent_GetProperties(CBDebug)

    add_library(SFSkyEdit STATIC Sky.c Editor.c)
    target_link_libraries(SFSkyEdit PUBLIC Stream CBUtil SF3KPalette)
    target_include_directories(SFSkyEdit PUBLIC "${sf3k_SOURCE_DIR}" "${cbdebug_SOURCE_DIR}")
    sf3k_use_sdcc_assert(SFSkyEdit PUBLIC)
    target_compile_definitions(SFSkyEdit PRIVATE PER_VIEW_SELECT=$<BOOL:${PER_VIEW_SELECT}>)
    add_subdirectory(tests)
    # Exclude sources that need hosted I/O or do not yet compile on SDCC.
    sf3k_add_sdcc_compile_check(SFSkyEditGUI ${SOURCES}
        EXCLUDE SkyIO.c SFSInit.c Sky.c Editor.c Interpolate.c Insert.c PreQuit.c Preview.c SavePrev.c)
    return()
endif()

FetchContent_Declare(strb GIT_REPOSITORY https://github.com/chrisbazley/strb_t.git
    GIT_TAG main)

FetchContent_Declare(CBUtil GIT_REPOSITORY https://github.com/chrisbazley/CBUtilLib.git GIT_TAG main)
FetchContent_Declare(CBOS GIT_REPOSITORY https://github.com/chrisbazley/CBOSLib.git
    GIT_TAG 174943e76b91198f2789cd1cb9bafe5dfe3b361a)
FetchContent_Declare(CB GIT_REPOSITORY https://github.com/chrisbazley/CBLibrary.git GIT_TAG 020d8ec215968103b6503e67ed37086c305eed19)
FetchContent_Declare(CBDebug GIT_REPOSITORY https://github.com/chrisbazley/CBDebugLib.git GIT_TAG main)
FetchContent_Declare(CBPseudo GIT_REPOSITORY https://github.com/chrisbazley/CBPseudoLib.git GIT_TAG f80081bc3ae24d715acd2c31dfad0a8b154c2863)
FetchContent_Declare(OptionalAcornC GIT_REPOSITORY https://github.com/chrisbazley/OptionalAcornC.git GIT_TAG 6ea3cc03595c2304ed7fe45b50e3b1cb42eb4a40)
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

    set(CLANG_TIDY_ARGS "${CLANG_TIDY_EXE};-checks=-*,clang-analyzer-*,-clang-analyzer-security.insecureAPI.*,-clang-analyzer-security.ArrayBound;--warnings-as-errors=clang-analyzer-*")

    if(APPLE)
        execute_process(COMMAND xcrun --show-sdk-path OUTPUT_VARIABLE MAC_SDK_PATH OUTPUT_STRIP_TRAILING_WHITESPACE)
        list(APPEND CLANG_TIDY_ARGS "--extra-arg=-isysroot" "--extra-arg=${MAC_SDK_PATH}")
    endif()

    set(CMAKE_C_CLANG_TIDY "${CLANG_TIDY_ARGS}")
    message(STATUS "Clang-Tidy Static Analyzer enabled automatically.")
endif()

file(GLOB PRIVATE_HEADERS "*.h")

add_library(SFSkyEdit ${SOURCES} ${PRIVATE_HEADERS})

target_link_libraries(SFSkyEdit PUBLIC
    strb
    CB
    CBDebug
    CBPseudo
    OptionalAcornC
    SF3K
)

target_compile_definitions(SFSkyEdit PRIVATE
    $<$<CONFIG:Debug>:DEBUG_OUTPUT>
    PER_VIEW_SELECT=$<BOOL:${PER_VIEW_SELECT}>
)

message(STATUS "SFSkyEdit per-view selection: ${PER_VIEW_SELECT}")

string(TOUPPER "${CMAKE_SYSTEM_NAME}" SYSTEM_NAME_UPPER)

if(SYSTEM_NAME_UPPER STREQUAL "RISCOS")
  # RISC OS: The only platform where it links and runs
  add_executable(SFSkyEditApp Main.c)
else()
  # Other platforms: Compile only (no linking) to catch errors
  add_library(SFSkyEditApp OBJECT Main.c)
endif()

target_link_libraries(SFSkyEditApp PRIVATE
    SFSkyEdit
)

include(CTest)

if(IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/tests")
  add_subdirectory(tests)
endif()
