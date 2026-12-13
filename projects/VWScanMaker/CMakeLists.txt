# Makes models from photos. Object Capture has its finer levels of detail only on a Mac.
enable_language(OBJCXX)
enable_language(Swift)

add_library(VWScanMaker STATIC
    src/Job/ScanJob.mm
    src/Model/ReadModel.mm
    src/Pictures/CameraList.mm
    src/Pictures/PictureFolder.mm
    src/Pictures/StereoPhoto.mm
)
target_include_directories(VWScanMaker PUBLIC include)
target_compile_options(VWScanMaker PRIVATE -fobjc-arc)
target_link_libraries(VWScanMaker PUBLIC VW::ScanCore "-framework Foundation" "-framework ImageIO"
    "-framework ModelIO" "-framework UniformTypeIdentifiers" PRIVATE VW::CompilerOptions)

add_executable(vw_make_scan
    src/Rebuild/MakeScan.swift
    src/Rebuild/Options.swift
    src/Rebuild/Rebuild.swift
)
target_compile_options(vw_make_scan PRIVATE -parse-as-library
    "SHELL:-import-objc-header ${CMAKE_CURRENT_SOURCE_DIR}/include/VWScanMaker/Job/ScanJob.h")
target_link_libraries(vw_make_scan PRIVATE VWScanMaker "-framework RealityKit" c++)

if(VW_BUILD_TESTS)
    add_executable(VWScanMakerTests
        tests/Pictures/CameraListTest.mm
        tests/Pictures/StereoPhotoTest.mm
    )
    target_compile_options(VWScanMakerTests PRIVATE -fobjc-arc)
    target_link_libraries(VWScanMakerTests PRIVATE VWScanMaker "-framework CoreGraphics" VW::CompilerOptions
        GTest::gtest_main)
    gtest_discover_tests(VWScanMakerTests)
endif()

vw_show_folders()
