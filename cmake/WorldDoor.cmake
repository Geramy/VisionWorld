set(VW_SERVER_ADDRESS "127.0.0.1" CACHE STRING
    "Server that the app joins, as host or host:port. Several, with commas between them, are tried in order")
set(VW_TEST_PERSON "" CACHE STRING
    "Who the player is on vw_trusting_server. Every other server sends such an app away, and Release builds ignore it")
if(VW_WORLD_DOOR STREQUAL "nexus")
    set(VW_DESK "" CACHE STRING
        "Where a new app asks to be let into the world, as host or host:8443. Empty means no server")
    set(VW_DESK_KEY "" CACHE STRING "Public key of the server, as vw_server_nexus prints it")
    set(VW_NEXUS_SERVER "" CACHE STRING "Nexus server to begin with, instead of the region's")
    set(VW_NEXUS_KEY "" CACHE STRING "Genesis key of the Nexus network, instead of asking for it")
endif()

# Gives a library of an app the way to the world that VW_WORLD_DOOR names.
function(vw_add_world_door target)
    set(client "${PROJECT_SOURCE_DIR}/projects/VWClient/src")
    # Release builds are for players, who never choose a server.
    target_compile_definitions(${target} PRIVATE
        VW_SERVER_ADDRESS="${VW_SERVER_ADDRESS}" $<$<NOT:$<CONFIG:Release>>:VW_DEVELOPMENT>
        VW_TEST_PERSON="$<$<NOT:$<CONFIG:Release>>:${VW_TEST_PERSON}>")
    if(VW_WORLD_DOOR STREQUAL "nexus")
        target_sources(${target} PRIVATE "${client}/App/NexusServerSetting.mm"
            "${client}/Net/NexusDoor.cpp")
        target_compile_definitions(${target} PRIVATE VW_WITH_NEXUS VW_DESK="${VW_DESK}"
            VW_DESK_KEY="${VW_DESK_KEY}" VW_NEXUS_SERVER="${VW_NEXUS_SERVER}"
            VW_NEXUS_KEY="${VW_NEXUS_KEY}")
        target_link_libraries(${target} PUBLIC VW::NexusNet)
    else()
        target_sources(${target} PRIVATE "${client}/App/ServerSetting.mm"
            "${client}/Net/SocketDoor.cpp")
    endif()
    if(VW_WORLD_DOOR STREQUAL "public")
        target_compile_definitions(${target} PRIVATE VW_WITH_PUBLIC_WORLD)
        target_link_libraries(${target} PUBLIC VW::PublicWorld)
    endif()
endfunction()
