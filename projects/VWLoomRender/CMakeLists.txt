add_library(VWLoomRender INTERFACE)
add_library(VW::LoomRender ALIAS VWLoomRender)
target_include_directories(VWLoomRender INTERFACE include)
target_link_libraries(VWLoomRender INTERFACE VW::Physics VW::ScanCore VW::Shared)

if(VW_BUILD_TESTS)
    add_executable(VWLoomRenderTests
        tests/Scene/LoomBvhBuilderTest.cpp
    )
    target_link_libraries(VWLoomRenderTests PRIVATE VW::LoomRender VW::CompilerOptions GTest::gtest_main)
    gtest_discover_tests(VWLoomRenderTests)
endif()

vw_show_folders()
