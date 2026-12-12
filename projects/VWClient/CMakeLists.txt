enable_language(OBJCXX)

set(VW_SERVER_ADDRESS "127.0.0.1" CACHE STRING
    "Server that the app joins, as host or host:port. Several, with commas between them, are tried in order")

add_library(VWClient STATIC
    src/App/ClientEngine.mm
    src/App/ServerSetting.mm
    src/Avatar/FigureMesh.cpp
    src/Avatar/FigureShape.cpp
    src/Debug/FrameCapture.mm
    src/Debug/FrameMeter.mm
    src/Debug/FramePicture.mm
    src/Debug/ScriptedWalk.mm
    src/Debug/StartupLog.mm
    src/Input/HandReader.mm
    src/Input/HeadTracker.mm
    src/Input/PlayerControls.mm
    src/Input/StickReader.mm
    src/Net/ConnectionReport.cpp
    src/Net/SocketDoor.cpp
    src/Net/WorldConnection.cpp
    src/Render/AvatarPass.mm
    src/Render/EdgeShadePass.mm
    src/Render/FrameLoop.mm
    src/Render/PipelineFactory.mm
    src/Render/SceneUniformRing.mm
    src/Render/SkyPass.mm
    src/Render/TerrainPass.mm
    src/Render/WaterPass.mm
    src/Render/WorldRenderer.mm
    src/Terrain/PreviewTerrain.cpp
    src/Weather/CloudView.mm
)
target_include_directories(VWClient PUBLIC include)
# Release builds are for players, who never choose a server.
target_compile_definitions(VWClient PRIVATE
    VW_SERVER_ADDRESS="${VW_SERVER_ADDRESS}" $<$<NOT:$<CONFIG:Release>>:VW_DEVELOPMENT>)
target_compile_options(VWClient PRIVATE $<$<COMPILE_LANGUAGE:OBJCXX>:-fobjc-arc>)
# The Xcode generator ignores options for one language.
set_target_properties(VWClient PROPERTIES XCODE_ATTRIBUTE_CLANG_ENABLE_OBJC_ARC YES)
target_link_libraries(VWClient
    PUBLIC VW::ClientCore "-framework ARKit" "-framework CompositorServices" "-framework CoreGraphics"
           "-framework Foundation" "-framework GameController" "-framework ImageIO" "-framework Metal"
           "-framework QuartzCore"
    PRIVATE VW::CompilerOptions)

# Only Xcode can build, sign and install the app itself.
if(CMAKE_GENERATOR STREQUAL "Xcode")
    include(VisionWorldApp.cmake)
endif()
