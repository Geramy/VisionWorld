# Interactive & Animated Meshes in Blender

This tutorial explains how to prepare a 3D `.glb` model in **Blender** so players in Vision World
can:

- **Click specific sub-parts / vertex groups** of a single object (for example, a helicopter's
  `CabinDoor`, `CyclicStick`, or `CollectiveLever`) and trigger Luau scripts by **part name** or
  **numeric part ID**
- **Play attached glTF keyframe animations** directly on the GPU (`object:playAnimation("OpenDoor")`,
  `object:playAnimation("SpinRotors", true, 3.0)`) with zero extra draw calls
- **Procedurally rotate or slide parts** from Luau (`object:setPartTransform(...)`) around exact
  hinge or gimbal pivots
- **Toggle per-part collision** (`object:setPartSolid("CabinDoor", false)`) so players can walk
  straight through an open doorway into a hollow cockpit and sit beside the controls

![Blender to Vision World workflow overview](pictures/blender_workflow_guide.png)

---

## 1. How Vision World maps Blender parts & vertex groups

When Vision World imports a `.glb` (`GlbReader` → `.vwmodel`), every named glTF mesh node is
automatically assigned a **1-based Part ID** (`1..255`; `0` is reserved for unnamed root geometry):

- Every vertex stores its 1-based `part_id` (`vertex_parts` in `.vwmodel`, packed into the GPU vertex
  buffer with **0 extra VRAM**).
- Every physics BVH triangle stores its `part_id` (`MeshTriangle::part_id` with **0 extra RAM**).
- When a player clicks (left-click on Mac/iPad/iPhone, quick pinch on Vision Pro, or **Right-click →
  Interact**), Vision World raycasts against the object's triangle mesh BVH and sends the exact hit
  `(part_id, part_name)` to the object's Luau script.
- Each part's **Blender Object Origin** becomes its **pivot point** for both attached GLB animations
  and procedural `object:setPartTransform(...)` calls.
- LOD suffixes (`_LOD0`, `_LOD1`, ...) are automatically stripped so `CabinDoor_LOD0` and
  `CabinDoor_LOD1` share the same part name and ID (`"CabinDoor"`).

> **Tip:** Why separate Blender objects instead of raw Blender Vertex Groups alone? Standard glTF 2.0
> (`.glb`) does not export Blender's internal Vertex Group table unless bound to a skin armature,
> whereas named Blender Mesh Objects export cleanly as glTF nodes with exact pivot origins and
> per-node keyframe animation tracks. Converting any Blender Vertex Group into a named clickable
> part takes 3 clicks (shown below).

---

## 2. Step-by-step in Blender

### Step A — Separate clickable vertex groups into named objects

If your model starts as a single combined mesh (or already has Blender Vertex Groups):

1. Select the mesh and press **`Tab`** to enter **Edit Mode**.
2. Select the vertices for one interactive part:
   - **From a Vertex Group:** open **Object Data Properties (green triangle) → Vertex Groups**, pick
     your group (e.g., `CabinDoor`), and click **Select**.
   - **Or manually:** select faces/vertices in Face Select mode (`3`) or Linked mode (`L`).
3. Press **`P` → Selection** to separate those vertices into their own object.
4. Press **`Tab`** back to **Object Mode**, select the new object in the **Outliner**, press **`F2`**,
   and give it a clean script-friendly name with no spaces:
   - `Fuselage`
   - `CabinDoor`
   - `CyclicStick`
   - `CollectiveLever`
   - `MainRotor`
   - `TailRotor`
   - `Windows`

> **Hollow interiors:** If players should walk inside your object (like a cockpit, house, or ship),
> cut the doorway opening out of the main hull (e.g. **Boolean Difference** with a doorway cutter
> box + hollow interior box) and place an interior floor slab inside so mesh BVH collision lets
> players step straight through the doorway when `CabinDoor` is opened.

![Named clickable parts and pivot origins on the AW101 helicopter](pictures/blender_parts_pivots.png)

### Step B — Place each Object Origin on its exact hinge, gimbal, or hub pivot

Vision World rotates each part around its glTF node origin. If the origin is left at `(0, 0, 0)`, a
door will orbit the center of the helicopter instead of swinging on its hinges!

1. Select the part (e.g., `CabinDoor`) and press **`Tab`** (Edit Mode).
2. Select the edge or vertex loop along the **hinge line** (or the bottom gimbal center of
   `CyclicStick`, or the mast center of `MainRotor`).
3. Press **`Shift + S` → Cursor to Selected** to snap the 3D Cursor onto the exact hinge axis.
4. Press **`Tab`** (Object Mode), then choose **Object → Set Origin → Origin to 3D Cursor**.
5. Repeat for every moving part:
   - **`CabinDoor`**: Origin on the front vertical hinge edge.
   - **`CyclicStick`**: Origin at the floor gimbal boot base.
   - **`CollectiveLever`**: Origin at the rear lever pivot bracket.
   - **`MainRotor` / `TailRotor`**: Origin centered on the rotor mast / tail hub.

![Open cockpit door showing hollow cabin interior](pictures/blender_door_open.png)
![Close-up of clickable CyclicStick and CollectiveLever inside cockpit](pictures/blender_cockpit_controls.png)

### Step C — Author attached animations using NLA Tracks

Every named **NLA Track** in Blender becomes a named clip you can trigger in Luau with
`object:playAnimation("ClipName", loop, speed)`:

1. Select the part (e.g., `CabinDoor`).
2. In **Object Properties → Transform**, set **Rotation Mode** to **`Quaternion (WXYZ)`** (this
   matches glTF natively and prevents gimbal flip).
3. Ensure the part is in its **Rest Pose** (closed door, neutral stick) at frame `0`:
   - Press **`I` → Rotation** (and/or **Location** if sliding).
4. Move the timeline to frame `36` (1.2 seconds at 30 fps), rotate `CabinDoor` open around its hinge
   axis (e.g., `-115°` around Z in Blender), and press **`I` → Rotation**.
5. Open the **Nonlinear Animation (NLA)** editor:
   - Click the **Push Down** button next to the active action to turn it into an NLA track.
   - Rename the NLA track to **`OpenDoor`** (exact name you will pass to `object:playAnimation`).
6. Create a second action going from `-115°` back to `0°`, push it down, and name the NLA track
   **`CloseDoor`**.
7. For multi-part animations like **`SpinRotors`**:
   - Animate `MainRotor` rotating `0° → 90° → 180° → 270° → 360°` over 30 frames (1.0 s), push it
     down, and name the track **`SpinRotors`**.
   - Animate `TailRotor` rotating `0° → 180° → 360° → 540° → 720°` over 30 frames, push it down, and
     give its track the **exact same name `SpinRotors`** so Blender's glTF exporter merges both
     rotors into one synchronized clip.
8. **Important:** Before exporting, clear any active action on each object and restore every object
   to its **Rest Pose** (door closed, controls neutral), because Vision World applies animation
   keyframes as deltas relative to the exported rest pose.

### Step D — Export `.glb` from Blender

Choose **File → Export → glTF 2.0 (.glb/.gltf)** and configure:

| Setting | Value | Why |
|---|---|---|
| **Format** | `glTF Binary (.glb)` | Single self-contained file with embedded textures |
| **Transform → +Y Up** | **Checked** | Matches Vision World's `+Y` up coordinate system |
| **Data → Compression (Draco)** | **Unchecked** | Vision World packs into its own compressed `.vwmodel` |
| **Animation → Animation** | **Checked** | Exports keyframe tracks |
| **Animation → Animation Mode** | **`NLA Tracks`** | Exports every named NLA track as an independent clip |
| **Animation → Group by NLA Track** | **Checked** | Merges multi-part tracks sharing the same name (e.g., `SpinRotors`) |

---

## 3. Validate, import, and script in Vision World

### Step 1 — Validate the `.glb` locally (optional)

```sh
build/debug/projects/VWScanCore/vw_check_model your_model.glb
```

Expected output:

```text
The model is fine.
5729 triangles, 9.83 x 3.78 x 12.59 m, 11 materials
```

### Step 2 — Import and configure in Edit Mode

1. Open **Inventory → Things → Import** and select your `.glb`, then place it on your land.
2. Right-click (or pinch-and-hold) the object and choose **Edit**.
3. In the **Physics** tab, verify **Collision Shape** is **Auto** or **Mesh** (not Box!) so players
   collide with the actual mesh geometry and can walk inside hollow openings.
4. Open the **Contents** tab (Object Inventory), click **New Script** (or **Import .luau…**), paste
   your script, and press **Save & Run**.

### Step 3 — Script clickable parts & attached animations in Luau

```lua
--!strict
-- Clickable cockpit door, flight stick, collective lever, and attached GLB animations

object:setRotorcraft(22000, 4500, 3500, 2500)

local doorOpen = false
local engineRunning = false
local collective = 0.0

-- Inspect all named parts and animations imported from the .glb
for _, part in ipairs(object:getParts()) do
    print("Part #" .. tostring(part.id) .. ": " .. part.name)
end
for _, clip in ipairs(object:getAnimations()) do
    print("Anim: " .. clip.name .. " (" .. tostring(clip.duration) .. "s)")
end

-- Target by part name: clicking CabinDoor animates open/close & toggles walk-through collision
object:onPartClick("CabinDoor", function(player, partName, partId)
    doorOpen = not doorOpen
    if doorOpen then
        object:playAnimation("OpenDoor", false, 1.0)
        object:setPartSolid("CabinDoor", false) -- doorway is now walk-through!
    else
        object:playAnimation("CloseDoor", false, 1.0)
        object:setPartSolid("CabinDoor", true)  -- doorway blocks walking again
    end
    print(player:name() .. " toggled " .. partName .. " (#" .. tostring(partId) .. ")")
end)

-- Target by part name (or numeric 1-based part ID, e.g. object:onPartClick(3, ...))
object:onPartClick("CyclicStick", function(_player, _partName, _partId)
    engineRunning = not engineRunning
    if engineRunning then
        object:playAnimation("SpinRotors", true, 3.0)
        object:setPartTransform("CyclicStick", 0, 0, 0, -12, 0, 0) -- tilt stick forward 12 deg
        collective = 0.48
    else
        object:stopAnimation("SpinRotors")
        object:setPartTransform("CyclicStick", 0, 0, 0, 0, 0, 0)
        collective = 0.0
    end
    object:setRotorControls(collective, 0, 0, 0)
end)

-- Optional catch-all listener for any part click on the object
function onClick(player, partName, partId)
    print("Clicked part: " .. partName .. " (#" .. tostring(partId) .. ")")
end
```

### How players interact in-world

- **macOS / iPad / iPhone:** Quick **left-click / tap** directly on `CabinDoor`, `CyclicStick`, or
  `CollectiveLever` (or **right-click → Interact** while pointing at the part).
- **Apple Vision Pro:** Quick **right-hand pinch** while looking at the part (or pinch-and-hold →
  **Interact**).

---

## 4. Troubleshooting

| Symptom | Cause | Fix |
|---|---|---|
| Door orbits the center of the aircraft instead of swinging on its edge | Blender Object Origin was left at `(0, 0, 0)` | Move 3D Cursor to hinge edge → **Object → Set Origin → Origin to 3D Cursor**, then re-export |
| Door visually opens, but an invisible wall blocks walking in | Part collision wasn't disabled, or Collision Shape is set to `Box` | Call `object:setPartSolid("CabinDoor", false)` when opening AND ensure **Edit → Physics → Collision Shape** is `Auto` or `Mesh` |
| `object:playAnimation("OpenDoor")` returns `true` but nothing moves | Clip name doesn't match the Blender NLA track name, or Draco/active-action export was used | Check `object:getAnimations()` in the script console; export with **Animation Mode = NLA Tracks** |
| Clicking a part reports `partName = ""` and `partId = 0` | Geometry was exported as one unnamed mesh or Collision Shape is `Box` | Separate parts into named Blender objects and use `Auto`/`Mesh` collision |
| Rotor rotates around the wrong spot or wobbles | Rotor origin wasn't centered on the hub | Select rotor in Object Mode → **Object → Set Origin → Origin to Geometry** (or 3D Cursor at mast center) |

See the complete [Luau Script API Reference](LuauApiReference.md) for every available function,
event, and physics/animation control.
