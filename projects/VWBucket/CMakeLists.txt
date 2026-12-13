# A bucket of any S3, over the HTTP and the cryptography that come with the Nexus SDK.
add_library(VWBucket
    src/Http/BucketSettings.cpp
    src/Http/HttpBucket.cpp
    src/Http/ListReader.cpp
    src/Sign/RequestSignature.cpp
)
add_library(VW::Bucket ALIAS VWBucket)
target_include_directories(VWBucket PUBLIC include)
target_link_libraries(VWBucket PUBLIC VW::Files PRIVATE VW::NexusSdk VW::CompilerOptions)

add_executable(vw_bucket src/Http/BucketToolMain.cpp)
target_link_libraries(vw_bucket PRIVATE VW::Bucket VW::CompilerOptions)

if(VW_BUILD_TESTS)
    add_executable(VWBucketTests
        tests/Http/BucketSettingsTest.cpp
        tests/Http/ListReaderTest.cpp
        tests/Sign/RequestSignatureTest.cpp
    )
    target_link_libraries(VWBucketTests PRIVATE VW::Bucket VW::CompilerOptions GTest::gtest_main)
    gtest_discover_tests(VWBucketTests)
endif()
