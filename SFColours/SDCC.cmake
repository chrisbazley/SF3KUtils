# Build StreamLib normally, and use the existing disabled-debug macros
# without building CBDebugLib or its RISC OS support.
FetchContent_Declare(Stream GIT_REPOSITORY https://github.com/chrisbazley/StreamLib.git
    GIT_TAG f0c2442469e6a097d8873b0396533ac4e8caf74a)
FetchContent_Declare(CBDebug GIT_REPOSITORY https://github.com/chrisbazley/CBDebugLib.git
    GIT_TAG 98ea3fb5a097760e884553d298ba35cf51025920 SOURCE_SUBDIR unused-on-z80)
FetchContent_Declare(CBOS GIT_REPOSITORY https://github.com/chrisbazley/CBOSLib.git
    GIT_TAG bdd7ac0edbdfb3dde7d3e7ae543a71f6b8081abb SOURCE_SUBDIR unused-on-z80)
FetchContent_MakeAvailable(Stream CBDebug CBOS)

add_library(SF3KPalette STATIC "${cbos_SOURCE_DIR}/PalEntry.c")
target_include_directories(SF3KPalette PUBLIC "${cbos_SOURCE_DIR}")
target_link_libraries(SF3KPalette PRIVATE CBUtil)
sf3k_use_sdcc_assert(SF3KPalette PRIVATE)

add_library(SFColours STATIC ColMap.c Editor.c)
target_link_libraries(SFColours PUBLIC Stream CBUtil SF3KPalette)
target_include_directories(SFColours PUBLIC "${cbdebug_SOURCE_DIR}" "${cbos_SOURCE_DIR}")
sf3k_use_sdcc_assert(SFColours PUBLIC)

add_subdirectory(tests)
