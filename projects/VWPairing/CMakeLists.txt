add_library(VWPairing
    src/Mode/ModeChooser.cpp
    src/Mode/SteadySighting.cpp
)
add_library(VW::Pairing ALIAS VWPairing)
target_include_directories(VWPairing PUBLIC include)
target_compile_features(VWPairing PUBLIC cxx_std_20)
target_link_libraries(VWPairing PRIVATE VW::CompilerOptions)

if(VW_BUILD_TESTS)
    add_executable(VWPairingTests
        tests/Mode/ModeChooserTest.cpp
        tests/Mode/SteadySightingTest.cpp
    )
    target_link_libraries(VWPairingTests
        PRIVATE VW::Pairing VW::CompilerOptions GTest::gtest_main)
    gtest_discover_tests(VWPairingTests)
endif()

vw_show_folders()
