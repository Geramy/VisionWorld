add_library(VWLand
    src/Areas/CityGround.cpp
    src/Areas/LandMap.cpp
    src/Areas/LandRules.cpp
    src/Areas/PublicAccess.cpp
    src/Geometry/GroundBox.cpp
    src/Geometry/TileSet.cpp
    src/Regions/RegionMap.cpp
    src/Regions/RegionRules.cpp
)
add_library(VW::Land ALIAS VWLand)
target_include_directories(VWLand PUBLIC include)
target_link_libraries(VWLand PUBLIC VW::Shared PRIVATE VW::CompilerOptions)

if(VW_BUILD_TESTS)
    add_executable(VWLandTests
        tests/Areas/LandMapTest.cpp
        tests/Areas/LandRulesTest.cpp
        tests/Areas/LandSplittingTest.cpp
        tests/Areas/PublicRoadTest.cpp
        tests/Core/ChangesTest.cpp
        tests/Geometry/TileSetTest.cpp
        tests/Regions/RegionRulesTest.cpp
    )
    target_link_libraries(VWLandTests PRIVATE VW::Land VW::CompilerOptions GTest::gtest_main)
    gtest_discover_tests(VWLandTests)

    add_executable(vw_land_speed src/Speed/LandSpeedMain.cpp)
    target_link_libraries(vw_land_speed PRIVATE VW::Land VW::CompilerOptions)
endif()
