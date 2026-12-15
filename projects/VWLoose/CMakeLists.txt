add_library(VWLoose
    src/Holding/HoldBook.cpp
    src/News/LooseMoveWire.cpp
    src/News/LooseNews.cpp
    src/News/LooseWire.cpp
    src/Things/LooseCatalogue.cpp
    src/Things/ModelMeshBank.cpp
    src/Things/PlacedShapes.cpp
    src/World/People.cpp
    src/World/TouchRules.cpp
)
add_library(VW::Loose ALIAS VWLoose)
target_include_directories(VWLoose PUBLIC include)
target_link_libraries(VWLoose PUBLIC VW::Physics VW::Shared PRIVATE VW::CompilerOptions)

if(VW_BUILD_TESTS)
    add_executable(VWLooseTests
        tests/News/LooseMoveWireTest.cpp
        tests/News/LooseNewsTest.cpp
        tests/Things/PlacedShapesTest.cpp
        tests/World/LooseWorldTest.cpp
    )
    target_link_libraries(VWLooseTests
        PRIVATE VW::Loose VW::CompilerOptions GTest::gtest_main)
    gtest_discover_tests(VWLooseTests)
endif()

vw_show_folders()
