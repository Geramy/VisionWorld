# The Lemonade Nexus SDK, as third_party/lemonade-nexus/build.sh leaves it.
add_library(VWNexusSdk INTERFACE)
add_library(VW::NexusSdk ALIAS VWNexusSdk)

file(STRINGS "${VW_NEXUS_SDK_DIR}/definitions.txt" vw_nexus_definitions)
target_compile_definitions(VWNexusSdk INTERFACE ${vw_nexus_definitions})
target_include_directories(VWNexusSdk SYSTEM INTERFACE "${VW_NEXUS_SDK_DIR}/include")

foreach(name LemonadeNexusSDK lemonade_boringtun_ffi lemonade_virtual_netstack spdlog sodium)
    list(APPEND vw_nexus_libraries "${VW_NEXUS_SDK_DIR}/lib/lib${name}.a")
endforeach()
target_link_libraries(VWNexusSdk INTERFACE ${vw_nexus_libraries})

if(APPLE)
    target_link_libraries(VWNexusSdk INTERFACE
        "${VW_NEXUS_SDK_DIR}/lib/libssl.a" "${VW_NEXUS_SDK_DIR}/lib/libcrypto.a"
        "-framework CFNetwork" "-framework CoreFoundation" "-framework Security"
        "-framework SystemConfiguration")
else()
    find_package(OpenSSL REQUIRED)
    find_package(Threads REQUIRED)
    target_link_libraries(VWNexusSdk INTERFACE
        OpenSSL::SSL OpenSSL::Crypto Threads::Threads anl ${CMAKE_DL_LIBS})
endif()
