# Vision World Knowledge Base (KB)

Step-by-step creator guides and technical references for building interactive, animated, physical,
and scripted worlds in Vision World.

## Tutorials

| Guide | What you will learn |
|---|---|
| [Interactive & Animated Meshes in Blender](InteractiveAnimatedMeshes.md) | Separate clickable vertex groups/parts (`CabinDoor`, `CyclicStick`, `MainRotor`), place hinge/gimbal pivot origins, author NLA animation clips (`OpenDoor`, `CloseDoor`, `SpinRotors`), export `.glb`, and drive them from Luau |
| [Make a Flyable Helicopter](../create/Helicopter.md) | Configure physical rigid bodies, constrained cockpit hand controls (`setHinge`, `setGimbal`, `setSlider`), and rotorcraft aerodynamics (`setRotorcraft`, `setRotorControls`) |
| [Making Imported Models Fast](../create/Fast.md) | Triangle budgets, LODs (`_LOD0`/`_LOD1`), texture packing, and keeping 90–120 FPS on Vision Pro and Mac |
| [Objects & Import Limits](../create/Objects.md) | Supported `.glb` limits, materials, and mesh collision rules |

## Reference

| Document | Contents |
|---|---|
| [Luau Script API Reference](LuauApiReference.md) | Complete outline of every global function, lifecycle event, `object:*` method, `player:*` method, attachment point, sandbox limit, and static-checker diagnostic in Vision World's Luau runtime |
| [Scripting Guide](../scripting/ScriptGuide.md) | Introductory patterns, wear-permission rules, and safe scripting idioms |
