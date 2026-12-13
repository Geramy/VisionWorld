# Writes the heights of the world as numbers, for draw_world.py. Not part of `all`.
add_executable(vw_land_heights EXCLUDE_FROM_ALL land_heights.cpp)
target_link_libraries(vw_land_heights PRIVATE VW::Nature VW::CompilerOptions)
target_compile_options(vw_land_heights PRIVATE -ffp-contract=off)
