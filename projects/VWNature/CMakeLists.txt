add_library(VWNature
    src/Land/LandGenerator.cpp
    src/Land/LandNoise.cpp
    src/Planet/BitPacker.cpp
    src/Planet/BitUnpacker.cpp
    src/Planet/Places.cpp
    src/Planet/PlanFile.cpp
    src/Planet/Planet.cpp
    src/Planet/Rings.cpp
    src/Planet/RiverList.cpp
    src/Planet/SpaceNoise.cpp
    src/Planet/Turns.cpp
    src/Shape/AreaLibrary.cpp
    src/Shape/Drainage.cpp
    src/Shape/FineGround.cpp
    src/Shape/Gullies.cpp
    src/Shape/Lakes.cpp
    src/Shape/LandArea.cpp
    src/Shape/LandAreas.cpp
    src/Shape/LandPlan.cpp
    src/Shape/LandSquare.cpp
    src/Shape/ReliefMaker.cpp
    src/Shape/RiverCourse.cpp
    src/Shape/Rivers.cpp
    src/Shape/SmoothGround.cpp
    src/Shape/StartHill.cpp
    src/Shape/WaterWear.cpp
)
add_library(VW::Nature ALIAS VWNature)
target_include_directories(VWNature PUBLIC include)
target_link_libraries(VWNature PUBLIC VW::Shared PRIVATE VW::CompilerOptions)
# Joining a multiplication and an addition rounds differently, and only some processors can.
target_compile_options(VWNature PRIVATE -ffp-contract=off)
# Nobody could wait for an area that debug code works out.
target_compile_options(VWNature PRIVATE "$<$<CONFIG:Debug>:-O2>")

if(VW_BUILD_TESTS)
    add_executable(VWNatureTests
        tests/Land/LandGeneratorTest.cpp
        tests/Planet/PlanFileTest.cpp
        tests/Planet/PlanetTest.cpp
        tests/Planet/RingsTest.cpp
        tests/Planet/TurnsTest.cpp
        tests/Shape/AreaLibraryTest.cpp
        tests/Shape/DrainageTest.cpp
        tests/Shape/LandAreaTest.cpp
        tests/Shape/LandPlanTest.cpp
    )
    target_link_libraries(VWNatureTests PRIVATE VW::Nature VW::CompilerOptions GTest::gtest_main)
    target_compile_options(VWNatureTests PRIVATE -ffp-contract=off)
    target_compile_definitions(VWNatureTests PRIVATE
        VW_NATURE_RESOURCES="${CMAKE_CURRENT_SOURCE_DIR}/resources"
        VW_PLANET_DIR="${PROJECT_SOURCE_DIR}/assets-built/planet")
    gtest_discover_tests(VWNatureTests)
endif()

vw_show_folders()
