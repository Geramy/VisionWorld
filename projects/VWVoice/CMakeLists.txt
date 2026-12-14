add_library(VWVoice
    src/Codec/VoiceDecoder.cpp
    src/Codec/VoiceEncoder.cpp
    src/Exchange/PoseExchange.cpp
    src/Microphone/MicrophoneSwitch.cpp
    src/People/Conversation.cpp
    src/People/HeardPlaces.cpp
    src/People/Speaker.cpp
    src/Playout/ArrivalSpread.cpp
    src/Playout/JitterBuffer.cpp
    src/Trial/SpokenSentence.cpp
    src/Trial/TrialPartner.cpp
    src/Trial/VoiceTrial.cpp
)
add_library(VW::Voice ALIAS VWVoice)
target_include_directories(VWVoice PUBLIC include)
target_link_libraries(VWVoice PUBLIC VW::ClientCore PRIVATE Opus::opus VW::CompilerOptions)

if(VW_BUILD_TESTS)
    add_executable(VWVoiceTests
        tests/Codec/VoiceCodecTest.cpp
        tests/Exchange/RateChangerTest.cpp
        tests/Exchange/PoseExchangeTest.cpp
        tests/Exchange/VoiceExchangeTest.cpp
        tests/Microphone/PrivateMicrophoneTest.cpp
        tests/Microphone/MicrophoneSwitchTest.cpp
        tests/Microphone/SoundKeeperTest.cpp
        tests/People/BadConnectionTest.cpp
        tests/People/ConversationTest.cpp
        tests/People/EarshotTest.cpp
        tests/People/HeardPlacesTest.cpp
        tests/Playout/JitterBufferTest.cpp
        tests/Trial/SpokenSentenceTest.cpp
        tests/Trial/VoiceTrialTest.cpp
    )
    target_link_libraries(VWVoiceTests PRIVATE VW::Voice VW::CompilerOptions GTest::gtest_main)
    gtest_discover_tests(VWVoiceTests)
endif()

vw_show_folders()
