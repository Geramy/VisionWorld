# The authorities that Mozilla trusts, as the curl project publishes them, under the
# Mozilla Public License 2.0. An app on visionOS or iOS cannot read the ones of the system.
# To renew them, take the newest date and checksum from https://curl.se/docs/caextract.html.
set(VW_ROOT_CERTIFICATES "${CMAKE_BINARY_DIR}/certificates/root-certificates.pem")
file(DOWNLOAD https://curl.se/ca/cacert-2026-12-03.pem "${VW_ROOT_CERTIFICATES}"
    EXPECTED_HASH SHA256=e356a5219f234da64b8589947e3a6f1ed9fc0906358c8d354d804bf3c0ff2f12
    TLS_VERIFY ON)

# Puts them into an app, and fails the build of one that comes out without them.
function(vw_add_root_certificates target)
    target_sources(${target} PRIVATE "${VW_ROOT_CERTIFICATES}")
    source_group("Resources" FILES "${VW_ROOT_CERTIFICATES}")
    set_source_files_properties("${VW_ROOT_CERTIFICATES}" TARGET_DIRECTORY ${target}
        PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    # Not VERBATIM: Xcode itself has to fill in the two folders.
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND cmp "${VW_ROOT_CERTIFICATES}"
                "$TARGET_BUILD_DIR/$UNLOCALIZED_RESOURCES_FOLDER_PATH/root-certificates.pem")
endfunction()
