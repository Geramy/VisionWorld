set(VW_APP_RESOURCES "${PROJECT_SOURCE_DIR}/projects/VWClient/resources")
set(VW_BUILD_NUMBER "" CACHE STRING
    "Tells two uploads of one version apart and only ever rises. Empty counts the commits")

function(vw_find_build_number result)
    set(number "${VW_BUILD_NUMBER}")
    if(NOT number)
        execute_process(COMMAND git rev-list --count HEAD
            WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
            OUTPUT_VARIABLE number OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    endif()
    if(NOT number MATCHES "^[0-9]+(\\.[0-9]+)*$")
        set(number 1)
    endif()
    set(${result} "${number}" PARENT_SCOPE)
endfunction()

# Says what the server of the world keeps about people, in Apple's words. Without a world to go
# to, nothing leaves the device.
set(VW_COLLECTED "${PROJECT_SOURCE_DIR}/tools/deploy/collected.json")
function(vw_make_privacy_file file)
    set(collected)
    if(NOT VW_WORLD_DOOR STREQUAL "home")
        file(READ "${VW_COLLECTED}" kinds)
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${VW_COLLECTED}")
        string(JSON count LENGTH "${kinds}")
        math(EXPR last "${count} - 1")
        foreach(i RANGE ${last})
            string(JSON type GET "${kinds}" ${i} type)
            string(APPEND collected "
        <dict>
            <key>NSPrivacyCollectedDataType</key>
            <string>NSPrivacyCollectedDataType${type}</string>
            <key>NSPrivacyCollectedDataTypeLinked</key>
            <true/>
            <key>NSPrivacyCollectedDataTypeTracking</key>
            <false/>
            <key>NSPrivacyCollectedDataTypePurposes</key>
            <array>
                <string>NSPrivacyCollectedDataTypePurposeAppFunctionality</string>
            </array>
        </dict>")
        endforeach()
    endif()
    configure_file("${VW_APP_RESOURCES}/PrivacyInfo.xcprivacy.in" "${file}")
endfunction()

# What the App Store and the home screen ask of every app of this project. Xcode adds the
# INFOPLIST_KEY settings to the app's own Info.plist.
function(vw_prepare_for_store target)
    # tools/icon/draw_icon.py draws the icon for all systems.
    set(privacy "${CMAKE_CURRENT_BINARY_DIR}/PrivacyInfo.xcprivacy")
    vw_make_privacy_file("${privacy}")
    set(resources "${VW_APP_RESOURCES}/Assets.xcassets" "${privacy}")
    target_sources(${target} PRIVATE ${resources})
    source_group("Resources" FILES ${resources})
    set_source_files_properties(${resources} TARGET_DIRECTORY ${target}
        PROPERTIES MACOSX_PACKAGE_LOCATION Resources)

    vw_find_build_number(number)
    # Nexus brings OpenSSL, libsodium and a tunnel of its own. What the system brings,
    # such as CryptoKit, does not count.
    if(VW_WORLD_DOOR STREQUAL "nexus")
        include(RootCertificates)
        vw_add_root_certificates(${target})
        set(has_own_encryption YES)
    else()
        set(has_own_encryption NO)
    endif()
    set_target_properties(${target} PROPERTIES
        XCODE_ATTRIBUTE_ASSETCATALOG_COMPILER_APPICON_NAME AppIcon
        XCODE_ATTRIBUTE_CURRENT_PROJECT_VERSION "${number}"
        XCODE_ATTRIBUTE_GENERATE_INFOPLIST_FILE YES
        XCODE_ATTRIBUTE_INFOPLIST_KEY_CFBundleDisplayName "Nexus Vision World"
        XCODE_ATTRIBUTE_INFOPLIST_KEY_ITSAppUsesNonExemptEncryption ${has_own_encryption}
        XCODE_ATTRIBUTE_INFOPLIST_KEY_LSApplicationCategoryType public.app-category.games
        XCODE_ATTRIBUTE_INSTALL_PATH "$(LOCAL_APPS_DIR)"
        XCODE_ATTRIBUTE_MARKETING_VERSION "${PROJECT_VERSION}"
        XCODE_ATTRIBUTE_SKIP_INSTALL NO)
endfunction()
