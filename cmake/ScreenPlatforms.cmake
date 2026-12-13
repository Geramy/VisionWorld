# The Xcode project for the headset also builds the apps for the iPhone, the iPad and the Mac,
# so all its libraries must be able to build for each. Each app names its own platform.
set(VW_PHONE_DEPLOYMENT_TARGET 26.0 CACHE STRING "Oldest iOS that the app runs on")
set(VW_MAC_DEPLOYMENT_TARGET 26.0 CACHE STRING "Oldest macOS that the app runs on")
if(CMAKE_GENERATOR STREQUAL "Xcode" AND CMAKE_SYSTEM_NAME STREQUAL "visionOS")
    set(CMAKE_XCODE_ATTRIBUTE_IPHONEOS_DEPLOYMENT_TARGET "${VW_PHONE_DEPLOYMENT_TARGET}")
    set(CMAKE_XCODE_ATTRIBUTE_MACOSX_DEPLOYMENT_TARGET "${VW_MAC_DEPLOYMENT_TARGET}")
    set(CMAKE_XCODE_ATTRIBUTE_SUPPORTED_PLATFORMS "xros xrsimulator iphoneos iphonesimulator macosx")
endif()
