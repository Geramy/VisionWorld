enable_language(OBJCXX)

# Draws the app's world on a Mac, without a headset, to measure what it costs.
set(client "${CMAKE_CURRENT_SOURCE_DIR}/../VWClient")
set(shaders Avatar CloudNoise EdgeShade GroundNoise People Sky Terrain Water)

set(library "${CMAKE_CURRENT_BINARY_DIR}/world.metallib")
set(objects)
foreach(shader IN LISTS shaders ITEMS ../Performance/Yardstick)
    get_filename_component(name "${shader}" NAME)
    set(object "${CMAKE_CURRENT_BINARY_DIR}/${name}.air")
    add_custom_command(OUTPUT "${object}"
        COMMAND xcrun -sdk macosx metal -O2 -ffast-math -I "${client}/include"
                -MMD -MF "${object}.d" -MT "${object}"
                -c "${client}/src/Render/${shader}.metal" -o "${object}"
        DEPENDS "${client}/src/Render/${shader}.metal"
        DEPFILE "${object}.d"
        VERBATIM)
    list(APPEND objects "${object}")
endforeach()
add_custom_command(OUTPUT "${library}"
    COMMAND xcrun -sdk macosx metallib ${objects} -o "${library}"
    DEPENDS ${objects}
    VERBATIM)
add_custom_target(VWFrameTimesShaders DEPENDS "${library}")

add_executable(vw_frame_times src/main.mm src/Debug/StartupLog.mm src/Race/ShaderRace.mm
    "${client}/src/Avatar/FigureMesh.cpp"
    "${client}/src/Avatar/FigureShape.cpp"
    "${client}/src/Comfort/ComfortSettings.mm"
    "${client}/src/Performance/RoutePicture.mm"
    "${client}/src/Performance/RouteTimer.mm"
    "${client}/src/Performance/Yardstick.mm"
    "${client}/src/Render/AvatarPass.mm"
    "${client}/src/Render/CloudPictures.mm"
    "${client}/src/Render/EdgeShadePass.mm"
    "${client}/src/Render/GroundNoise.mm"
    "${client}/src/Render/GroundTextures.mm"
    "${client}/src/Render/PeoplePass.mm"
    "${client}/src/Render/PeopleShelf.mm"
    "${client}/src/Render/PeopleSunlight.mm"
    "${client}/src/Render/PersonModel.mm"
    "${client}/src/Render/PictureLibrary.mm"
    "${client}/src/Render/PipelineFactory.mm"
    "${client}/src/Render/SkyPass.mm"
    "${client}/src/Render/TerrainPass.mm"
    "${client}/src/Render/ViewBounds.cpp"
    "${client}/src/Render/WaterPass.mm"
    "${client}/src/Terrain/PreviewTerrain.cpp"
)
add_dependencies(vw_frame_times VWFrameTimesShaders)
target_include_directories(vw_frame_times PRIVATE include "${client}/include")
target_compile_options(vw_frame_times PRIVATE -fobjc-arc)
target_compile_definitions(vw_frame_times PRIVATE
    VW_SHADERS="${library}" VW_GROUND="${client}/resources/textures")
target_link_libraries(vw_frame_times PRIVATE VW::ClientCore VW::CompilerOptions
    "-framework CompositorServices" "-framework CoreGraphics" "-framework Foundation"
    "-framework ImageIO" "-framework Metal" "-framework MetalKit" "-framework UniformTypeIdentifiers")
