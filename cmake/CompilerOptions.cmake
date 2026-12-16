option(VW_SANITIZE "Build with address and undefined-behaviour sanitizers" OFF)

add_library(vw_compiler_options INTERFACE)
add_library(VW::CompilerOptions ALIAS vw_compiler_options)

target_compile_features(vw_compiler_options INTERFACE cxx_std_20)
if(MSVC)
    target_compile_options(vw_compiler_options INTERFACE
        /W3 /permissive- /EHsc /Zc:__cplusplus /bigobj)
    target_compile_definitions(vw_compiler_options INTERFACE
        WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
else()
    target_compile_options(vw_compiler_options INTERFACE
        -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wnon-virtual-dtor -Werror)
endif()

if(VW_SANITIZE)
    target_compile_options(vw_compiler_options INTERFACE
        -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
    target_link_options(vw_compiler_options INTERFACE
        $<$<NOT:$<LINK_LANGUAGE:Swift>>:-fsanitize=address,undefined>
        $<$<LINK_LANGUAGE:Swift>:-sanitize=address> $<$<LINK_LANGUAGE:Swift>:-sanitize=undefined>)
endif()
