# The public test world: unencrypted, open to anyone, and nothing in it is kept. It is there
# until the world runs inside the Nexus network, and then this whole folder goes.
add_library(VWPublicWorld
    src/Person/Sha256.cpp
    src/Person/TestPerson.cpp
)
add_library(VW::PublicWorld ALIAS VWPublicWorld)
target_include_directories(VWPublicWorld PUBLIC include)
target_link_libraries(VWPublicWorld PUBLIC VW::Shared PRIVATE VW::CompilerOptions)
if(APPLE)
    target_sources(VWPublicWorld PRIVATE src/Person/TestPersonKeychain.cpp)
    target_link_libraries(VWPublicWorld
        PRIVATE "-framework CoreFoundation" "-framework Security")
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "visionOS")
    return()
endif()

add_executable(vw_public_test_server src/App/TestWorldServerMain.cpp)
target_link_libraries(vw_public_test_server PRIVATE VW::PublicWorld VW::Server VW::CompilerOptions)
add_executable(vw_public_test_bot src/App/TestWorldBotMain.cpp)
target_link_libraries(vw_public_test_bot PRIVATE VW::PublicWorld VW::Bot VW::CompilerOptions)

if(VW_BUILD_TESTS)
    add_executable(VWPublicWorldTests
        tests/Net/TestWorldTransportTest.cpp
        tests/Person/Sha256Test.cpp
        tests/Person/TestPersonTest.cpp
    )
    target_link_libraries(VWPublicWorldTests
        PRIVATE VW::PublicWorld VW::ClientCore VW::Server VW::CompilerOptions GTest::gtest_main)
    gtest_discover_tests(VWPublicWorldTests)
endif()

vw_show_folders()
