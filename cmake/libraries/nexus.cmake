# The Lemonade Nexus SDK, as third_party/lemonade-nexus/build.sh leaves it. VW_NEXUS_SDK_DIR is
# the SDK for one system, or a folder that has one for each, named as build.sh names them.
add_library(VWNexusSdk INTERFACE)
add_library(VW::NexusSdk ALIAS VWNexusSdk)

if(EXISTS "${VW_NEXUS_SDK_DIR}/definitions.txt")
    set(vw_nexus_sdk "${VW_NEXUS_SDK_DIR}")
    set(vw_nexus_any_sdk "${VW_NEXUS_SDK_DIR}")
elseif(CMAKE_GENERATOR STREQUAL "Xcode")
    # One project builds for all systems, and Xcode says for which when it builds.
    set(vw_nexus_sdk "${PROJECT_BINARY_DIR}/nexus/$(PLATFORM_NAME)")
    file(MAKE_DIRECTORY "${PROJECT_BINARY_DIR}/nexus")
    foreach(pair xros:visionos xrsimulator:visionos-simulator iphoneos:ios
                 iphonesimulator:ios-simulator macosx:macos)
        string(REPLACE ":" ";" pair "${pair}")
        list(GET pair 0 platform)
        list(GET pair 1 name)
        set(link "${PROJECT_BINARY_DIR}/nexus/${platform}")
        file(REMOVE "${link}")
        if(EXISTS "${VW_NEXUS_SDK_DIR}/${name}/definitions.txt")
            file(CREATE_LINK "${VW_NEXUS_SDK_DIR}/${name}" "${link}" SYMBOLIC)
            set(vw_nexus_any_sdk "${VW_NEXUS_SDK_DIR}/${name}")
        else()
            message(STATUS "No Nexus SDK for ${name}, so nothing here builds for it")
        endif()
    endforeach()
else()
    string(TOLOWER "${CMAKE_SYSTEM_NAME}" name)
    string(REPLACE darwin macos name "${name}")
    if(CMAKE_OSX_SYSROOT MATCHES "[Ss]imulator")
        string(APPEND name -simulator)
    endif()
    set(vw_nexus_sdk "${VW_NEXUS_SDK_DIR}/${name}")
    if(EXISTS "${vw_nexus_sdk}/definitions.txt")
        set(vw_nexus_any_sdk "${vw_nexus_sdk}")
    endif()
endif()
if(NOT vw_nexus_any_sdk)
    message(FATAL_ERROR "VW_NEXUS_SDK_DIR has no Nexus SDK: \"${VW_NEXUS_SDK_DIR}\"")
endif()

# The same for every system.
file(STRINGS "${vw_nexus_any_sdk}/definitions.txt" vw_nexus_definitions)
target_compile_definitions(VWNexusSdk INTERFACE ${vw_nexus_definitions})
target_include_directories(VWNexusSdk SYSTEM INTERFACE "${vw_nexus_sdk}/include")

foreach(name LemonadeNexusSDK lemonade_boringtun_ffi lemonade_virtual_netstack spdlog sodium)
    list(APPEND vw_nexus_libraries "${vw_nexus_sdk}/lib/lib${name}.a")
endforeach()
target_link_libraries(VWNexusSdk INTERFACE ${vw_nexus_libraries})

if(APPLE)
    target_link_libraries(VWNexusSdk INTERFACE
        "${vw_nexus_sdk}/lib/libssl.a" "${vw_nexus_sdk}/lib/libcrypto.a"
        "-framework CFNetwork" "-framework CoreFoundation" "-framework Security"
        "-framework SystemConfiguration")
else()
    find_package(OpenSSL REQUIRED)
    find_package(Threads REQUIRED)
    target_link_libraries(VWNexusSdk INTERFACE
        OpenSSL::SSL OpenSSL::Crypto Threads::Threads anl ${CMAKE_DL_LIBS})
endif()
