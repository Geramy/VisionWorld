enable_language(OBJCXX)

# Draws the app's world on a Mac, without a headset, to measure what it costs.
set(client "${CMAKE_CURRENT_SOURCE_DIR}/../VWClient")
set(shaders Render/Avatar Render/CloudNoise Render/EdgeShade Render/FarLand Render/GazeAreas Render/GroundNoise
    Render/KeepClouds Render/KeepGround
    Render/Painted Render/People Render/PeopleAfar Render/PeopleCloseUp Render/Plate Render/PointColors Render/SkinCanvas Render/SkinRelief Render/Sky Render/Terrain Render/Water Land/Border Hud/HoldRing
    Hud/Sign Map/Map Map/MapLand Map/MapCities Map/OwnLand Hud/MenuStrip Hud/RoundButton Options/Options Models/Model Models/Packed Things/Thing Things/ThingShadow
    Waypoints/Waypoint)

# world.metallib holds the app's shaders. measured.metallib holds those of the build that a
# headset has measured, and must never change.
function(add_shaders name folder)
    set(objects)
    foreach(shader IN LISTS ARGN)
        get_filename_component(file "${shader}" NAME)
        set(object "${CMAKE_CURRENT_BINARY_DIR}/${name}-${file}.air")
        add_custom_command(OUTPUT "${object}"
            COMMAND xcrun -sdk macosx metal -O2 -ffast-math -I "${client}/include" ${${name}_flags}
                    -MMD -MF "${object}.d" -MT "${object}"
                    -c "${folder}/${shader}.metal" -o "${object}"
            DEPENDS "${folder}/${shader}.metal"
            DEPFILE "${object}.d"
            VERBATIM)
        list(APPEND objects "${object}")
    endforeach()
    set(library "${CMAKE_CURRENT_BINARY_DIR}/${name}.metallib")
    add_custom_command(OUTPUT "${library}"
        COMMAND xcrun -sdk macosx metallib ${objects} -o "${library}"
        DEPENDS ${objects}
        VERBATIM)
    add_custom_target(VWFrameTimes-${name} DEPENDS "${library}")
endfunction()
add_shaders(world "${client}/src" ${shaders})
# Places that only that build has; see MeasuredPicture.
set(measured_flags -DVWTextureIndexGroundColor=0 -DVWTextureIndexGroundSlope=1)
add_shaders(measured "${CMAKE_CURRENT_SOURCE_DIR}/src/Measured" Sky Terrain Water)

add_executable(vw_frame_times src/main.mm src/Check/CloudCheck.mm src/Check/GlassesPlay.mm src/Check/GroundCheck.mm src/Check/GroundShadowCheck.mm src/Check/LineCheck.mm src/Check/MeasuredPicture.mm src/Check/MemoryCheck.mm src/Check/PaceCheck.mm
    src/Check/ShadowCheck.mm src/Check/SkyCheck.mm src/Check/StandInGlasses.mm src/Check/WornCheck.mm
    src/Debug/StartupLog.mm src/Race/ShaderRace.mm src/Work/CountedCommands.mm src/Work/Instructions.cpp src/Work/RouteWork.mm
    src/Graphics/StepTimes.mm
    src/Shaders/BookOfAll.mm src/Shaders/CommandRecorder.mm src/Shaders/PipelineBook.mm src/Shaders/RecordedCall.mm src/Shaders/Replay.mm src/Shaders/ShaderReport.mm
    src/Shaders/ShaderFacts.mm src/Shaders/ShaderTimes.mm
    src/Models/ModelCase.cpp src/Models/ModelTimes.mm src/Models/PageShelf.mm src/Models/SampleModel.cpp
    "${client}/src/Avatar/FigureMesh.cpp"
    "${client}/src/Avatar/FigureShape.cpp"
    "${client}/src/App/WatchedSetting.mm"
    "${client}/src/Comfort/ComfortSettings.mm"
    "${client}/src/Graphics/GraphicsSettings.mm"
    "${client}/src/Hud/HoldRingPass.mm"
    "${client}/src/Hud/PlayerHud.mm"
    "${client}/src/Hud/SignPass.mm"
    "${client}/src/Land/BorderPass.mm"
    "${client}/src/Land/FarLandMaker.mm"
    "${client}/src/Land/PlacedPatch.mm"
    "${client}/src/Land/WorldGround.mm"
    "${client}/src/Look/SavedLook.mm"
    "${client}/src/Look/SkinPicture.mm"
    "${client}/src/Look/SkinShelf.mm"
    "${client}/src/Map/LargeMapPass.mm"
    "${client}/src/Map/MapCitiesPass.mm"
    "${client}/src/Map/MapDiscPass.mm"
    "${client}/src/Map/MapPass.mm"
    "${client}/src/Map/MapPictures.mm"
    "${client}/src/Map/MapSettings.mm"
    "${client}/src/Map/MapSheetPass.mm"
    "${client}/src/Map/OverviewPass.mm"
    "${client}/src/Map/OwnLandPass.mm"
    "${client}/src/Models/ImportedModels.mm"
    "${client}/src/Models/ImportedSkins.mm"
    "${client}/src/Models/ModelPass.mm"
    "${client}/src/Models/ModelPicture.mm"
    "${client}/src/Models/PackedModel.mm"
    "${client}/src/Models/PackedPass.mm"
    "${client}/src/Models/PageBlocks.mm"
    "${client}/src/Models/PreviewPass.mm"
    "${client}/src/Models/WorldCache.mm"
    "${client}/src/Performance/EyeTargets.mm"
    "${client}/src/Performance/HeadsetEyes.mm"
    "${client}/src/Performance/RouteHud.mm"
    "${client}/src/Performance/RouteLand.mm"
    "${client}/src/Performance/RoutePicture.mm"
    "${client}/src/Performance/RouteSigns.mm"
    "${client}/src/Performance/RouteTimer.mm"
    "${client}/src/Performance/RouteTown.mm"
    "${client}/src/Performance/RouteView.mm"
    "${client}/src/Plates/PlateInk.mm"
    "${client}/src/Plates/PlatePass.mm"
    "${client}/src/Render/AvatarPass.mm"
    "${client}/src/Render/BodyWorkshop.mm"
    "${client}/src/Render/CloudPictures.mm"
    "${client}/src/Render/KeptCloudPictures.mm"
    "${client}/src/Render/EdgeShadePass.mm"
    "${client}/src/Render/GroundMask.mm"
    "${client}/src/Render/GroundNoise.mm"
    "${client}/src/Render/GroundTextures.mm"
    "${client}/src/Render/FarLandChoice.mm"
    "${client}/src/Render/FarLandPass.mm"
    "${client}/src/Render/FrameMemory.mm"
    "${client}/src/Render/KeptGroundPictures.mm"
    "${client}/src/Render/LandPass.mm"
    "${client}/src/Render/NamePass.mm"
    "${client}/src/Render/PeoplePass.mm"
    "${client}/src/Render/PeopleShelf.mm"
    "${client}/src/Render/PeopleStore.mm"
    "${client}/src/Render/PeopleStoreReading.mm"
    "${client}/src/Render/PersonReading.mm"
    "${client}/src/Render/PeopleSunlight.mm"
    "${client}/src/Render/PersonBody.mm"
    "${client}/src/Render/WornBones.mm"
    "${client}/src/Render/Wearables.mm"
    "${client}/src/Render/PersonModel.mm"
    "${client}/src/Render/PictureLibrary.mm"
    "${client}/src/Render/PointColors.mm"
    "${client}/src/Render/PipelineFactory.mm"
    "${client}/src/Render/ScenePasses.mm"
    "${client}/src/Render/SkinCanvas.mm"
    "${client}/src/Render/SkinRelief.mm"
    "${client}/src/Render/SkinTailor.mm"
    "${client}/src/Render/SkinWorkshop.mm"
    "${client}/src/Render/SkyPass.mm"
    "${client}/src/Render/SpeechPass.mm"
    "${client}/src/Render/TerrainPass.mm"
    "${client}/src/Render/ViewBounds.cpp"
    "${client}/src/Render/WaterPass.mm"
    "${client}/src/Sign/PictureUpload.mm"
    "${client}/src/Terrain/PreviewTerrain.cpp"
    "${client}/src/Things/ThingMeshes.mm"
    "${client}/src/Things/ThingPass.mm"
    "${client}/src/Things/ThingShadows.mm"
    "${client}/src/Things/ThrownShadows.mm"
    "${client}/src/Waypoints/WaypointPass.mm"
)
add_dependencies(vw_frame_times VWFrameTimes-world VWFrameTimes-measured)
target_include_directories(vw_frame_times PRIVATE include "${client}/include")
target_compile_options(vw_frame_times PRIVATE -fobjc-arc)
target_compile_definitions(vw_frame_times PRIVATE
    VW_MEASURED="${CMAKE_CURRENT_BINARY_DIR}/measured.metallib"
    VW_GROUND="${client}/resources/textures"
    VW_MEASURED_GROUND="${CMAKE_CURRENT_SOURCE_DIR}/src/Measured")
target_link_libraries(vw_frame_times PRIVATE VW::ClientCore VW::ScanCore VW::CompilerOptions
    "-late" "-framework CompositorServices" "-framework CoreGraphics" "-framework CoreText" "-framework Foundation"
    "-framework ImageIO" "-framework Metal" "-framework MetalKit" "-framework QuartzCore"
    "-framework UniformTypeIdentifiers")

# Draws fixed heavy loads with the same code; see tools/performance/heavy_loads.py.
get_target_property(drawing vw_frame_times SOURCES)
list(REMOVE_ITEM drawing src/main.mm)
add_executable(vw_heavy_loads ${drawing} src/Heavy/HeavyLoads.mm src/Heavy/HeavyTown.mm
    src/Heavy/LeaveCheck.mm src/Heavy/ServedFiles.cpp src/Heavy/SkinCheck.mm src/Heavy/main.mm)
add_dependencies(vw_heavy_loads VWFrameTimes-world)
foreach(property INCLUDE_DIRECTORIES COMPILE_OPTIONS COMPILE_DEFINITIONS LINK_LIBRARIES)
    get_target_property(value vw_frame_times ${property})
    set_property(TARGET vw_heavy_loads PROPERTY ${property} "${value}")
endforeach()

target_link_libraries(vw_heavy_loads PRIVATE VW::Bot)
target_compile_definitions(vw_heavy_loads PRIVATE VW_SHADERS="${CMAKE_CURRENT_BINARY_DIR}/world.metallib")

# Counts what moving the world costs, with all that the apps for a screen have.
add_executable(vw_moving_work src/Moving/main.mm src/Moving/MovingWork.mm
    "${client}/src/Performance/RouteLand.mm" "${client}/src/Performance/RouteTown.mm")
add_dependencies(vw_moving_work VWFrameTimes-world)
target_include_directories(vw_moving_work PRIVATE include)
target_compile_options(vw_moving_work PRIVATE -fobjc-arc)
target_compile_definitions(vw_moving_work PRIVATE VW_SHADERS="${CMAKE_CURRENT_BINARY_DIR}/world.metallib")
target_link_libraries(vw_moving_work PRIVATE VWScreen VW::CompilerOptions "-framework AppKit")
# An app has them in its bundle, and a program without one beside itself.
file(GLOB pictures "${client}/resources/textures/*.ktx")
foreach(file IN LISTS pictures)
    get_filename_component(name "${file}" NAME)
    file(CREATE_LINK "${file}" "${CMAKE_CURRENT_BINARY_DIR}/${name}" SYMBOLIC)
endforeach()

# Where the app looks for its people; see VW_PEOPLE_DIR. Without them it draws simple figures.
include(PeopleFolder)
vw_find_people(people)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/people")
foreach(file IN LISTS people)
    get_filename_component(name "${file}" NAME)
    file(CREATE_LINK "${file}" "${CMAKE_CURRENT_BINARY_DIR}/people/${name}" SYMBOLIC)
endforeach()

find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_test(NAME Performance.EveryShader
    COMMAND Python3::Interpreter "${PROJECT_SOURCE_DIR}/tools/performance/every_shader.py"
            $<TARGET_FILE:vw_frame_times> "${client}/src")
add_test(NAME Drawing.SkyBesidePeople COMMAND vw_frame_times -CheckSky YES)
add_test(NAME Drawing.ShadowsOnTheGround COMMAND vw_frame_times -CheckGroundShadows YES)
add_test(NAME Drawing.KeptClouds COMMAND vw_frame_times -CheckClouds YES)
add_test(NAME Drawing.SoftLand COMMAND vw_frame_times -CheckGround YES)
add_test(NAME Drawing.NoLineAroundThePlayer COMMAND vw_frame_times -CheckLine YES)
add_test(NAME Drawing.MemoryOfFrames COMMAND vw_frame_times -CheckMemory YES)
add_test(NAME Drawing.KeptShadows COMMAND vw_frame_times -CheckShadows YES)
add_test(NAME Drawing.GlassesInAHand COMMAND vw_frame_times -CheckWorn YES)
add_test(NAME Drawing.SkinsOfOthers COMMAND vw_heavy_loads -CheckSkins YES)
add_test(NAME Drawing.PeopleWhoLeave COMMAND vw_heavy_loads -CheckLeaving YES)
set_tests_properties(Drawing.GlassesInAHand Drawing.SkinsOfOthers Drawing.PeopleWhoLeave PROPERTIES SKIP_RETURN_CODE 77)

# Only with `ctest -C Performance`: it needs the graphics chip for itself, and an optimised build.
add_test(NAME Performance.Route CONFIGURATIONS Performance
    COMMAND vw_frame_times -Check "${CMAKE_CURRENT_SOURCE_DIR}/reference.txt")
set_tests_properties(Performance.Route PROPERTIES LABELS performance RUN_SERIAL ON SKIP_RETURN_CODE 77)

vw_show_folders()
