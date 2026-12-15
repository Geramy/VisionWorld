add_library(VWScanCore
    src/Guidance/PictureMoment.cpp
    src/Guidance/ViewRing.cpp
    src/Model/GlbAnimations.cpp
    src/Model/GlbData.cpp
    src/Model/GlbLists.cpp
    src/Model/GlbLooks.cpp
    src/Model/GlbPlace.cpp
    src/Model/GlbReader.cpp
    src/Model/GlbShapes.cpp
    src/Model/ModelCheck.cpp
    src/Model/ModelReading.cpp
    src/Model/PictureSize.cpp
    src/Model/PlaceModel.cpp
    src/Model/StandModel.cpp
    src/Model/WriteGlb.cpp
    src/Pack/ModelFile.cpp
    src/Pack/ModelFileCheck.cpp
    src/Pack/ModelFileWriter.cpp
    src/Pack/PackDesk.cpp
    src/Pack/PackMaker.cpp
    src/Pack/PackPage.cpp
    src/Pack/PictureUse.cpp
    src/Pack/PlaceBoard.cpp
    src/Size/PlaceInRoom.cpp
    src/Size/RealSize.cpp
    src/Size/UpDirection.cpp
)
add_library(VW::ScanCore ALIAS VWScanCore)
target_include_directories(VWScanCore PUBLIC include)
target_link_libraries(VWScanCore PUBLIC VW::Shared PRIVATE VW::CompilerOptions flatbuffers)

if(NOT CMAKE_CROSSCOMPILING)
    add_executable(vw_check_model src/main.cpp)
    target_link_libraries(vw_check_model PRIVATE VW::ScanCore VW::CompilerOptions)
endif()

if(VW_BUILD_TESTS)
    add_executable(VWScanCoreTests
        tests/Guidance/PictureMomentTest.cpp
        tests/Guidance/ViewRingTest.cpp
        tests/Model/DamagedGlbTest.cpp
        tests/Model/PictureSizeTest.cpp
        tests/Model/PlaceModelTest.cpp
        tests/Model/StandModelTest.cpp
        tests/Model/GlbPartsAndAnimTest.cpp
        tests/Model/GlbReaderTest.cpp
        tests/Model/WriteGlbTest.cpp
        tests/Pack/ModelFileTest.cpp
        tests/Pack/PackMakerTest.cpp
        tests/Pack/PackPageTest.cpp
        tests/Pack/PlaceBoardTest.cpp
        tests/Size/PlaceInRoomTest.cpp
        tests/Size/RealSizeTest.cpp
        tests/Size/UpDirectionTest.cpp
    )
    target_link_libraries(VWScanCoreTests PRIVATE VW::ScanCore VW::CompilerOptions GTest::gtest_main)
    gtest_discover_tests(VWScanCoreTests)
endif()

vw_show_folders()
