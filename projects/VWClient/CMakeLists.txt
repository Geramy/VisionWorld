enable_language(OBJCXX)

set(VW_SERVER_ADDRESS "127.0.0.1" CACHE STRING
    "Server that the app joins, as host or host:port. Several, with commas between them, are tried in order")
set(VW_TEST_PERSON "" CACHE STRING
    "Who the player is on vw_trusting_server. Every other server sends such an app away, and Release builds ignore it")

add_library(VWClient STATIC
    src/App/ClientEngine.mm
    src/App/LaunchSetting.mm
    src/App/OpenWorld.mm
    src/App/TestServer.mm
    src/App/WorldEngine.mm
    src/Avatar/FigureMesh.cpp
    src/Avatar/FigureShape.cpp
    src/Chat/Chat.mm
    src/Comfort/ComfortSettings.mm
    src/Debug/ArrivalLog.cpp
    src/Debug/FrameCapture.mm
    src/Debug/FrameMeter.mm
    src/Debug/FramePicture.mm
    src/Debug/ViewLog.mm
    src/Debug/MotionLog.mm
    src/Debug/PinchLog.mm
    src/Debug/PictureFile.mm
    src/Debug/ScriptedButton.mm
    src/Debug/ScriptedFlick.mm
    src/Debug/ScriptedHold.mm
    src/Debug/ScriptedMap.mm
    src/Debug/ScriptedSpeech.mm
    src/Debug/ScriptedWalk.mm
    src/Debug/SmoothnessLog.mm
    src/Debug/StartupLog.mm
    src/Friends/Friends.mm
    src/Groups/Groups.mm
    src/Hud/BrushTouch.mm
    src/Hud/ButtonPictures.mm
    src/Hud/EyeWindows.mm
    src/Hud/FlatSpaces.mm
    src/Hud/HudFit.mm
    src/Hud/HoldRingPass.mm
    src/Hud/HudClock.mm
    src/Hud/PlayerHud.mm
    src/Hud/SideButtonsPass.mm
    src/Hud/SignPass.mm
    src/Input/EyeLeveling.mm
    src/Input/FocusWatch.mm
    src/Input/HandReader.cpp
    src/Input/HandTracker.mm
    src/Input/HeadTracker.mm
    src/Input/PlayerControls.mm
    src/Input/StickReader.mm
    src/Land/BorderPass.mm
    src/Land/FarLandMaker.mm
    src/Land/LandLoader.mm
    src/Land/WorldGround.mm
    src/Look/AvatarEditor.mm
    src/Look/OwnBody.mm
    src/Look/SavedLook.mm
    src/Menu/MenuTrail.mm
    src/Menu/SideMenu.mm
    src/Menu/WindowKeeping.mm
    src/Map/MapDesk.mm
    src/Map/LargeMapPass.mm
    src/Map/MapDesk.mm
    src/Map/MapDiscPass.mm
    src/Map/MapPass.mm
    src/Map/MapPictures.mm
    src/Map/MapSettings.mm
    src/Map/MapSheetPass.mm
    src/Map/OverviewPass.mm
    src/Map/OwnLandPass.mm
    src/Net/ConnectionReport.cpp
    src/Net/WorldConnection.cpp
    src/Options/MakeOptionPage.mm
    src/Options/Offer.mm
    src/Options/OptionsDesk.mm
    src/Options/OptionsHelper.mm
    src/Options/OptionsPass.mm
    src/Plates/PlateInk.mm
    src/Plates/PlatePass.mm
    src/Render/AvatarPass.mm
    src/Render/CloudPictures.mm
    src/Render/EdgeShadePass.mm
    src/Render/EyePicture.mm
    src/Render/FrameLoop.mm
    src/Render/FrameStart.mm
    src/Render/GroundNoise.mm
    src/Render/LayerReader.mm
    src/Render/LayerState.mm
    src/Render/GazeAreas.mm
    src/Render/NamePass.mm
    src/Render/GroundTextures.mm
    src/Render/FarLandPass.mm
    src/Render/LandPass.mm
    src/Render/PeoplePass.mm
    src/Render/PeopleShelf.mm
    src/Render/PeopleSunlight.mm
    src/Render/PersonModel.mm
    src/Render/PictureLibrary.mm
    src/Render/PointColors.mm
    src/Render/PipelineFactory.mm
    src/Render/ScenePasses.mm
    src/Render/SceneUniformRing.mm
    src/Render/SkyPass.mm
    src/Render/SpeechPass.mm
    src/Render/TerrainPass.mm
    src/Render/ViewBounds.cpp
    src/Render/WaterPass.mm
    src/Render/WorldPasses.mm
    src/Render/WorldRenderer.mm
    src/Sign/PictureUpload.mm
    src/Sign/SignPainter.mm
    src/Terrain/PreviewTerrain.cpp
    src/Voice/SoundSession.mm
    src/Voice/TrialSpeech.mm
    src/Voice/VoiceDesk.mm
    src/Voice/VoiceDevice.mm
    src/Voice/VoiceTrialButton.mm
    src/Weather/CloudView.mm
)
target_include_directories(VWClient PUBLIC include)
# Release builds are for players, who never choose a server.
target_compile_definitions(VWClient PRIVATE
    VW_SERVER_ADDRESS="${VW_SERVER_ADDRESS}" $<$<NOT:$<CONFIG:Release>>:VW_DEVELOPMENT>
    VW_TEST_PERSON="$<$<NOT:$<CONFIG:Release>>:${VW_TEST_PERSON}>")
target_compile_options(VWClient PRIVATE $<$<COMPILE_LANGUAGE:OBJCXX>:-fobjc-arc>)
# The Xcode generator ignores options for one language.
set_target_properties(VWClient PROPERTIES XCODE_ATTRIBUTE_CLANG_ENABLE_OBJC_ARC YES)
target_link_libraries(VWClient
    PUBLIC VW::ClientCore VW::Voice "-framework ARKit" "-framework AVFAudio"
           "-framework CompositorServices" "-framework CoreGraphics" "-framework Foundation"
           "-framework GameController" "-framework ImageIO" "-framework Metal" "-framework MetalKit"
           "-framework QuartzCore" "-framework UIKit"
    PRIVATE VW::CompilerOptions)

if(VW_WORLD_DOOR STREQUAL "nexus")
    set(VW_DESK "" CACHE STRING
        "Where a new app asks to be let into the world, as host or host:8443. Empty means no server")
    set(VW_DESK_KEY "" CACHE STRING "Public key of the server, as vw_server_nexus prints it")
    set(VW_NEXUS_SERVER "" CACHE STRING "Nexus server to begin with, instead of the region's")
    set(VW_NEXUS_KEY "" CACHE STRING "Genesis key of the Nexus network, instead of asking for it")
    target_sources(VWClient PRIVATE src/App/NexusServerSetting.mm src/Net/NexusDoor.cpp)
    target_compile_definitions(VWClient PRIVATE VW_WITH_NEXUS VW_DESK="${VW_DESK}"
        VW_DESK_KEY="${VW_DESK_KEY}" VW_NEXUS_SERVER="${VW_NEXUS_SERVER}"
        VW_NEXUS_KEY="${VW_NEXUS_KEY}")
    target_link_libraries(VWClient PUBLIC VW::NexusNet)
else()
    target_sources(VWClient PRIVATE src/App/ServerSetting.mm src/Net/SocketDoor.cpp)
endif()
if(VW_WORLD_DOOR STREQUAL "public")
    target_compile_definitions(VWClient PRIVATE VW_WITH_PUBLIC_WORLD)
    target_link_libraries(VWClient PUBLIC VW::PublicWorld)
endif()

# Only Xcode can build, sign and install the app itself.
if(CMAKE_GENERATOR STREQUAL "Xcode")
    include(VisionWorldApp.cmake)
endif()

vw_show_folders()
