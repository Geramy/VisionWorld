add_library(VWFiles
    src/Arrival/IncomingFile.cpp
    src/Bucket/BucketBooks.cpp
    src/Shelf/DiskShelf.cpp
    src/Shelf/FileName.cpp
    src/Shelf/MemoryShelf.cpp
    src/Shelf/ShelfList.cpp
)
add_library(VW::Files ALIAS VWFiles)
target_include_directories(VWFiles PUBLIC include)
target_link_libraries(VWFiles PUBLIC VW::Shared PRIVATE VW::CompilerOptions)

if(VW_BUILD_TESTS)
    add_executable(VWFilesTests
        tests/Arrival/IncomingFileTest.cpp
        tests/Bucket/BucketBooksTest.cpp
        tests/Bucket/BucketShelfTest.cpp
        tests/Shelf/FileShelfTest.cpp
    )
    target_link_libraries(VWFilesTests
        PRIVATE VW::Files VW::CompilerOptions GTest::gtest_main)
    gtest_discover_tests(VWFilesTests)
endif()
