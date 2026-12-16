add_library(VWScripting
    src/Check/ScriptChecker.cpp
    src/Core/BytecodeCache.cpp
    src/Sandbox/ScriptSandbox.cpp
    src/Runtime/ControlBindings.cpp
    src/Runtime/InteractBindings.cpp
    src/Runtime/ObjectBindings.cpp
    src/Runtime/PartBindings.cpp
    src/Runtime/PlayerBindings.cpp
    src/Runtime/ScriptBindings.cpp
    src/Runtime/ScriptInstance.cpp
    src/Runtime/ScriptEngine.cpp
    src/Workspace/ScriptWorkspace.cpp
)
add_library(VW::Scripting ALIAS VWScripting)
target_include_directories(VWScripting PUBLIC include)
target_link_libraries(VWScripting
    PUBLIC
        VW::Shared
        VW::Loose
    PRIVATE
        Luau.Ast
        Luau.Compiler
        Luau.VM
        Luau.CodeGen
        VW::CompilerOptions
)

if(VW_BUILD_TESTS)
    add_executable(VWScriptingTests
        tests/Check/ScriptCheckerTest.cpp
        tests/Core/BytecodeCacheTest.cpp
        tests/Sandbox/ScriptSandboxTest.cpp
        tests/Runtime/ScriptEngineTest.cpp
        tests/Runtime/ScriptPartsAndAnimTest.cpp
        tests/Runtime/ScriptPhysicsAndPlayerTest.cpp
        tests/Workspace/ScriptWorkspaceTest.cpp
    )
    target_link_libraries(VWScriptingTests
        PRIVATE VW::Scripting VW::CompilerOptions GTest::gtest_main)
    gtest_discover_tests(VWScriptingTests)

    add_executable(vw_script_cost tests/Speed/ScriptCostMain.cpp)
    target_link_libraries(vw_script_cost PRIVATE VW::Scripting VW::CompilerOptions)
endif()

vw_show_folders()
