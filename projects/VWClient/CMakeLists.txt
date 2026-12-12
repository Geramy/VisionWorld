enable_language(OBJCXX)

add_library(VWClient STATIC
    src/App/ClientEngine.mm
    src/Avatar/FigureMesh.cpp
    src/Avatar/FigureShape.cpp
    src/Debug/FrameCapture.mm
    src/Debug/FramePicture.mm
    src/Debug/ScriptedWalk.mm
    src/Input/HandReader.mm
    src/Input/HeadTracker.mm
    src/Input/PlayerControls.mm
    src/Input/StickReader.mm
    src/Net/ConnectionReport.cpp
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
)
target_include_directories(VWClient PUBLIC include)
target_compile_options(VWClient PRIVATE $<$<COMPILE_LANGUAGE:OBJCXX>:-fobjc-arc>)
target_link_libraries(VWClient
    PUBLIC VW::ClientCore "-framework ARKit" "-framework CompositorServices" "-framework CoreGraphics"
           "-framework Foundation" "-framework GameController" "-framework ImageIO" "-framework Metal"
    PRIVATE VW::CompilerOptions)

# Only Xcode can build, sign and install the app itself.
if(CMAKE_GENERATOR STREQUAL "Xcode")
    include(VisionWorldApp.cmake)
endif()
