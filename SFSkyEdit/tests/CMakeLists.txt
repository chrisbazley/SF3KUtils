if(CMAKE_C_COMPILER_ID STREQUAL "SDCC")
    sf3k_add_sdcc_test(SFSkyTests Sky_tests SFSkyEdit SkyTest.c)
    sf3k_add_sdcc_test(SFSkyEditorSelectionTests EditorSelection_tests SFSkyEdit SelectTest.c)
    sf3k_add_sdcc_test(SFSkySettingsTests SkySettings_tests SFSkyEdit SkySettingsTest.c)
    sf3k_add_sdcc_test(SFSkyDeleteTests Delete_tests SFSkyEdit DeleteTest.c)
    sf3k_add_sdcc_test(SFSkyBandEditTests BandEdit_tests SFSkyEdit BandEditTest.c)
    sf3k_add_sdcc_test(SFSkyPlainInsertTests PlainInsert_tests SFSkyEdit PlainInsertTest.c)
    sf3k_add_sdcc_test(SFSkyGradientInsertTests GradientInsert_tests SFSkyEdit GradientInsertTest.c)
    sf3k_add_sdcc_test(SFSkyInsertTests SkyInsert_tests SFSkyEdit SkyInsertTest.c)
    sf3k_add_sdcc_test(SFSkyArrayInsertTests ArrayInsert_tests SFSkyEdit ArrayInsertTest.c)
    sf3k_add_sdcc_test(SFSkyTransferTests Transfer_tests SFSkyEdit TransferTest.c)
    target_sources(SFSkyTransferTests PRIVATE BandTestUtil.c)
    target_sources(SFSkyArrayInsertTests PRIVATE BandTestUtil.c)
    target_sources(SFSkyInsertTests PRIVATE BandTestUtil.c)
    target_sources(SFSkyGradientInsertTests PRIVATE BandTestUtil.c)
    target_sources(SFSkyBandEditTests PRIVATE BandTestUtil.c)
    target_sources(SFSkyPlainInsertTests PRIVATE BandTestUtil.c)
    # Keep callback logs above the simulator port. Let startup follow the code
    # so library growth does not spill a fixed startup section into the heap.
    foreach(suite SFSkyEditorSelectionTests SFSkySettingsTests SFSkyDeleteTests SFSkyBandEditTests SFSkyPlainInsertTests SFSkyGradientInsertTests SFSkyInsertTests SFSkyArrayInsertTests SFSkyTransferTests)
        target_sources(${suite} PRIVATE EdTestUtil.c)
        target_compile_definitions(${suite} PRIVATE
            CBUTIL_SDCC_HEAP_START=0xd900 CBUTIL_SDCC_HEAP_END=0xdf00)
        target_compile_options(${suite} PRIVATE --opt-code-size)
        target_link_options(${suite} PRIVATE "SHELL:--data-loc 0xdf01")
    endforeach()
    return()
endif()

set(CORESOURCES
    SkyTest.c
    SelectTest.c
    SkySettingsTest.c
    DeleteTest.c
    BandEditTest.c
    PlainInsertTest.c
    GradientInsertTest.c
    SkyInsertTest.c
    ArrayInsertTest.c
    BandTestUtil.c
    EdTestUtil.c
    TransferTest.c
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
