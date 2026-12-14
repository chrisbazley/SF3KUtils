set(CORESOURCES
    ColmapTest.c
    EditorTest.c
)

if(CMAKE_C_COMPILER_ID STREQUAL "SDCC")
    find_package(Python3 3.8 REQUIRED COMPONENTS Interpreter)
    find_program(UCSIM_Z80_EXECUTABLE NAMES ucsim_z80)
    if(NOT UCSIM_Z80_EXECUTABLE)
        message(FATAL_ERROR "SDCC tests require ucsim_z80 on PATH")
    endif()

    add_executable(SFColoursColmapTests ColmapTest.c "${cbutil_SOURCE_DIR}/tests/sdcc/runtime.c")
    target_compile_definitions(SFColoursColmapTests PRIVATE TEST_FUNCTION=Colmap_tests)
    target_link_libraries(SFColoursColmapTests PRIVATE SFColours)
    add_test(NAME SFColoursColmapTests
        COMMAND "${Python3_EXECUTABLE}" "${cbutil_SOURCE_DIR}/tests/sdcc/run.py"
            "${UCSIM_Z80_EXECUTABLE}" "$<TARGET_FILE:SFColoursColmapTests>")
    set_tests_properties(SFColoursColmapTests PROPERTIES TIMEOUT 65)
    return()
endif()

file(GLOB PUBLIC_HEADERS "*.h")

add_library(SFColoursCoreTestsLib OBJECT ${CORESOURCES} ${PUBLIC_HEADERS})
target_link_libraries(SFColoursCoreTestsLib PUBLIC SFColours)

set_target_properties(SFColoursCoreTestsLib PROPERTIES
    PUBLIC_HEADER "${PUBLIC_HEADERS}"
)

set(APPSOURCES
    AppTest.c
)

add_library(SFColoursAppTestsLib OBJECT ${APPSOURCES} ${PUBLIC_HEADERS})
target_link_libraries(SFColoursAppTestsLib PUBLIC SFColours)

set_target_properties(SFColoursAppTestsLib PROPERTIES
    PUBLIC_HEADER "${PUBLIC_HEADERS}"
)

target_include_directories(SFColoursAppTestsLib PRIVATE
    $<TARGET_PROPERTY:Stream,INTERFACE_INCLUDE_DIRECTORIES>
    $<TARGET_PROPERTY:GKey,INTERFACE_INCLUDE_DIRECTORIES>
)

string(TOUPPER "${CMAKE_SYSTEM_NAME}" SYSTEM_NAME_UPPER)

add_executable(SFColoursTests Main.c)
target_link_libraries(SFColoursTests PRIVATE SFColoursCoreTestsLib)
add_test(NAME "SFColoursTests" COMMAND SFColoursTests)

if(SYSTEM_NAME_UPPER STREQUAL "RISCOS")
  target_compile_definitions(SFColoursTests PRIVATE ACORN_C)
  target_link_libraries(SFColoursTests PRIVATE SFColoursAppTestsLib)
endif()
