add_library(VWDesktopLib STATIC
    src/Render/DesktopRenderer.cpp
    src/Window/DesktopWindow.cpp
)
target_include_directories(VWDesktopLib PUBLIC include)
target_link_libraries(VWDesktopLib
    PUBLIC VW::LoomRender VW::ScanCore VW::Shared
    PRIVATE VW::CompilerOptions)

if(WIN32)
    target_link_libraries(VWDesktopLib PUBLIC user32 gdi32)
elseif(UNIX AND NOT APPLE)
    find_package(X11)
    if(X11_FOUND)
        target_compile_definitions(VWDesktopLib PRIVATE VW_DESKTOP_HAS_X11=1)
        target_include_directories(VWDesktopLib PRIVATE ${X11_INCLUDE_DIR})
        target_link_libraries(VWDesktopLib PUBLIC ${X11_LIBRARIES})
    endif()
endif()

add_executable(vision_world src/main.cpp)
target_link_libraries(vision_world PRIVATE VWDesktopLib VW::CompilerOptions)
set_target_properties(vision_world PROPERTIES OUTPUT_NAME "vision_world")

if(VW_BUILD_TESTS)
    add_executable(VWDesktopTests
        tests/Render/DesktopRendererTest.cpp
    )
    target_link_libraries(VWDesktopTests PRIVATE VWDesktopLib VW::CompilerOptions GTest::gtest_main)
    gtest_discover_tests(VWDesktopTests)
endif()

include(GNUInstallDirs)
install(TARGETS vision_world RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
set(_vw_kdir "${CMAKE_SOURCE_DIR}/projects/VWLoomRender/kernels/prebuilt")
if(EXISTS "${CMAKE_SOURCE_DIR}/build/kernels/render/LoomWorldTrace.gfx1201.hsaco")
    set(_vw_kdir "${CMAKE_SOURCE_DIR}/build/kernels/render")
endif()
if(EXISTS "${_vw_kdir}")
    if(WIN32)
        install(DIRECTORY "${_vw_kdir}/"
                DESTINATION "${CMAKE_INSTALL_BINDIR}/kernels/render"
                FILES_MATCHING PATTERN "*.hsaco")
    elseif(UNIX AND NOT APPLE)
        install(DIRECTORY "${_vw_kdir}/"
                DESTINATION "${CMAKE_INSTALL_DATADIR}/visionworld/kernels/render"
                FILES_MATCHING PATTERN "*.hsaco")
    endif()
endif()
if(UNIX AND NOT APPLE)
    install(FILES resources/visionworld.desktop
            DESTINATION "${CMAKE_INSTALL_DATADIR}/applications")
endif()

vw_show_folders()
