add_library(VWPairing
    src/Mode/ModeChooser.cpp
    src/Mode/SteadySighting.cpp
    src/Place/CommonPlace.cpp
    src/Typing/FieldDesk.cpp
    src/Typing/FieldMirror.cpp
    src/Typing/GlassesWords.cpp
    src/Typing/PhoneWords.cpp
)
add_library(VW::Pairing ALIAS VWPairing)
target_include_directories(VWPairing PUBLIC include)
target_compile_features(VWPairing PUBLIC cxx_std_20)
target_link_libraries(VWPairing PUBLIC VW::Shared PRIVATE VW::CompilerOptions)

if(VW_BUILD_TESTS)
    add_executable(VWPairingTests
        tests/Mode/ModeChooserTest.cpp
        tests/Mode/SteadySightingTest.cpp
        tests/Place/ClockOffsetTest.cpp
        tests/Place/CommonPlaceTest.cpp
        tests/Typing/FieldTest.cpp
        tests/Typing/WordsTest.cpp
    )
    target_link_libraries(VWPairingTests
        PRIVATE VW::Pairing VW::CompilerOptions GTest::gtest_main)
    gtest_discover_tests(VWPairingTests)
endif()

# Pairs only Apple's devices: their cryptography, which has only a Swift interface, and Bonjour.
if(APPLE)
    enable_language(Swift)
    add_library(VWCryptoKitDoor STATIC src/Crypto/CryptoKitDoor.swift)
    set_target_properties(VWCryptoKitDoor PROPERTIES XCODE_ATTRIBUTE_SWIFT_VERSION 5.0)
    target_compile_options(VWCryptoKitDoor PRIVATE -parse-as-library)
    # Whoever links it is written in C++ and does not know where Swift keeps its libraries.
    target_link_directories(VWCryptoKitDoor INTERFACE ${CMAKE_Swift_IMPLICIT_LINK_DIRECTORIES})
    enable_language(OBJCXX)
    add_library(VWPairingApple STATIC
        src/App/GlassesField.mm
        src/App/MyGlasses.mm
        src/App/MyPhones.mm
        src/App/OwnStore.mm
        src/App/PairedDevice.mm
        src/App/PhoneWriting.mm
        src/Crypto/SystemCrypto.cpp
        src/Finding/Announcer.cpp
        src/Finding/DnsTask.cpp
        src/Finding/Finder.cpp
        src/Finding/HomeAddress.cpp
        src/Keeping/PairKeychain.cpp
    )
    target_compile_options(VWPairingApple PRIVATE $<$<COMPILE_LANGUAGE:OBJCXX>:-fobjc-arc>)
    # The Xcode generator ignores options for one language.
    set_target_properties(VWPairingApple PROPERTIES
        LINKER_LANGUAGE CXX XCODE_ATTRIBUTE_CLANG_ENABLE_OBJC_ARC YES)
    target_link_libraries(VWPairingApple
        PUBLIC VW::Pairing VW::Shared VWCryptoKitDoor "-framework CryptoKit"
               "-framework Foundation" "-framework Security"
        PRIVATE VW::CompilerOptions)

    if(VW_BUILD_TESTS)
        add_executable(VWPairingAppleTests
            tests/Crypto/SystemCryptoTest.cpp
            tests/Exchange/ExchangeTest.cpp
            tests/Finding/AnnouncementTest.cpp
            tests/Finding/FinderTest.cpp
            tests/Glasses/GlassesDoorTest.cpp
            tests/Keeping/PairTest.cpp
            tests/Link/HandshakeTest.cpp
            tests/Service/ServiceTest.cpp
        )
        set_target_properties(VWPairingAppleTests PROPERTIES LINKER_LANGUAGE CXX)
        target_link_libraries(VWPairingAppleTests
            PRIVATE VWPairingApple VW::CompilerOptions GTest::gtest_main)
        gtest_discover_tests(VWPairingAppleTests)
    endif()
endif()

vw_show_folders()
