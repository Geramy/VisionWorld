# Vision World Luau Script API Reference

Complete reference for the server-authoritative **Luau** scripting runtime (`VWScripting`) in
Vision World. Scripts live inside an object's **Contents** folder (**Edit → Contents** or
**Options → Script**) and run safely inside a per-object sandbox on the world server.

---

## 1. Sandbox & Resource Limits

Every script runs in an isolated, frozen Luau VM with strict per-object resource caps so no script
can stall the world tick or tamper with other scripts:

| Limit | Default | Notes |
|---|---|---|
| VM memory | **2 MiB** | Per script instance (`ScriptLimits::max_memory_bytes`) |
| Execution budget per resume | **50,000** VM interrupt steps | Prevents infinite loops from blocking the 30 Hz server tick |
| Concurrent coroutines | **16** waiting threads | Via `start()` / yielding event handlers |
| Active timers | **32** scheduled timers | Via `after(seconds, fn)` |
| Console buffer | **64** lines | Ring buffer shown to the object's owner in Edit → Contents |
| Registered part click handlers | **64** handlers | Via `object:onPartClick(...)` |
| Script source size | **32 KiB** | Checked by `ScriptDesk` and `VWScriptRequestPacket` |
| Value types for `save` / `send` | `boolean`, `number`, `string` | Tables and functions cannot be serialized across objects |

Standard Luau libraries (`math`, `string`, `table`, `bit32`, `utf8`) are frozen read-only. Unsafe
globals (`io`, `os`, `debug`, `loadstring`, `dofile`) are not exposed.

---

## 2. Global Functions

| Function | Signature | Description |
|---|---|---|
| `wait` | `wait(seconds?: number)` | Suspends the current coroutine/event handler for `seconds` (default `0`). Must be called from a yieldable handler or `start()` thread. |
| `after` | `after(seconds: number, fn: () -> ()) -> Timer` | Schedules `fn` to run after `seconds`. Returns a `Timer` userdata with `timer:cancel()`. |
| `start` | `start(fn: () -> ())` | Spawns a new concurrent coroutine running `fn` immediately. |
| `time` | `time() -> number` | Returns the world script clock in seconds (monotonically increasing). |
| `send` | `send(name: string, value: boolean \| number \| string)` | Broadcasts a named message to **all other scripted objects owned by the same person** (`onMessage(name, value)`). |
| `print` | `print(...: any)` | Appends a tab-separated line to the object's owner-only script console. |

### `Timer` handle methods

| Method | Signature | Description |
|---|---|---|
| `cancel` | `timer:cancel()` | Cancels a pending timer returned by `after(...)` before it fires. |

---

## 3. Lifecycle & World Events

Define any of these global functions in your script; the server calls them automatically when the
event occurs. Each handler runs in its own protected coroutine, so an error in one event never kills
other events.

### Object Lifecycle & Tick

| Event | Signature | When it fires |
|---|---|---|
| `onSpawn` | `function onSpawn()` | Once when the object is newly placed/spawned with this script. |
| `onLoad` | `function onLoad(sleptSeconds: number)` | Whenever the script starts, reloads, or wakes after sleeping. |
| `onUnload` | `function onUnload()` | Right before the script is stopped, replaced, or the object is removed. |
| `loop` | `function loop(dt: number)` | Every server simulation step (`dt` in seconds, typically `1/30`). Omit if not needed for 0 idle cost. |

### Clicking, Parts & Interaction

| Event | Signature | When it fires |
|---|---|---|
| `onClick` | `function onClick(player: Player, partName: string, partId: number)` | When a player clicks/taps/interacts with the object. `partName` is the hit glTF node/vertex-group name (e.g. `"CabinDoor"`) and `partId` is its 1-based ID (`0` if unnamed). Also runs alongside any matching `object:onPartClick(...)` handlers. |
| `onTouch` | `function onTouch(player: Player)` | When a player touches the object. |
| `onMenuOption` | `function onMenuOption(player: Player, optionName: string)` | When a player selects a custom option added via `object:addOption(name)`. |
| `canUse` | `function canUse(player: Player) -> boolean` | Optional access gate checked before allowing a player to use the object. Defaults to `true` if omitted. |

### Proximity, Seating & Wearables

| Event | Signature | When it fires |
|---|---|---|
| `onPlayerNear` | `function onPlayerNear(player: Player)` | When a player enters the radius configured with `object:setNear(metres)`. |
| `onPlayerFar` | `function onPlayerFar(player: Player)` | When a player leaves the proximity radius. |
| `onSit` | `function onSit(player: Player)` | When a player sits on the object. |
| `onStand` | `function onStand(player: Player)` | When a player stands up from the object. |
| `onAttach` | `function onAttach(player: Player, point: string)` | When the object is worn on `player`'s avatar or HUD at `point`. |
| `onDetach` | `function onDetach(player: Player)` | When `player` takes the worn object off (or disconnects). |

### Physics, Hand-Control Joints & Messaging

| Event | Signature | When it fires |
|---|---|---|
| `onCollide` | `function onCollide(otherThingId: number, impactSpeed: number)` | When a physical object collides with another object (`impactSpeed` in m/s). |
| `onJointChanged` | `function onJointChanged(a: number, b: number)` | When a player's hand moves a constrained joint (`setHinge`, `setGimbal`, or `setSlider`). Values `a` and `b` are normalized to `[-1, 1]`. |
| `onMessage` | `function onMessage(name: string, value: boolean \| number \| string)` | When another scripted object owned by the same person calls `send(name, value)`. |

---

## 4. `object` API

The global `object` userdata represents the placed object running this script.

### 4.1 Named Mesh Parts (Vertex Groups) & Attached Animations

| Method | Signature | Description |
|---|---|---|
| `onPartClick` | `object:onPartClick(partNameOrId: string \| number, fn: (player: Player, partName: string, partId: number) -> ())` | Registers a click callback targeting a specific named mesh part (`"CabinDoor"`) or 1-based numeric part ID (`1..255`). Multiple handlers may be registered for different parts. |
| `playAnimation` | `object:playAnimation(name: string, loop?: boolean, speed?: number) -> boolean` | Plays an attached `.glb` animation clip by name (e.g. `"OpenDoor"`, `"SpinRotors"`). `loop` defaults to `false`; `speed` defaults to `1.0`. Synchronized to all nearby clients via `VWThingAnimPacket` (0 B/s while playing). |
| `stopAnimation` | `object:stopAnimation(name?: string)` | Stops the named animation clip, or stops **all** playing clips on this object if `name` is omitted or `nil`. |
| `setPartTransform` | `object:setPartTransform(partNameOrId: string \| number, px?: number, py?: number, pz?: number, rxDeg?: number, ryDeg?: number, rzDeg?: number) -> boolean` | Applies a procedural translation offset `(px, py, pz)` in metres and Euler rotation `(rxDeg, ryDeg, rzDeg)` in degrees around the part's pivot origin (composed on top of any playing animations). |
| `setPartSolid` | `object:setPartSolid(partNameOrId: string \| number, solid: boolean) -> boolean` | Enables (`true`) or disables (`false`) collision for a specific named part (`part_id` 1..63) on both client walking physics and server wall validation (e.g. `object:setPartSolid("CabinDoor", false)` when opening a door). |
| `getParts` | `object:getParts() -> { { id: number, name: string } }` | Returns an array of all named mesh parts imported from the object's `.glb` model. |
| `getAnimations` | `object:getAnimations() -> { { name: string, duration: number } }` | Returns an array of all attached `.glb` animation clips and their durations in seconds. |

### 4.1a Quick-Tap Interaction Menus, Multi-Seat Chairs & Physical Hand Controls

| Method | Signature | Description |
|---|---|---|
| `setMenu` | `object:setMenu(items: { { id: string, label: string, symbol?: string } }) -> boolean` | Replaces the object's quick-tap interaction menu (up to 12 options). Clicking/tapping/pinching the object immediately opens these options in `OptionsDesk` without holding. |
| `addMenuOption` | `object:addMenuOption(id: string, label: string, symbol?: string) -> boolean` | Appends or updates a single quick-tap menu option with an optional SF Symbol icon name. |
| `clearMenu` | `object:clearMenu()` | Removes all custom quick-tap menu options. |
| `onMenuAction` | `object:onMenuAction(fn: (player: Player, actionId: string) -> ())` | Called when a player selects an option from the object's quick-tap menu. |
| `addSeat` | `object:addSeat(id: string, x: number, y: number, z: number, yawDeg?: number) -> boolean` | Registers a seat chair in object-local coordinates relative to the model's box center (`yawDeg` defaults to `0`, `180` faces `+Z`). Up to 16 seats per object. |
| `clearSeats` | `object:clearSeats()` | Clears all seats and stands up any seated players. |
| `sit` | `object:sit(player: Player, seatId?: string) -> string?` | Sits `player` in `seatId`, or automatically chooses the **first available chair** when `seatId` is omitted. Returns the assigned seat ID or `nil` if full. |
| `stand` | `object:stand(player: Player) -> boolean` | Stands `player` up from any seat on this object. |
| `getSeats` | `object:getSeats() -> { { id: string, occupant: number, x: number, y: number, z: number, yawDeg: number } }` | Lists all defined seats and their current occupant player ID (`0` when empty). |
| `onSit` | `object:onSit(fn: (player: Player, seatId: string) -> ())` | Called when a player sits in a chair on this object. |
| `onStand` | `object:onStand(fn: (player: Player, seatId: string) -> ())` | Called when a player stands up (or disconnects) from a chair on this object. |
| `addControl` | `object:addControl(partNameOrId: string \| number, mode: "joystick" \| "lever" \| "button", opts?: { reach?: number, maxTiltDeg?: number, minDeg?: number, maxDeg?: number, springReturn?: boolean, axis?: string }) -> boolean` | Marks a named mesh part (e.g. `"CyclicStick"`, `"CollectiveLever"`) as physically grabbable by headset hands (left/right Vision Pro pinch) and close-range pointer drag. |
| `clearControls` | `object:clearControls()` | Unregisters all physical hand-control parts on this object. |
| `onControl` | `object:onControl(partNameOrId: string \| number, fn: (player: Player, x: number, y: number, active: boolean) -> ())` | Receives normalized deflection (`x`, `y` in `-1..1` for joysticks, `y` in `0..1` for levers) and `active` (`true` while held, `false` on release). |

### 4.2 Physics, Collisions & Rigid-Body Motion

| Method | Signature | Description |
|---|---|---|
| `setPhysical` | `object:setPhysical(enabled: boolean) -> boolean` | Switches between dynamic rigid-body physics (`Hold::Loose`) and fixed static (`Hold::Fixed`). |
| `isPhysical` | `object:isPhysical() -> boolean` | Returns `true` if the object is currently dynamic (`Hold::Loose`). |
| `setCollidable` | `object:setCollidable(enabled: boolean) -> boolean` | Toggles whole-object collision (`false` = `Hold::Phantom` walk-through; `true` = restores `Fixed`/`Loose`). |
| `isCollidable` | `object:isCollidable() -> boolean` | Returns `true` if the object is not `Hold::Phantom`. |
| `setInteractable` | `object:setInteractable(enabled: boolean) -> boolean` | Allows or locks physical hand-grabbing / manipulation by players. |
| `isInteractable` | `object:isInteractable() -> boolean` | Returns `true` if players may physically grab the object. |
| `position` | `object:position() -> (number, number, number)` | Returns `(x, y, z)` position of the object. |
| `velocity` | `object:velocity() -> (number, number, number)` | Returns linear velocity `(vx, vy, vz)` in local north-up frame (m/s). |
| `setVelocity` | `object:setVelocity(vx: number, vy: number, vz: number) -> boolean` | Sets linear velocity in m/s. |
| `angularVelocity` | `object:angularVelocity() -> (number, number, number)` | Returns angular velocity `(wx, wy, wz)` in rad/s. |
| `setAngularVelocity` | `object:setAngularVelocity(wx: number, wy: number, wz: number) -> boolean` | Sets angular velocity in rad/s. |
| `applyImpulse` | `object:applyImpulse(ix: number, iy: number, iz: number) -> boolean` | Applies a world-frame linear impulse (N·s). |
| `applyForce` | `object:applyForce(fx: number, fy: number, fz: number) -> boolean` | Applies a world-frame force for one step (N). |
| `applyLocalForce` | `object:applyLocalForce(fx: number, fy: number, fz: number) -> boolean` | Applies a force in the object's local coordinate frame (N). |
| `applyTorque` | `object:applyTorque(tx: number, ty: number, tz: number) -> boolean` | Applies a world-frame torque (N·m). |
| `applyLocalTorque` | `object:applyLocalTorque(tx: number, ty: number, tz: number) -> boolean` | Applies a torque in the object's local coordinate frame (N·m). |

### 4.3 Constrained Hand-Control Joints & Rotorcraft Flight

| Method | Signature | Description |
|---|---|---|
| `setHinge` | `object:setHinge(minDeg: number, maxDeg: number, spring?: number, damping?: number) -> boolean` | Constrains the object to a 1-axis hinge (`±175°` max). `spring` defaults to `0` (friction hold, ideal for collective/throttle levers); `damping` defaults to `10`. Automatically enables interaction. |
| `setGimbal` | `object:setGimbal(maxPitchDeg: number, maxRollDeg: number, spring?: number, damping?: number) -> boolean` | Constrains the object to a 2-axis circular cone (`<= 85°` per axis). `spring` defaults to `40` (self-centering, ideal for helicopter cyclic sticks); `damping` defaults to `12`. |
| `setSlider` | `object:setSlider(minMetres: number, maxMetres: number, spring?: number, damping?: number) -> boolean` | Constrains the object to a 1-axis linear rail (`±10 m` max). `spring` defaults to `0`; `damping` defaults to `10`. |
| `clearJoint` | `object:clearJoint()` | Removes any active hand-control joint constraint. |
| `jointA` | `object:jointA() -> number` | Primary joint axis reading normalized to `[-1, 1]`. |
| `jointB` | `object:jointB() -> number` | Secondary joint axis reading normalized to `[-1, 1]` (for gimbals). |
| `jointUnitA` | `object:jointUnitA() -> number` | Primary joint axis reading normalized to `[0, 1]` (ideal for throttles/collectives). |
| `jointUnitB` | `object:jointUnitB() -> number` | Secondary joint axis reading normalized to `[0, 1]`. |
| `setRotorcraft` | `object:setRotorcraft(maxThrustN: number, pitchTorqueNm: number, rollTorqueNm: number, yawTorqueNm: number) -> boolean` | Enables helicopter rotorcraft aerodynamics and auto-leveling/drag scaled to `maxThrustN` (up to `1,000,000`). |
| `setRotorControls` | `object:setRotorControls(collective: number, pitch: number, roll: number, yaw: number) -> boolean` | Sets live rotorcraft control inputs: `collective` clamped to `[0, 1]`; `pitch`, `roll`, `yaw` clamped to `[-1, 1]`. |

### 4.4 Presentation, Basic Motion & Persistence

| Method | Signature | Description |
|---|---|---|
| `moveTo` | `object:moveTo(x: number, y: number, z: number, seconds: number)` | Smoothly moves the object to `(x, y, z)` over `seconds`. |
| `turnTo` | `object:turnTo(degrees: number, seconds: number)` | Smoothly turns the object's yaw to `degrees` over `seconds`. |
| `spin` | `object:spin(degreesPerSecond: number)` | Continuously spins the object around Y at `degreesPerSecond`. |
| `open` / `close` | `object:open()`, `object:close()` | Basic open/close state toggle. |
| `setColor` | `object:setColor(r: number, g: number, b: number)` | Sets RGB tint color (`0..1`). |
| `light` | `object:light(on: boolean)` | Toggles object illumination. |
| `setText` | `object:setText(text: string)` | Sets floating text label on the object. |
| `playSound` | `object:playSound(name: string)` | Triggers a named sound effect on the object. |
| `addOption` | `object:addOption(label: string)` | Adds a custom option row to the object's right-click/pinch menu (delivers `onMenuOption`). |
| `setNear` | `object:setNear(metres: number)` | Sets the proximity trigger radius for `onPlayerNear` / `onPlayerFar`. |
| `save` | `object:save(key: string, value: boolean \| number \| string)` | Saves a persistent scalar value under `key` on this object. |
| `saved` | `object:saved(key: string, defaultValue?: any) -> any` | Loads the saved value for `key`, or returns `defaultValue` if absent. |

### 4.5 Inventory, Wearables & Player Discovery

| Method | Signature | Description |
|---|---|---|
| `give` | `object:give(player: Player, itemName: string) -> boolean` | Gives an item from the object's inventory to `player`. |
| `attachTo` | `object:attachTo(player: Player, point: string, isHud?: boolean) -> boolean` | Attaches this object to `player` at a valid body or HUD point (`isHud` defaults to `false`). Grants wear-gated `player:*` control permissions while worn. |
| `detach` | `object:detach()` | Detaches the object from its current wearer. |
| `wearer` | `object:wearer() -> Player?` | Returns the `Player` currently wearing this object, or `nil`. |
| `playersNear` | `object:playersNear(radiusMetres?: number) -> { Player }` | Returns an array of `Player` handles within `radiusMetres` (default `16`). |

---

## 5. `player` API

`Player` handles are passed into events (`onClick`, `onTouch`, `onPlayerNear`, `onAttach`, etc.) or
returned by `object:playersNear()` and `object:wearer()`.

### Read-Only Queries (Always Allowed)

| Method | Signature | Description |
|---|---|---|
| `id` | `player:id() -> string` | Stable person identifier string. |
| `name` | `player:name() -> string` | Display name of the player. |
| `isOwner` | `player:isOwner() -> boolean` | `true` if this player owns the scripted object. |
| `isFriend` | `player:isFriend() -> boolean` | `true` if this player is a friend of the object's owner. |
| `isWearing` | `player:isWearing() -> boolean` | `true` if this player is currently wearing this object on their avatar or HUD. |
| `position` | `player:position() -> (number, number, number)` | Returns the player's current world position `(x, y, z)`. |

### Wear-Gated Avatar & HUD Controls

> **Security rule:** Every method below returns `false` (no-op) unless **`player:isWearing() == true`**
> (the player is actively wearing this scripted object on their avatar or HUD). Unworn world
> objects can never push, teleport, or hijack a player's HUD.

| Method | Signature | Description |
|---|---|---|
| `applyImpulse` | `player:applyImpulse(ix: number, iy: number, iz: number) -> boolean` | Applies a velocity impulse to the wearing player. |
| `setVelocity` | `player:setVelocity(vx: number, vy: number, vz: number) -> boolean` | Overrides the wearing player's velocity. |
| `moveTo` | `player:moveTo(dx: number, dy: number, dz: number) -> boolean` | Moves the wearing player by local offset `(dx, dy, dz)`. |
| `setGravityScale` | `player:setGravityScale(scale: number) -> boolean` | Scales gravity for the wearing player (clamped to `[0.0, 4.0]`). |
| `showHud` | `player:showHud(hudPoint: string, name: string, text: string) -> boolean` | Shows a HUD panel at one of the 8 HUD anchor points. |
| `hideHud` | `player:hideHud(name: string)` | Hides a previously shown HUD panel by name. |

---

## 6. Valid Attachment Points

Checked automatically by `ScriptChecker` (`W004` warning if unrecognized):

- **Body points (43):** `head_top`, `forehead`, `face`, `left_ear`, `right_ear`, `mouth`, `neck`,
  `chest`, `upper_back`, `lower_back`, `waist_front`, `waist_back`, `left_shoulder`,
  `right_shoulder`, `left_upper_arm`, `right_upper_arm`, `left_wrist`, `right_wrist`, `left_hand`,
  `right_hand`, `left_thumb_tip`, `right_thumb_tip`, `left_index_tip`, `right_index_tip`,
  `left_middle_tip`, `right_middle_tip`, `left_ring_tip`, `right_ring_tip`, `left_little_tip`,
  `right_little_tip`, `left_ring_finger`, `right_ring_finger`, `left_hip`, `right_hip`,
  `left_thigh`, `right_thigh`, `left_ankle`, `right_ankle`, `left_foot`, `right_foot`, `seat`,
  `name_tag`, `body_center`
- **HUD points (8):** `top_left`, `top_center`, `top_right`, `left`, `right`, `bottom_left`,
  `bottom_center`, `bottom_right`

---

## 7. Static Checker Diagnostics (`Check` button in Script IDE)

| Code | Severity | Meaning |
|---|---|---|
| `E001` | Error | Luau syntax/parse error |
| `E002` | Error | Luau bytecode compile error |
| `W001` | Warning | Mutating `object:` or `player:` after `wait()`/`attachTo()`/`showHud()` without re-checking shared state |
| `W002` | Warning | `attachTo` called without defining `onDetach` |
| `W003` | Warning | `attachTo` called without guarding a shared flag (only one player can wear an object at once) |
| `W004` | Warning | Unknown body or HUD attachment point name |
| `W005` | Warning | `while true` loop with no `wait()` inside |
