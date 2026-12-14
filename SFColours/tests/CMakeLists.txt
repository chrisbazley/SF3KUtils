set(CORESOURCES
    ColmapTest.c
    EditorTest.c
)

if(CMAKE_C_COMPILER_ID STREQUAL "SDCC")
    sf3k_add_sdcc_test(SFColoursColmapTests Colmap_tests SFColours ColmapTest.c)
    sf3k_add_sdcc_test(SFColoursEditorTests Editor_tests SFColours EditorTest.c 180)
    # The test retains hundreds of undo records; use the gap below the simulator port.
    target_compile_definitions(SFColoursEditorTests PRIVATE
        CBUTIL_SDCC_HEAP_START=0xc800 CBUTIL_SDCC_HEAP_END=0xdf00)
    target_link_options(SFColoursEditorTests PRIVATE "SHELL:--data-loc 0xa000")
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
