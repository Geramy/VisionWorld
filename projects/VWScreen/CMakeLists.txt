enable_language(OBJCXX)

include(WorldDoor)

# The world on the screen of a phone, a tablet or a computer. Everything that a headset shows
# too is drawn by the same files, which are in VWClient.
get_filename_component(client ../VWClient/src ABSOLUTE)
add_library(VWScreen STATIC
    src/App/ScreenEngine.mm
    src/Debug/ScreenCapture.mm
    src/Input/ScreenThings.cpp
    src/Visit/ScreenBody.cpp
    src/Visit/ScreenVisit.mm
    "${client}/App/LaunchSetting.mm"
    "${client}/App/WatchedSetting.mm"
    "${client}/Graphics/Graphics.mm"
    "${client}/Graphics/GraphicsSettings.mm"
    "${client}/Graphics/LatePictures.cpp"
    "${client}/App/TestServer.mm"
    "${client}/App/WorldEngine.mm"
    "${client}/App/LemonBot.mm"
    "${client}/Options/LemonWorld.mm"
    "${client}/App/LemonMesh.mm"
    "${client}/App/LemonBeacons.mm"
    "${client}/Avatar/FigureMesh.cpp"
    "${client}/Avatar/FigureShape.cpp"
    "${client}/Comfort/ComfortSettings.mm"
    "${client}/Chat/Chat.mm"
    "${client}/Debug/ArrivalLog.cpp"
    "${client}/Debug/PassTimes.mm"
    "${client}/Debug/PictureFile.mm"
    "${client}/Debug/MicrophoneLog.cpp"
    "${client}/Debug/ScriptedMicrophone.mm"
    "${client}/Debug/ScriptedSpeech.mm"
    "${client}/Debug/SmoothnessLog.mm"
    "${client}/Debug/MemoryUse.mm"
    "${client}/Debug/StackUse.cpp"
    "${client}/Debug/StartupLog.mm"
    "${client}/Friends/Friends.mm"
    "${client}/Groups/Groups.mm"
    "${client}/Hud/BrushMac.mm"
    "${client}/Hud/BrushTouch.mm"
    "${client}/Hud/ButtonPictures.mm"
    "${client}/Hud/FlatSpaces.mm"
    "${client}/Hud/HoldRingPass.mm"
    "${client}/Hud/HudClock.mm"
    "${client}/Hud/MicrophonePass.mm"
    "${client}/Hud/PlayerHud.mm"
    "${client}/Hud/MenuStripPass.mm"
    "${client}/Hud/RoundButtonPass.mm"
    "${client}/Hud/SideButtonsPass.mm"
    "${client}/Hud/SignPass.mm"
    "${client}/Input/EyeLeveling.mm"
    "${client}/Input/HandReader.cpp"
    "${client}/Input/StickReader.mm"
    "${client}/Import/Import.mm"
    "${client}/Import/ImportEnd.mm"
    "${client}/Import/ImportFiles.mm"
    "${client}/Import/ImportView.mm"
    "${client}/Import/PackedImport.mm"
    "${client}/Import/PreviewFile.mm"
    "${client}/Inventory/Entry.mm"
    "${client}/Inventory/Inventory.mm"
    "${client}/Inventory/InventoryView.mm"
    "${client}/Land/BorderPass.mm"
    "${client}/Land/FarLandMaker.mm"
    "${client}/Land/LandLoader.mm"
    "${client}/Land/PlacedPatch.mm"
    "${client}/Land/WorldGround.mm"
    "${client}/Look/AvatarEditor.mm"
    "${client}/Look/FigureDisplay.mm"
    "${client}/Look/FigureStage.mm"
    "${client}/Look/LookState.mm"
    "${client}/Look/SavedLook.mm"
    "${client}/Look/SkinChoice.mm"
    "${client}/Look/SkinPicture.mm"
    "${client}/Look/SkinShelf.mm"
    "${client}/Map/LargeMapPass.mm"
    "${client}/Map/MapCitiesPass.mm"
    "${client}/Map/MapDesk.mm"
    "${client}/Map/MapDiscPass.mm"
    "${client}/Map/MapPass.mm"
    "${client}/Map/MapPictures.mm"
    "${client}/Map/MapSettings.mm"
    "${client}/Map/MapSheetPass.mm"
    "${client}/Map/OverviewPass.mm"
    "${client}/Map/OwnLandPass.mm"
    "${client}/Menu/MenuTrail.mm"
    "${client}/Menu/SideMenu.mm"
    "${client}/Models/ImportedModels.mm"
    "${client}/Models/ImportedSkins.mm"
    "${client}/Models/ModelPass.mm"
    "${client}/Models/ModelPicture.mm"
    "${client}/Models/ModelUpload.mm"
    "${client}/Models/PackedModel.mm"
    "${client}/Models/PackedPass.mm"
    "${client}/Models/PageBlocks.mm"
    "${client}/Models/PreviewPass.mm"
    "${client}/Models/WorldCache.mm"
    "${client}/Net/ConnectionReport.cpp"
    "${client}/Net/PathWatch.mm"
    "${client}/Net/SleepWatch.mm"
    "${client}/Net/WayBack.cpp"
    "${client}/Net/WorldConnection.cpp"
    "${client}/Options/MakeOptionPage.mm"
    "${client}/Options/Offer.mm"
    "${client}/Options/ControllerOptions.mm"
    "${client}/Options/OptionsDesk.mm"
    "${client}/Options/OptionsHelper.mm"
    "${client}/Rights/Rights.mm"
    "${client}/Scripting/ScriptEditor.mm"
    "${client}/Things/ObjectEditor.mm"
    "${client}/Options/OptionsPass.mm"
    "${client}/Plates/PlateInk.mm"
    "${client}/Plates/PlatePass.mm"
    "${client}/Render/AvatarPass.mm"
    "${client}/Render/BodyWorkshop.mm"
    "${client}/Render/CloudPictures.mm"
    "${client}/Render/KeptCloudPictures.mm"
    "${client}/Render/EdgeShadePass.mm"
    "${client}/Render/EyePicture.mm"
    "${client}/Render/GroundMask.mm"
    "${client}/Render/GroundNoise.mm"
    "${client}/Render/GroundTextures.mm"
    "${client}/Render/FarLandChoice.mm"
    "${client}/Render/FarLandPass.mm"
    "${client}/Render/KeptGroundPictures.mm"
    "${client}/Render/LandPass.mm"
    "${client}/Render/LoomPresenter.mm"
    "${client}/Render/MetalRtPresenter.mm"
    "${client}/Render/NamePass.mm"
    "${client}/Render/PeopleGroups.mm"
    "${client}/Render/PeoplePass.mm"
    "${client}/Render/PeopleShelf.mm"
    "${client}/Render/PersonReading.mm"
    "${client}/Render/PeopleSunlight.mm"
    "${client}/Render/PersonBody.mm"
    "${client}/Render/PersonModel.mm"
    "${client}/Render/PictureLibrary.mm"
    "${client}/Render/PipelineFactory.mm"
    "${client}/Render/PointColors.mm"
    "${client}/Render/ScenePasses.mm"
    "${client}/Render/FrameMemory.mm"
    "${client}/Render/SkinCanvas.mm"
    "${client}/Render/SkinRelief.mm"
    "${client}/Render/SkinTailor.mm"
    "${client}/Render/SkinWorkshop.mm"
    "${client}/Render/SkyPass.mm"
    "${client}/Render/SpeechPass.mm"
    "${client}/Render/TerrainPass.mm"
    "${client}/Render/ViewBounds.cpp"
    "${client}/Render/WaterPass.mm"
    "${client}/Render/WorldPasses.mm"
    "${client}/Render/WornBones.mm"
    "${client}/Render/Wearables.mm"
    "${client}/Sign/PictureUpload.mm"
    "${client}/Sign/SignPainter.mm"
    "${client}/Terrain/PreviewTerrain.cpp"
    "${client}/Things/BuildChoice.mm"
    "${client}/Things/Building.mm"
    "${client}/Things/BuildPlay.mm"
    "${client}/Things/ThingMeshes.mm"
    "${client}/Things/ThingPass.mm"
    "${client}/Things/ThingShadows.mm"
    "${client}/Things/ThrownShadows.mm"
    "${client}/View/DrawingThread.mm"
    "${client}/View/ScreenPicture.mm"
    "${client}/Voice/MicrophonePermission.mm"
    "${client}/Voice/OwnEcho.mm"
    "${client}/Voice/OwnEchoButton.mm"
    "${client}/Voice/SoundNotices.mm"
    "${client}/Voice/SoundSession.mm"
    "${client}/Voice/TalkDesk.mm"
    "${client}/Voice/TrialSpeech.mm"
    "${client}/Voice/VoiceButtons.mm"
    "${client}/Voice/VoiceDesk.mm"
    "${client}/Voice/VoiceDevice.mm"
    "${client}/Waypoints/WaypointDesk.mm"
    "${client}/Waypoints/WaypointPass.mm"
    "${client}/Waypoints/WaypointPlaces.mm"
    "${client}/Waypoints/WaypointSettings.mm"
    "${client}/Waypoints/WaypointSign.mm"
    "${client}/Weather/CloudView.mm"
    "${client}/Welcome/FirstStepsGuide.mm"
)
target_include_directories(VWScreen PUBLIC include "${client}/../include")
target_compile_options(VWScreen PRIVATE $<$<COMPILE_LANGUAGE:OBJCXX>:-fobjc-arc>
    $<$<AND:$<COMPILE_LANGUAGE:CXX,OBJCXX>,$<CONFIG:Release,RelWithDebInfo>>:-Wframe-larger-than=65536>)
# The Xcode generator ignores options for one language.
set_target_properties(VWScreen PROPERTIES XCODE_ATTRIBUTE_CLANG_ENABLE_OBJC_ARC YES)
target_link_libraries(VWScreen
    PUBLIC VW::ClientCore VW::LoomRender VW::ScanCore VW::Voice "-framework AVFAudio" "-framework CoreGraphics"
           "-framework CoreText" "-framework Foundation" "-framework GameController"
           "-framework ImageIO" "-late" "-framework Metal" "-framework MetalKit" "-framework Network"
           "-framework QuartzCore"
    PRIVATE VW::CompilerOptions)
# A single SDK is the headset's, and these apps then stay on the home network.
if(CMAKE_GENERATOR STREQUAL "Xcode" AND EXISTS "${VW_NEXUS_SDK_DIR}/definitions.txt")
    set(VW_WORLD_DOOR home)
endif()
vw_add_world_door(VWScreen)

vw_show_folders()
get_target_property(shared_sources VWScreen SOURCES)
list(FILTER shared_sources INCLUDE REGEX "^${client}/")
source_group(TREE "${client}" PREFIX "All devices" FILES ${shared_sources})

# Parts of the apps that can be tested on this Mac.
if(VW_BUILD_TESTS AND NOT CMAKE_GENERATOR STREQUAL "Xcode")
    enable_language(Swift)
    add_executable(VWLemonSelectionTest ../VWClient/tests/Lemonade/Selection.swift
        "${client}/Lemonade/Lemonade.swift" "${client}/Lemonade/LemonNetwork.swift"
        "${client}/Lemonade/LemonMachines.swift" "${client}/LemonBot/LemonWorldTool.swift"
        "${client}/LemonBot/LemonInferenceProfile.swift")
    target_compile_options(VWLemonSelectionTest PRIVATE -parse-as-library -import-objc-header
        "${client}/../include/VWClient/App/LemonMesh.h")
    target_link_libraries(VWLemonSelectionTest PRIVATE VWScreen)
    add_test(NAME LemonSelectionTest COMMAND VWLemonSelectionTest)
    add_executable(VWLemonConversationTest tests/LemonBot/LemonConversationTest.swift tests/LemonBot/LemonSceneReplies.swift
        "${client}/LemonBot/LemonConversation.swift" "${client}/LemonBot/LemonMemory.swift"
        "${client}/LemonBot/LemonWorldTool.swift" "${client}/LemonBot/LemonWorldTurn.swift" "${client}/LemonBot/LemonPlaceTurn.swift"
        "${client}/LemonBot/LemonInferenceProfile.swift" "${client}/LemonBot/LemonTurnIntent.swift" "${client}/LemonBot/LemonWorldReference.swift"
        "${client}/LemonBot/LemonTranscriptionMode.swift" "${client}/LemonBot/LemonDeviceTranscription.swift")
    target_compile_options(VWLemonConversationTest PRIVATE -parse-as-library)
    add_test(NAME LemonConversationTest COMMAND VWLemonConversationTest)
    add_executable(VWLemonTranscriptionTest tests/LemonBot/LemonTranscriptionTest.swift
        "${client}/LemonBot/LemonTranscriptionMode.swift" "${client}/LemonBot/LemonPrivateWave.swift")
    target_compile_options(VWLemonTranscriptionTest PRIVATE -parse-as-library)
    add_test(NAME LemonTranscriptionTest COMMAND VWLemonTranscriptionTest)
    add_executable(VWLemonInferenceProfileTest tests/LemonBot/LemonInferenceProfileTest.swift
        "${client}/LemonBot/LemonInferenceProfile.swift" "${client}/LemonBot/LemonTurnIntent.swift" "${client}/LemonBot/LemonWorldReference.swift"
        "${client}/LemonBot/LemonWorldTool.swift" "${client}/LemonBot/LemonPlaceTurn.swift")
    target_compile_options(VWLemonInferenceProfileTest PRIVATE -parse-as-library
        $<$<NOT:$<CONFIG:Release>>:-DVW_DEVELOPMENT>)
    add_test(NAME LemonInferenceProfileTest COMMAND VWLemonInferenceProfileTest)
    add_executable(VWLemonWorldToolTest tests/LemonBot/LemonWorldToolTest.swift "${client}/LemonBot/LemonWorldTool.swift")
    target_compile_options(VWLemonWorldToolTest PRIVATE -parse-as-library)
    add_test(NAME LemonWorldToolTest COMMAND VWLemonWorldToolTest)
    if(NOT CMAKE_BUILD_TYPE STREQUAL "Release")
        add_executable(VWLemonDevelopmentTraceTest tests/LemonBot/LemonDevelopmentTraceTest.swift
            "${client}/LemonBot/LemonDevelopmentTrace.swift")
        target_compile_options(VWLemonDevelopmentTraceTest PRIVATE -parse-as-library -D VW_DEVELOPMENT)
        add_test(NAME LemonDevelopmentTraceTest COMMAND VWLemonDevelopmentTraceTest)
        add_executable(VWLemonDevelopmentMessageTest tests/LemonBot/LemonDevelopmentMessageTest.swift
            "${client}/LemonBot/LemonDevelopmentMessage.swift")
        target_compile_options(VWLemonDevelopmentMessageTest PRIVATE -parse-as-library -D VW_DEVELOPMENT)
        add_test(NAME LemonDevelopmentMessageTest COMMAND VWLemonDevelopmentMessageTest)
    endif()
    add_executable(VWLemonMemoryTest tests/LemonBot/LemonMemoryTest.swift "${client}/LemonBot/LemonMemory.swift")
    target_compile_options(VWLemonMemoryTest PRIVATE -parse-as-library)
    add_test(NAME LemonMemoryTest COMMAND VWLemonMemoryTest)
    add_executable(VWWelcomeTest
        tests/Welcome/WelcomeModelTest.swift "${client}/Welcome/WelcomeModel.swift")
    target_compile_options(VWWelcomeTest PRIVATE -parse-as-library)
    add_test(NAME WelcomeModelTest COMMAND VWWelcomeTest)

    add_executable(VWScriptFileImportTest
        ../VWClient/tests/Scripting/ScriptFileImportTest.swift
        "${client}/Pages/ScriptFileImport.swift")
    target_compile_options(VWScriptFileImportTest PRIVATE -parse-as-library)
    add_test(NAME ScriptFileImportTest COMMAND VWScriptFileImportTest)

    add_executable(VWControllerButtonsTest tests/Input/ControllerButtonsTest.swift
        "${client}/Menu/ControllerMenuButton.swift" "${client}/Voice/MicrophoneKeys.swift")
    target_compile_options(VWControllerButtonsTest PRIVATE -parse-as-library)
    target_link_libraries(VWControllerButtonsTest PRIVATE "-framework GameController")
    add_test(NAME ControllerButtonsTest COMMAND VWControllerButtonsTest)

    add_executable(VWControllerMenuViewTest tests/Input/ControllerMenuViewTest.swift
        "${client}/Menu/ControllerMenuButton.swift" "${client}/Menu/ControllerMenuNavigation.swift")
    target_compile_options(VWControllerMenuViewTest PRIVATE -parse-as-library)
    target_link_libraries(VWControllerMenuViewTest PRIVATE "-framework GameController"
        "-framework AppKit" "-framework SwiftUI")
    add_test(NAME ControllerMenuViewTest COMMAND VWControllerMenuViewTest)
    set_tests_properties(ControllerMenuViewTest PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 20)
endif()

# A whole visit without a window, with all that the Mac app does below its pages.
if(APPLE AND NOT CMAKE_GENERATOR STREQUAL "Xcode")
    file(GLOB shaders CONFIGURE_DEPENDS "${client}/*/*.metal")
    list(FILTER shaders EXCLUDE REGEX "GazeArea")
    set(objects)
    foreach(shader IN LISTS shaders)
        get_filename_component(name "${shader}" NAME_WE)
        set(object "${CMAKE_CURRENT_BINARY_DIR}/shaders/${name}.air")
        add_custom_command(OUTPUT "${object}"
            COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/shaders"
            COMMAND xcrun -sdk macosx metal -O2 -ffast-math -I "${client}/../include" -MMD -MF "${object}.d"
                    -MT "${object}" -c "${shader}" -o "${object}"
            DEPENDS "${shader}"
            DEPFILE "${object}.d"
            VERBATIM)
        list(APPEND objects "${object}")
    endforeach()
    set(library "${CMAKE_CURRENT_BINARY_DIR}/default.metallib")
    add_custom_command(OUTPUT "${library}"
        COMMAND xcrun -sdk macosx metallib ${objects} -o "${library}"
        DEPENDS ${objects}
        VERBATIM)
    add_custom_target(VWScreen-shaders DEPENDS "${library}")

    add_executable(vw_visit
        src/Measure/ClothesCheck.mm src/Measure/MetalList.mm src/Measure/PicturesCheck.mm src/Measure/UnseenVisit.mm
        src/Measure/VisitMain.mm
        ../VWFrameTimes/src/Debug/StartupLog.mm)
    add_dependencies(vw_visit VWScreen-shaders)
    target_compile_options(vw_visit PRIVATE -fobjc-arc)
    target_compile_definitions(vw_visit PRIVATE VW_SHADERS="${library}")
    target_link_libraries(vw_visit PRIVATE VWScreen VW::CompilerOptions "-framework AppKit")
    # Beside the program, as the app has them.
    include(PeopleFolder)
    vw_find_people(people)
    file(GLOB textures CONFIGURE_DEPENDS "${client}/../resources/textures/*.ktx")
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/people")
    foreach(file IN LISTS people textures)
        get_filename_component(name "${file}" NAME)
        if(file IN_LIST people)
            set(name "people/${name}")
        endif()
        file(CREATE_LINK "${file}" "${CMAKE_CURRENT_BINARY_DIR}/${name}" SYMBOLIC)
    endforeach()
    file(CREATE_LINK "${client}/../resources/skins" "${CMAKE_CURRENT_BINARY_DIR}/skins" SYMBOLIC)
    if(VW_BUILD_TESTS)
        add_test(NAME Screen.ClothesWhenWorn COMMAND vw_visit -CheckClothes YES)
        set_tests_properties(Screen.ClothesWhenWorn PROPERTIES SKIP_RETURN_CODE 77)
        add_test(NAME Screen.PicturesThatGo COMMAND vw_visit -CheckPictures YES)
    endif()
endif()
