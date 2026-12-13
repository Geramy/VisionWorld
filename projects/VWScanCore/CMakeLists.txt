add_library(VWScanCore
    src/Guidance/PictureMoment.cpp
    src/Guidance/ViewRing.cpp
    src/Model/PlaceModel.cpp
    src/Model/WriteGlb.cpp
    src/Size/PlaceInRoom.cpp
    src/Size/RealSize.cpp
    src/Size/UpDirection.cpp
)
add_library(VW::ScanCore ALIAS VWScanCore)
target_include_directories(VWScanCore PUBLIC include)
target_link_libraries(VWScanCore PUBLIC VW::Shared PRIVATE VW::CompilerOptions)

if(VW_BUILD_TESTS)
    add_executable(VWScanCoreTests
        tests/Guidance/PictureMomentTest.cpp
        tests/Guidance/ViewRingTest.cpp
        tests/Model/PlaceModelTest.cpp
        tests/Model/WriteGlbTest.cpp
        tests/Size/PlaceInRoomTest.cpp
        tests/Size/RealSizeTest.cpp
        tests/Size/UpDirectionTest.cpp
    )
    target_link_libraries(VWScanCoreTests PRIVATE VW::ScanCore VW::CompilerOptions GTest::gtest_main)
    gtest_discover_tests(VWScanCoreTests)
endif()

vw_show_folders()
