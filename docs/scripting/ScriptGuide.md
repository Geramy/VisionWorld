# Vision World script guide (draft)

The short rule book. [Scripts](../create/Scripts.md) explains everything, with examples. No script runs in the world yet.

Scripts are written in Luau and run on the world server. A script belongs to one object.

## Rules

1. Use only the events and functions listed here, and Luau's `math`, `string` and `table`. Nothing else exists: no `game`, no `workspace`, no `script`, no `:Connect`.
2. An event is a global function with the exact name from the list. Define only the events you need.
3. Keep state in `local` variables at the top of the script.
4. `wait` pauses only the event or thread it is in. Other events keep running meanwhile, so check the state again after a `wait`.
5. Do what was asked and nothing more: no extra texts, lights, colours or menu options.
6. Anyone can touch or use an object. Check `player:isOwner()` before doing something only the owner should do.
7. Remember players by `player:id()`, never by name.
8. Prefer events to `loop`. Use `object:moveTo`, `object:turnTo` and `object:spin` for motion instead of small steps.

## Example

```lua
local visits = 0

function onTouch(player)
    visits += 1
    object:setText(player:name() .. " is visitor " .. visits)
    wait(5)
    object:setText("Touch me")
end
```

## Events

<!-- table: script-events -->

| Event | When |
| --- | --- |
| `onSpawn()` | The object was placed. Once in its life |
| `onLoad(slept: number)` | The script starts or wakes up. `slept` is in seconds, 0 the first time |
| `onUnload()` | The script goes to sleep or is replaced. Save what you need |
| `onTouch(player: Player)` | Somebody touches or uses it |
| `onPlayerNear(player: Player)` | Somebody comes near, see `object:setNear` |
| `onPlayerFar(player: Player)` | That person goes away again, or leaves the world |
| `onSit(player: Player)` | Somebody sits down on it |
| `onStand(player: Player)` | That person gets up |
| `onMenuOption(player: Player, name: string)` | Somebody picks an option added with `object:addOption` |
| `onMessage(name: string, value: Value)` | Another object of the same owner sent a message |
| `onAttach(player: Player, point: string)` | It was put on somebody |
| `onDetach(player: Player)` | It was taken off, by anybody |
| `onCollide(otherId: number, impactSpeed: number)` | Another thing hit this object |
| `onJointChanged(a: number, b: number)` | A player's hand moved this constrained joint control (a and b in -1..1) |
| `canUse(player: Player): boolean` | Answer false to refuse touching and sitting. Answer at once, without `wait` |
| `loop(dt: number)` | Again and again. `dt` is the time since the last call in seconds |

<!-- end -->

## Functions

<!-- table: script-functions -->

| Function | What it does |
| --- | --- |
| `wait(seconds: number)` | Pauses this event or thread. Everything else goes on |
| `after(seconds: number, f: () -> ()): Timer` | Calls `f` once, later. The answer can cancel it |
| `start(f: () -> ())` | Runs `f` beside everything else, as its own thread |
| `time(): number` | Seconds since the world started |
| `send(name: string, value: Value)` | Sends a message to the owner's other objects nearby |
| `print(text: string)` | Writes into the console, which only the owner can read |

<!-- end -->

<!-- table: script-object -->

| Function | What it does |
| --- | --- |
| `object:moveTo(x: number, y: number, z: number, seconds: number)` | Glides there. Metres from where it was placed, y is up |
| `object:turnTo(degrees: number, seconds: number)` | Turns upright to this angle. 0 is how it was placed |
| `object:spin(degreesPerSecond: number)` | Keeps turning. 0 stops it |
| `object:open()` | For doors and lids |
| `object:close()` | For doors and lids |
| `object:setColor(r: number, g: number, b: number)` | Each from 0 to 1 |
| `object:light(on: boolean)` | Switches its light |
| `object:setText(text: string)` | Text on the object. `\n` starts a new line |
| `object:playSound(name: string)` | `"click"`, `"bell"`, `"success"` or `"error"` |
| `object:addOption(name: string)` | Adds an option to its menu |
| `object:setNear(metres: number)` | From how far `onPlayerNear` notices people. 4 m if you say nothing |
| `object:give(player: Player, name: string): boolean` | Offers a copy of a thing that the owner put into this object. False if they said no |
| `object:attachTo(player: Player, point: string): boolean` | Puts it on a point of the body. False if they said no |
| `object:detach()` | Takes it off and puts it back where it was placed |
| `object:save(name: string, value: Value)` | Keeps a value for good, also when the world restarts |
| `object:saved(name: string, otherwise: T): T` | The value kept under this name, or `otherwise` if there is none |
| `object:setPhysical(physical: boolean): boolean` | Turns physics simulation on (dynamic rigid body) or off (fixed solid) |
| `object:setCollidable(collidable: boolean): boolean` | Turns collisions on or off (walk-through phantom when false) |
| `object:setInteractable(interactable: boolean): boolean` | Allows or blocks players grabbing and manipulating this object physically |
| `object:isPhysical(): boolean` | Whether the object is simulated as a physical rigid body |
| `object:isCollidable(): boolean` | Whether walkers and things collide with the object |
| `object:isInteractable(): boolean` | Whether players can grab and manipulate this object physically |
| `object:setVelocity(x: number, y: number, z: number): boolean` | Sets the linear velocity of a physical object in metres per second |
| `object:setAngularVelocity(x: number, y: number, z: number): boolean` | Sets the angular velocity of a physical object in radians per second |
| `object:applyImpulse(x: number, y: number, z: number): boolean` | Applies an instantaneous impulse (N*s) to a physical object |
| `object:applyForce(x: number, y: number, z: number): boolean` | Applies a force (N) to a physical object for one server tick |
| `object:applyLocalForce(x: number, y: number, z: number): boolean` | Applies a force (N) in the object's own axes (+x right, +y up, -z forward) |
| `object:applyTorque(x: number, y: number, z: number): boolean` | Applies a world torque (N*m) to a physical object for one server tick |
| `object:applyLocalTorque(x: number, y: number, z: number): boolean` | Applies a torque (N*m) in the object's own axes (+x pitch up, +y yaw left, -z roll right) |
| `object:setHinge(minDeg: number, maxDeg: number, spring: number, damping: number): boolean` | Turns this object into a constrained hand-operated lever with physical angle stops |
| `object:setGimbal(maxPitchDeg: number, maxRollDeg: number, spring: number, damping: number): boolean` | Turns this object into a constrained 2-axis stick (such as a helicopter cyclic) with circular stops |
| `object:setSlider(minMetres: number, maxMetres: number, spring: number, damping: number): boolean` | Turns this object into a constrained linear rail slider with physical metre stops |
| `object:clearJoint()` | Removes any hand-control joint constraint from this object |
| `object:jointA(): number` | Primary joint axis normalized to -1..1 |
| `object:jointB(): number` | Secondary joint axis normalized to -1..1 (for gimbal sticks) |
| `object:jointUnitA(): number` | Primary joint axis mapped to 0..1 (for levers and throttles) |
| `object:jointUnitB(): number` | Secondary joint axis mapped to 0..1 |
| `object:setRotorcraft(maxThrust: number, pitchTorque: number, rollTorque: number, yawTorque: number): boolean` | Enables helicopter aerodynamics on this physical object |
| `object:setRotorControls(collective: number, pitch: number, roll: number, yaw: number): boolean` | Sets collective (0..1) and cyclic/yaw (-1..1) controls for a rotorcraft |
| `object:playersNear(metres: number): Players` | Lists players within this distance (includes your player and others) |
| `object:wearer(): Player` | The player currently wearing this object on their avatar or HUD, or nil |

<!-- end -->

<!-- table: script-player -->

| Function | What it does |
| --- | --- |
| `player:id(): string` | The same for this person every time, and different for everyone |
| `player:name(): string` | The name above the head. It can change, and two people can have the same |
| `player:isOwner(): boolean` | Whether the object belongs to this person |
| `player:isFriend(): boolean` | Whether this person is a friend of the owner |
| `player:isWearing(): boolean` | Whether this person is wearing this object on their avatar or HUD |
| `player:applyImpulse(x: number, y: number, z: number): boolean` | Pushes the wearer with an impulse; false unless this person wears this object on their avatar or HUD |
| `player:setVelocity(x: number, y: number, z: number): boolean` | Sets the wearer's velocity; false unless this person wears this object on their avatar or HUD |
| `player:moveTo(x: number, y: number, z: number): boolean` | Moves the wearer by this offset in metres; false unless this person wears this object on their avatar or HUD |
| `player:setGravityScale(scale: number): boolean` | Scales gravity for the wearer (0 to 4); false unless this person wears this object on their avatar or HUD |
| `player:showHud(point: string, name: string, text: string): boolean` | Shows or changes a text in this person's own view. False if they are not wearing it or said no |
| `player:hideHud(name: string)` | Takes that text away |

<!-- end -->

<!-- table: script-timer -->

| Function | What it does |
| --- | --- |
| `timer:cancel()` | Forgets the timer. Does nothing if it is over |

<!-- end -->

## Points

Body points are seen by everybody. HUD points are seen only by that player. Pictures of all body points are in [AttachThings.md](../avatar/AttachThings.md).

- **Body:** `"head_top"`, `"forehead"`, `"face"`, `"left_ear"`, `"right_ear"`, `"mouth"`, `"neck"`, `"chest"`, `"upper_back"`, `"lower_back"`, `"waist_front"`, `"waist_back"`, `"left_shoulder"`, `"right_shoulder"`, `"left_upper_arm"`, `"right_upper_arm"`, `"left_wrist"`, `"right_wrist"`, `"left_hand"`, `"right_hand"`, `"left_thumb_tip"`, `"right_thumb_tip"`, `"left_index_tip"`, `"right_index_tip"`, `"left_middle_tip"`, `"right_middle_tip"`, `"left_ring_tip"`, `"right_ring_tip"`, `"left_little_tip"`, `"right_little_tip"`, `"left_ring_finger"`, `"right_ring_finger"`, `"left_hip"`, `"right_hip"`, `"left_thigh"`, `"right_thigh"`, `"left_ankle"`, `"right_ankle"`, `"left_foot"`, `"right_foot"`, `"seat"`, `"name_tag"`, `"body_center"`
- **HUD:** `"top_left"`, `"top_center"`, `"top_right"`, `"left"`, `"right"`, `"bottom_left"`, `"bottom_center"`, `"bottom_right"`

The first `attachTo` or `showHud` for a player asks that player and waits for the answer. Players can take anything off and hide any text at any time, so handle `false` and `onDetach`.
