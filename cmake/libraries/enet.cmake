include(FetchContent)

# The sources come without this project's warnings. Its own CMake file asks for a
# CMake version that current releases refuse, so the library is listed here.
FetchContent_Declare(
    enet
    GIT_REPOSITORY https://github.com/lsalzman/enet.git
    GIT_TAG        2662c0de09e36f2a2030ccc2c528a3e4c9e8138a  # v1.3.18
    SOURCE_SUBDIR  not-used
)
FetchContent_MakeAvailable(enet)

add_library(vw_enet STATIC
    ${enet_SOURCE_DIR}/callbacks.c
    ${enet_SOURCE_DIR}/compress.c
    ${enet_SOURCE_DIR}/host.c
    ${enet_SOURCE_DIR}/list.c
    ${enet_SOURCE_DIR}/packet.c
    ${enet_SOURCE_DIR}/peer.c
    ${enet_SOURCE_DIR}/protocol.c
    ${enet_SOURCE_DIR}/unix.c
)
target_include_directories(vw_enet SYSTEM PUBLIC ${enet_SOURCE_DIR}/include)
target_compile_definitions(vw_enet PRIVATE HAS_FCNTL HAS_POLL HAS_SOCKLEN_T HAS_MSGHDR_FLAGS
                                           HAS_INET_NTOP HAS_INET_PTON HAS_GETADDRINFO
                                           HAS_GETNAMEINFO)
add_library(VW::ENet ALIAS vw_enet)
