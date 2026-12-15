# Make a flyable helicopter

This guide walks through building a flyable helicopter in Vision World using a `.glb` model,
physical rigid-body settings, constrained cockpit hand controls, and Luau scripts.

## 1. Model and export the helicopter (`.glb`)

Export one self-contained `.glb` file from Blender (or another 3D tool):

- **Axes:** `+Y` is up, `-Z` is forward (nose), `+X` is right. In Blender (`+Z` up, `+Y` forward),
  build the helicopter facing `+Y` with the bottom of the landing skids at `Z = 0`, then export
  glTF 2.0 (`.glb`) with **+Y Up** enabled.
- **Scale:** Real-world metres (e.g., ~9–10 m nose to tail, ~2.4 m cabin width, ~3 m tall).
- **Budget:** Keep the whole mesh under **50,000 triangles** and embed any textures inside the
  `.glb` (see [Making it fast](Fast.md) and [Objects](Objects.md#limits-of-one-file)).
- **Cockpit visibility:** Use a semi-transparent canopy material so the pilot can see through the
  windscreen to the seats, instrument panel, and hand controls.
- **Check before importing:**
  ```sh
  build/debug/projects/VWScanCore/vw_check_model your_helicopter.glb
  ```
  It should print `The model is fine.`

## 2. Import and set physics & interaction states

1. Open **Inventory → Things → Import**, choose your `.glb`, and place the helicopter on your land.
2. Open the object's edit menu (**Physics** submenu):
   - **Helicopter body:** set to **Physical** (`Hold::Loose`) and **Lock interaction**
     (`interactable = false`) so players do not accidentally pick up the whole aircraft by hand.
   - **Cockpit hand controls** (collective lever, cyclic stick, optional yaw/throttle slider):
     place or build each control handle inside the cockpit and set **Make interactable**
     (`interactable = true`) — `setHinge`, `setGimbal`, and `setSlider` also enable interaction
     automatically when their script loads.

## 3. Define physical limits on the hand controls

Hand controls are constrained physical joints so a pilot can grab them with a hand and move them
smoothly up to hard physical stops:

| Control | Luau call | Physical limits | Behaviour when released |
|---|---|---|---|
| **Collective lever** (lift) | `object:setHinge(0, 45, 0, 12)` | Pivots `0°` to `45°` | `spring = 0` holds position (friction) |
| **Cyclic stick** (pitch & roll) | `object:setGimbal(25, 25, 40, 12)` | Circular `±25°` cone | `spring = 40` centers smoothly to `(0, 0)` |
| **Yaw / tail-rotor slider** | `object:setSlider(-0.15, 0.15, 30, 10)` | Slides `±0.15 m` | `spring = 30` centers smoothly to `0` |

Whenever a player's hand moves a control, the server fires `onJointChanged(a, b)` (normalized to
`-1..1`) and you can read `object:jointUnitA()` (`0..1`) for throttles and collectives.

## 4. Attach the Luau flight scripts

All objects belonging to the same owner can pass control messages with `send(name, value)`.
Select each object, open **Options → Script**, and either press **Import…** in the **Code** tab to
load a `.luau` file directly from Files / Finder (on Vision Pro, iOS, or macOS), paste the code, or
ask the **AI Helper** tab, then press **Save & Run**.

### Collective lever script (`collective.luau`)

```lua
--!strict
-- 0..45 deg hinge stops, spring = 0 (stays where the pilot leaves it), damping = 12
object:setHinge(0, 45, 0, 12)

function onJointChanged(_a: number, _b: number)
    send("heli_collective", object:jointUnitA()) -- 0 (idle) to 1 (full climb)
end
```

### Cyclic stick script (`cyclic.luau`)

```lua
--!strict
-- +-25 deg circular gimbal stops, spring = 40 (returns to center), damping = 12
object:setGimbal(25, 25, 40, 12)

function onJointChanged(pitch: number, roll: number)
    send("heli_pitch", pitch) -- -1 (nose up / back) to +1 (nose down / forward)
    send("heli_roll", roll)   -- -1 (bank left) to +1 (bank right)
end
```

### Optional yaw slider script (`yaw_slider.luau`)

```lua
--!strict
-- +-0.15 m linear stops, spring = 30 (returns to neutral), damping = 10
object:setSlider(-0.15, 0.15, 30, 10)

function onJointChanged(yaw: number, _b: number)
    send("heli_yaw", yaw) -- -1 (yaw left) to +1 (yaw right)
end
```

### Helicopter body script (`helicopter.luau`)

```lua
--!strict
object:setPhysical(true)
object:setInteractable(false)

-- Tune for your helicopter's mass (kg):
--   maxThrust   ~= mass * 20..24 N  (hover sits near collective ~0.45..0.50)
--   pitchTorque ~= mass * 4..5   N*m
--   rollTorque  ~= mass * 3..4   N*m
--   yawTorque   ~= mass * 2..3   N*m
object:setRotorcraft(22000, 4500, 3500, 2500)

local collective = 0.0
local pitch = 0.0
local roll = 0.0
local yaw = 0.0

function onMessage(name: string, value: Value)
    if typeof(value) ~= "number" then
        return
    end
    if name == "heli_collective" then
        collective = value
    elseif name == "heli_pitch" then
        pitch = value
    elseif name == "heli_roll" then
        roll = value
    elseif name == "heli_yaw" then
        yaw = value
    end
    object:setRotorControls(collective, pitch, roll, yaw)
end
```

## 5. Flying tips & tuning

- **Hover check:** Gravity is ~`9.81 m/s²`. Set `maxThrust` to roughly `2 × mass × 9.81` so half
  collective hovers and full collective climbs crisply.
- **Stability:** `Rotorcraft` automatically adds air drag, angular damping, and gentle upright
  self-righting scaled safely to the body's mass and size.
- **Pilot HUD / helmet scripts:** If you add a flight HUD or helmet script that displays airspeed
  or applies seat/pilot physics (`player:showHud`, `player:moveTo`, `player:setGravityScale`),
  remember that player-control APIs only run for the player currently **wearing** that scripted
  object on their avatar or HUD. See [Scripts](Scripts.md) for the full Luau API reference.
