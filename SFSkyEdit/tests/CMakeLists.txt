if(CMAKE_C_COMPILER_ID STREQUAL "SDCC")
    sf3k_add_sdcc_test(SFSkyTests Sky_tests SFSkyEdit SkyTest.c)
    sf3k_add_sdcc_test(SFSkyEditorSelectionTests EditorSelection_tests SFSkyEdit SelectTest.c)
    target_sources(SFSkyEditorSelectionTests PRIVATE EdTestUtil.c)
    target_compile_definitions(SFSkyEditorSelectionTests PRIVATE
        CBUTIL_SDCC_HEAP_START=0xd900 CBUTIL_SDCC_HEAP_END=0xdf00)
    target_compile_options(SFSkyEditorSelectionTests PRIVATE --opt-code-size)
    # Place the callback logs above the simulator port; keep the startup code and heap below it.
    target_link_options(SFSkyEditorSelectionTests PRIVATE
        "SHELL:--data-loc 0xdf01" "-Wl-a _HOME = 0xd000")
    return()
endif()

set(CORESOURCES
    SkyTest.c
    SelectTest.c
    EdTestUtil.c
    EditorTest.c
)

file(GLOB PUBLIC_HEADERS "*.h")

add_library(SFSkyEditCoreTestsLib OBJECT ${CORESOURCES} ${PUBLIC_HEADERS})
target_link_libraries(SFSkyEditCoreTestsLib PUBLIC SFSkyEdit)

set_target_properties(SFSkyEditCoreTestsLib PROPERTIES
    PUBLIC_HEADER "${PUBLIC_HEADERS}"
)

set(APPSOURCES
    AppTest.c
)

add_library(SFSkyEditAppTestsLib OBJECT ${APPSOURCES} ${PUBLIC_HEADERS})
target_link_libraries(SFSkyEditAppTestsLib PUBLIC SFSkyEdit)

set_target_properties(SFSkyEditAppTestsLib PROPERTIES
    PUBLIC_HEADER "${PUBLIC_HEADERS}"
)

target_include_directories(SFSkyEditAppTestsLib PRIVATE
    $<TARGET_PROPERTY:Stream,INTERFACE_INCLUDE_DIRECTORIES>
    $<TARGET_PROPERTY:GKey,INTERFACE_INCLUDE_DIRECTORIES>
)

string(TOUPPER "${CMAKE_SYSTEM_NAME}" SYSTEM_NAME_UPPER)

add_executable(SFSkyEditTests Main.c)
target_link_libraries(SFSkyEditTests PRIVATE SFSkyEditCoreTestsLib)
add_test(NAME "SFSkyEditTests" COMMAND SFSkyEditTests)

if(SYSTEM_NAME_UPPER STREQUAL "RISCOS")
  target_compile_definitions(SFSkyEditTests PRIVATE ACORN_C)
  target_link_libraries(SFSkyEditTests PRIVATE SFSkyEditAppTestsLib)
endif()
