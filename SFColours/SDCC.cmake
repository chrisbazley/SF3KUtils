# Build StreamLib normally, and use the existing disabled-debug macros
# without building CBDebugLib or its RISC OS support.
FetchContent_Declare(Stream GIT_REPOSITORY https://github.com/chrisbazley/StreamLib.git
    GIT_TAG e091bced33db693b658ab11d0cd5e389083b64c4)
FetchContent_Declare(CBDebug GIT_REPOSITORY https://github.com/chrisbazley/CBDebugLib.git
    GIT_TAG main SOURCE_SUBDIR unused-on-z80)
FetchContent_MakeAvailable(Stream CBDebug)
FetchContent_GetProperties(CBUtil)

add_library(SFColours STATIC ColMap.c)
target_link_libraries(SFColours PUBLIC Stream CBUtil)
target_include_directories(SFColours PUBLIC "${cbdebug_SOURCE_DIR}")
# Load Debug.h before overriding assert, since Debug.h otherwise redefines it.
# Match CBUtilLib's Z80 assertion runtime and warning policy.
target_compile_options(SFColours PUBLIC
    "-Wp-include,${cbdebug_SOURCE_DIR}/Debug.h"
    "-Wp-include,${cbutil_SOURCE_DIR}/tests/sdcc/compat.h"
    "SHELL:--disable-warning 126")

add_subdirectory(tests)
