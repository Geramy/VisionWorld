enable_language(OBJCXX)

include(WorldDoor)

add_library(VWClient STATIC
    src/App/ClientEngine.mm
    src/App/LemonBot.mm
    src/Options/LemonWorld.mm
    src/App/LaunchSetting.mm
    src/App/LemonBeacons.mm
    src/App/LemonMesh.mm
    src/App/WatchedSetting.mm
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
    src/Debug/PassTimes.mm
    src/Debug/PhysicsMeasure.mm
    src/Debug/PictureFile.mm
    src/Debug/MicrophoneLog.cpp
    src/Debug/ScriptedButton.mm
    src/Debug/ScriptedFlick.mm
    src/Debug/ScriptedHold.mm
    src/Debug/ScriptedMap.mm
    src/Debug/ScriptedMicrophone.mm
    src/Debug/ScriptedSpeech.mm
    src/Debug/ScriptedWalk.mm
    src/Debug/SmoothnessLog.mm
    src/Debug/MemoryUse.mm
    src/Debug/StackUse.cpp
    src/Debug/StartupLog.mm
    src/Friends/Friends.mm
    src/Groups/Groups.mm
    src/Graphics/Graphics.mm
    src/Graphics/GraphicsSettings.mm
    src/Graphics/LatePictures.cpp
    src/Hud/BrushTouch.mm
    src/Hud/ButtonPictures.mm
    src/Hud/EyeWindows.mm
    src/Hud/FlatSpaces.mm
    src/Hud/HudFit.mm
    src/Hud/HoldRingPass.mm
    src/Hud/HudClock.mm
    src/Hud/MicrophonePass.mm
    src/Hud/PlayerHud.mm
    src/Hud/MenuStripPass.mm
    src/Hud/RoundButtonPass.mm
    src/Hud/SideButtonsPass.mm
    src/Hud/SignPass.mm
    src/Import/Import.mm
    src/Import/ImportEnd.mm
    src/Import/ImportFiles.mm
    src/Import/ImportView.mm
    src/Import/PackedImport.mm
    src/Import/PreviewFile.mm
    src/Inventory/Entry.mm
    src/Inventory/Inventory.mm
    src/Inventory/InventoryView.mm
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
    src/Land/PlacedPatch.mm
    src/Land/WorldGround.mm
    src/Look/AvatarEditor.mm
    src/Look/FigureDisplay.mm
    src/Look/FigureStage.mm
    src/Look/LookState.mm
    src/Look/OwnBody.mm
    src/Look/SavedLook.mm
    src/Look/SkinChoice.mm
    src/Look/SkinPicture.mm
    src/Look/SkinShelf.mm
    src/Menu/MenuTrail.mm
    src/Menu/SideMenu.mm
    src/Menu/WindowKeeping.mm
    src/Map/MapDesk.mm
    src/Map/LargeMapPass.mm
    src/Map/MapDesk.mm
    src/Map/MapCitiesPass.mm
    src/Map/MapDiscPass.mm
    src/Map/MapPass.mm
    src/Map/MapPictures.mm
    src/Map/MapSettings.mm
    src/Map/MapSheetPass.mm
    src/Map/OverviewPass.mm
    src/Map/OwnLandPass.mm
    src/Models/ImportedModels.mm
    src/Models/ImportedSkins.mm
    src/Models/ModelPass.mm
    src/Models/ModelPicture.mm
    src/Models/ModelUpload.mm
    src/Models/PackedModel.mm
    src/Models/PackedPass.mm
    src/Models/PageBlocks.mm
    src/Models/PreviewPass.mm
    src/Models/WorldCache.mm
    src/Net/ConnectionReport.cpp
    src/Net/PathWatch.mm
    src/Net/SleepWatch.mm
    src/Net/WayBack.cpp
    src/Net/WorldConnection.cpp
    src/Options/MakeOptionPage.mm
    src/Options/Offer.mm
    src/Options/ControllerOptions.mm
    src/Options/OptionsDesk.mm
    src/Options/OptionsHelper.mm
    src/Rights/Rights.mm
    src/Scripting/ScriptEditor.mm
    src/Options/OptionsPass.mm
    src/Plates/PlateInk.mm
    src/Plates/PlatePass.mm
    src/Render/AvatarPass.mm
    src/Render/BodyWorkshop.mm
    src/Render/CloudPictures.mm
    src/Render/KeptCloudPictures.mm
    src/Render/DetailKeeper.mm
    src/Render/EdgeShadePass.mm
    src/Render/EyePicture.mm
    src/Render/GroundMask.mm
    src/Render/FrameLoop.mm
    src/Render/FrameStart.mm
    src/Render/GroundNoise.mm
    src/Render/LayerReader.mm
    src/Render/LayerState.mm
    src/Render/LoomPresenter.mm
    src/Render/MetalRtPresenter.mm
    src/Render/GazeAreas.mm
    src/Render/NamePass.mm
    src/Render/GroundTextures.mm
    src/Render/FarLandChoice.mm
    src/Render/FarLandPass.mm
    src/Render/KeptGroundPictures.mm
    src/Render/LandPass.mm
    src/Render/PeopleGroups.mm
    src/Render/PeoplePass.mm
    src/Render/PeopleShelf.mm
    src/Render/PersonReading.mm
    src/Render/PeopleSunlight.mm
    src/Render/PersonBody.mm
    src/Render/PersonModel.mm
    src/Render/PictureLibrary.mm
    src/Render/PointColors.mm
    src/Render/PipelineFactory.mm
    src/Render/ScenePasses.mm
    src/Render/FrameMemory.mm
    src/Render/SkinCanvas.mm
    src/Render/SkinRelief.mm
    src/Render/SkinTailor.mm
    src/Render/SkinWorkshop.mm
    src/Render/SkyPass.mm
    src/Render/SpeechPass.mm
    src/Render/TerrainPass.mm
    src/Render/ViewBounds.cpp
    src/Render/WaterPass.mm
    src/Render/WorldPasses.mm
    src/Render/WornBones.mm
    src/Render/Wearables.mm
    src/Render/WorldRenderer.mm
    src/Sign/PictureUpload.mm
    src/Sign/SignPainter.mm
    src/Terrain/PreviewTerrain.cpp
    src/Things/BuildChoice.mm
    src/Things/Building.mm
    src/Things/BuildPlay.mm
    src/Things/ObjectEditor.mm
    src/Things/ThingMeshes.mm
    src/Things/ThingPass.mm
    src/Things/ThingShadows.mm
    src/Things/ThrownShadows.mm
    src/View/DrawingThread.mm
    src/View/ScreenPicture.mm
    src/Voice/MicrophonePermission.mm
    src/Voice/OwnEcho.mm
    src/Voice/OwnEchoButton.mm
    src/Voice/SoundNotices.mm
    src/Voice/SoundSession.mm
    src/Voice/TalkDesk.mm
    src/Voice/TrialSpeech.mm
    src/Voice/VoiceButtons.mm
    src/Voice/VoiceDesk.mm
    src/Voice/VoiceDevice.mm
    src/Waypoints/WaypointDesk.mm
    src/Waypoints/WaypointPass.mm
    src/Waypoints/WaypointPlaces.mm
    src/Waypoints/WaypointSettings.mm
    src/Waypoints/WaypointSign.mm
    src/Weather/CloudView.mm
    src/Welcome/FirstStepsGuide.mm
)
target_include_directories(VWClient PUBLIC include)
target_compile_options(VWClient PRIVATE $<$<COMPILE_LANGUAGE:OBJCXX>:-fobjc-arc>
    # Large objects belong on the heap: a thread has little stack, and too much ends the app.
    $<$<AND:$<COMPILE_LANGUAGE:CXX,OBJCXX>,$<CONFIG:Release,RelWithDebInfo>>:-Wframe-larger-than=65536>)
# The Xcode generator ignores options for one language.
set_target_properties(VWClient PROPERTIES XCODE_ATTRIBUTE_CLANG_ENABLE_OBJC_ARC YES)
target_link_libraries(VWClient
    PUBLIC VW::ClientCore VW::LoomRender VW::ScanCore VW::Voice VWPairingApple "-framework ARKit"
           "-framework AVFAudio" "-framework CompositorServices" "-framework CoreGraphics" "-late"
           "-framework Foundation" "-framework GameController" "-framework ImageIO"
           "-framework Metal" "-framework MetalKit" "-framework Network"
           "-framework QuartzCore" "-framework UIKit"
    PRIVATE VW::CompilerOptions)

vw_add_world_door(VWClient)

# What the app then says when it asks for the camera is in VisionWorldApp.cmake.
option(VW_PERSONA_TEST "Try the video of the wearer's Persona with -PersonaTest YES. Never for players, check_app.py refuses it" OFF)
if(VW_PERSONA_TEST)
    target_sources(VWClient PRIVATE src/Persona/FaceSight.mm src/Persona/PersonaProbe.mm)
    target_link_libraries(VWClient PUBLIC "-framework AVFoundation" "-framework CoreMedia"
        "-framework CoreVideo" "-framework Vision")
endif()

# Only Xcode can build, sign and install the app itself.
if(CMAKE_GENERATOR STREQUAL "Xcode")
    include(VisionWorldApp.cmake)
endif()

vw_show_folders()
