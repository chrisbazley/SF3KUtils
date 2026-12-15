if(CMAKE_C_COMPILER_ID STREQUAL "SDCC")
    sf3k_add_sdcc_test(SFToSprCSVImportTests CSVImport_tests SFToSprCore CSVImportTest.c)
    sf3k_add_sdcc_test(SFToSprSpriteScanTests SpriteScan_tests SFToSprCore SpriteScanTest.c)
    sf3k_add_sdcc_test(SFToSprMapTileTests MapTile_tests SFToSprCore MapTileTest.c)
    target_sources(SFToSprSpriteScanTests PRIVATE ConvTestUtil.c)
    sf3k_add_sdcc_test(SFToSprSkyConvTests SkyConv_tests SFToSprCore SkyConvTest.c)
    sf3k_add_sdcc_test(SFToSprConvChecksTests ConvChecks_tests SFToSprCore ConvChecksTest.c)
    target_sources(SFToSprMapTileTests PRIVATE ConvTestUtil.c)
    sf3k_add_sdcc_test(SFToSprPlanetConvTests PlanetConv_tests SFToSprCore PlanetConvTest.c)
    # Keep the planet input above the simulator port and the heap below it.
    target_link_options(SFToSprPlanetConvTests PRIVATE "SHELL:--data-loc 0xdf01")
    target_compile_definitions(SFToSprPlanetConvTests PRIVATE
        CBUTIL_SDCC_HEAP_START=0xcd00 CBUTIL_SDCC_HEAP_END=0xdf00)
    target_sources(SFToSprPlanetConvTests PRIVATE ConvTestUtil.c)
    target_sources(SFToSprSkyConvTests PRIVATE ConvTestUtil.c)
    target_sources(SFToSprConvChecksTests PRIVATE ConvTestUtil.c)
    # Keep test data above the converter code and below the simulator port.
    foreach(suite SFToSprCSVImportTests SFToSprSpriteScanTests
                  SFToSprMapTileTests SFToSprSkyConvTests SFToSprConvChecksTests)
        target_link_options(${suite} PRIVATE "SHELL:--data-loc 0xd000")
    endforeach()
    return()
endif()

set(CORESOURCES
    ConvTest.c
    MapTileTest.c
    SkyConvTest.c
    PlanetConvTest.c
    ConvChecksTest.c
    CSVImportTest.c
    SpriteScanTest.c
    ConvTestUtil.c
)

file(GLOB PUBLIC_HEADERS "*.h")

add_library(SFToSprCoreTestsLib OBJECT ${CORESOURCES} ${PUBLIC_HEADERS})
target_link_libraries(SFToSprCoreTestsLib PUBLIC SFToSpr)

set_target_properties(SFToSprCoreTestsLib PROPERTIES
    PUBLIC_HEADER "${PUBLIC_HEADERS}"
)

set(APPSOURCES
    AppTest.c
)

add_library(SFToSprAppTestsLib OBJECT ${APPSOURCES} ${PUBLIC_HEADERS})
target_link_libraries(SFToSprAppTestsLib PUBLIC SFToSpr)

set_target_properties(SFToSprAppTestsLib PROPERTIES
    PUBLIC_HEADER "${PUBLIC_HEADERS}"
)

target_include_directories(SFToSprAppTestsLib PRIVATE
    $<TARGET_PROPERTY:Stream,INTERFACE_INCLUDE_DIRECTORIES>
    $<TARGET_PROPERTY:GKey,INTERFACE_INCLUDE_DIRECTORIES>
)

string(TOUPPER "${CMAKE_SYSTEM_NAME}" SYSTEM_NAME_UPPER)

add_executable(SFToSprTests Main.c)
target_link_libraries(SFToSprTests PRIVATE SFToSprCoreTestsLib)
add_test(NAME "SFToSprTests" COMMAND SFToSprTests)

if(SYSTEM_NAME_UPPER STREQUAL "RISCOS")
  target_compile_definitions(SFToSprTests PRIVATE ACORN_C)
  target_link_libraries(SFToSprTests PRIVATE SFToSprAppTestsLib)
endif()
