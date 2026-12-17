add_library(VWPhysics
    src/Backends/Loom/AmdDriver.cpp
    src/Backends/Loom/AmdInside.cpp
    src/Backends/Loom/ChipSolver.cpp
    src/Backends/Loom/Hsa.cpp
    src/Backends/Loom/IslandOrder.cpp
    src/Backends/WorkerPool.cpp
    src/Bodies/BodyTable.cpp
    src/Bodies/SlotBook.cpp
    src/Broadphase/BoundsJob.cpp
    src/Broadphase/BoundsTree.cpp
    src/Broadphase/NeighboursJob.cpp
    src/Broadphase/PairBook.cpp
    src/Cars/Driving.cpp
    src/Contacts/FaceClip.cpp
    src/Contacts/HullPolytope.cpp
    src/Contacts/MeshTouch.cpp
    src/Contacts/Nearest.cpp
    src/Contacts/PairContactsJob.cpp
    src/Contacts/PointPile.cpp
    src/Contacts/RoundTouch.cpp
    src/Contacts/ShapeTouch.cpp
    src/Flight/Rotorcraft.cpp
    src/Ground/GroundContactsJob.cpp
    src/Ground/GroundPatch.cpp
    src/Ground/GroundShelf.cpp
    src/Ground/GroundTouch.cpp
    src/Joints/JointControl.cpp
    src/Pulling/Pull.cpp
    src/Queries/ShapeRay.cpp
    src/Registry/Catalogue.cpp
    src/Shapes/HullMaker.cpp
    src/Shapes/HullMass.cpp
    src/Shapes/MassOf.cpp
    src/Shapes/MeshBvhMaker.cpp
    src/Solver/ContactBatch.cpp
    src/Solver/GroupSolver.cpp
    src/Solver/Grouper.cpp
    src/Solver/MovementJob.cpp
    src/Solver/SolverJob.cpp
    src/Solver/TouchOrder.cpp
    src/Stages/WorkloadPlanner.cpp
    src/Walking/Mover.cpp
    src/Walking/Slide.cpp
    src/Water/Floating.cpp
    src/World/EventDesk.cpp
    src/World/Sleepers.cpp
    src/World/WorldQuick.cpp
    src/World/WorldSleep.cpp
    src/World/WorldSolve.cpp
    src/World/WorldState.cpp
    src/World/WorldStep.cpp
)
add_library(VW::Physics ALIAS VWPhysics)
if(APPLE)
    enable_language(OBJCXX)
    target_sources(VWPhysics PRIVATE src/Backends/Loom/MetalChip.mm src/Backends/Loom/MetalRtAccel.mm)
    target_compile_options(VWPhysics PRIVATE $<$<COMPILE_LANGUAGE:OBJCXX>:-fobjc-arc>)
    set_target_properties(VWPhysics PROPERTIES XCODE_ATTRIBUTE_CLANG_ENABLE_OBJC_ARC YES)
    target_link_libraries(VWPhysics PUBLIC "-framework Foundation" "-framework Metal")
endif()
target_include_directories(VWPhysics PUBLIC include)
find_package(Threads REQUIRED)
target_link_libraries(VWPhysics PUBLIC VW::Shared Threads::Threads
    PRIVATE VW::CompilerOptions ${CMAKE_DL_LIBS})
if(NOT MSVC)
    # Server and headset have to work out the same bytes, and a square root needs no errno.
    # Not for Swift, which does not know these.
    target_compile_options(VWPhysics PUBLIC
        "$<$<COMPILE_LANGUAGE:C,CXX,OBJCXX>:-ffp-contract=off;-fno-math-errno>")
    # Nobody could wait for a step that debug code works out.
    target_compile_options(VWPhysics PRIVATE $<$<CONFIG:Debug>:-O2>)
else()
    target_compile_options(VWPhysics PUBLIC "$<$<COMPILE_LANGUAGE:C,CXX>:/fp:precise>")
endif()

if(VW_BUILD_TESTS)
    add_executable(VWPhysicsTests
        tests/Backends/ChipSolverTest.cpp
        tests/Backends/IslandOrderTest.cpp
        tests/Bodies/SlotBookTest.cpp
        tests/Broadphase/BoundsTreeTest.cpp
        tests/Cars/DrivingTest.cpp
        tests/Contacts/HullTouchTest.cpp
        tests/Contacts/PointPileTest.cpp
        tests/Contacts/ShapeTouchTest.cpp
        tests/Flight/RotorcraftTest.cpp
        tests/Joints/JointControlTest.cpp
        tests/Pulling/PullTest.cpp
        tests/Queries/ShapeRayTest.cpp
        tests/Shapes/HullMakerTest.cpp
        tests/Shapes/MeshBvhTest.cpp
        tests/Solver/LaneMatesTest.cpp
        tests/Solver/TeamTest.cpp
        tests/Stages/BackEndTest.cpp
        tests/Stages/WorkloadPlannerTest.cpp
        tests/Walking/MoverTest.cpp
        tests/Water/FloatingTest.cpp
        tests/World/AtRestTest.cpp
        tests/World/EventOrderTest.cpp
        tests/World/HullPileTest.cpp
        tests/World/PileTest.cpp
        tests/World/RegisteringTest.cpp
        tests/World/SameBytesTest.cpp
        tests/World/SleepTest.cpp
        tests/World/StackTest.cpp
        tests/World/ThrowTest.cpp
        tests/World/WallTest.cpp
    )
    target_link_libraries(VWPhysicsTests PRIVATE VW::Physics VW::CompilerOptions GTest::gtest_main)
    gtest_discover_tests(VWPhysicsTests)
endif()

vw_show_folders()
