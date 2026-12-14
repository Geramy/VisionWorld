--!strict
-- Everything a script can use, for people, for editors and for checking. The tables in the guides are
-- made from this file. DESIGN: no script runs in the world yet, and names can still change.

export type Value = boolean | number | string
export type Players = { Player }

export type Timer = {
    cancel: (self: Timer) -> (), -- Forgets the timer. Does nothing if it is over
}

export type Player = {
    id: (self: Player) -> string, -- The same for this person every time, and different for everyone
    name: (self: Player) -> string, -- The name above the head. It can change, and two people can have the same
    isOwner: (self: Player) -> boolean, -- Whether the object belongs to this person
    isFriend: (self: Player) -> boolean, -- Whether this person is a friend of the owner
    isWearing: (self: Player) -> boolean, -- Whether this person is wearing this object on their avatar or HUD
    applyImpulse: (self: Player, x: number, y: number, z: number) -> boolean, -- Pushes the wearer with an impulse; false unless this person wears this object on their avatar or HUD
    setVelocity: (self: Player, x: number, y: number, z: number) -> boolean, -- Sets the wearer's velocity; false unless this person wears this object on their avatar or HUD
    moveTo: (self: Player, x: number, y: number, z: number) -> boolean, -- Moves the wearer by this offset in metres; false unless this person wears this object on their avatar or HUD
    setGravityScale: (self: Player, scale: number) -> boolean, -- Scales gravity for the wearer (0 to 4); false unless this person wears this object on their avatar or HUD
    showHud: (self: Player, point: string, name: string, text: string) -> boolean, -- Shows or changes a text in this person's own view. False if they are not wearing it or said no
    hideHud: (self: Player, name: string) -> (), -- Takes that text away
}

export type Object = {
    moveTo: (self: Object, x: number, y: number, z: number, seconds: number) -> (), -- Glides there. Metres from where it was placed, y is up
    turnTo: (self: Object, degrees: number, seconds: number) -> (), -- Turns upright to this angle. 0 is how it was placed
    spin: (self: Object, degreesPerSecond: number) -> (), -- Keeps turning. 0 stops it
    open: (self: Object) -> (), -- For doors and lids
    close: (self: Object) -> (), -- For doors and lids
    setColor: (self: Object, r: number, g: number, b: number) -> (), -- Each from 0 to 1
    light: (self: Object, on: boolean) -> (), -- Switches its light
    setText: (self: Object, text: string) -> (), -- Text on the object. `\n` starts a new line
    playSound: (self: Object, name: string) -> (), -- `"click"`, `"bell"`, `"success"` or `"error"`
    addOption: (self: Object, name: string) -> (), -- Adds an option to its menu
    setNear: (self: Object, metres: number) -> (), -- From how far `onPlayerNear` notices people. 4 m if you say nothing
    give: (self: Object, player: Player, name: string) -> boolean, -- Offers a copy of a thing that the owner put into this object. False if they said no
    attachTo: (self: Object, player: Player, point: string) -> boolean, -- Puts it on a point of the body. False if they said no
    detach: (self: Object) -> (), -- Takes it off and puts it back where it was placed
    save: (self: Object, name: string, value: Value) -> (), -- Keeps a value for good, also when the world restarts
    saved: <T>(self: Object, name: string, otherwise: T) -> T, -- The value kept under this name, or `otherwise` if there is none
    setPhysical: (self: Object, physical: boolean) -> boolean, -- Turns physics simulation on (dynamic rigid body) or off (fixed solid)
    setCollidable: (self: Object, collidable: boolean) -> boolean, -- Turns collisions on or off (walk-through phantom when false)
    setInteractable: (self: Object, interactable: boolean) -> boolean, -- Allows or blocks players grabbing and manipulating this object physically
    isPhysical: (self: Object) -> boolean, -- Whether the object is simulated as a physical rigid body
    isCollidable: (self: Object) -> boolean, -- Whether walkers and things collide with the object
    isInteractable: (self: Object) -> boolean, -- Whether players can grab and manipulate this object physically
    setVelocity: (self: Object, x: number, y: number, z: number) -> boolean, -- Sets the linear velocity of a physical object in metres per second
    setAngularVelocity: (self: Object, x: number, y: number, z: number) -> boolean, -- Sets the angular velocity of a physical object in radians per second
    applyImpulse: (self: Object, x: number, y: number, z: number) -> boolean, -- Applies an instantaneous impulse (N*s) to a physical object
    applyForce: (self: Object, x: number, y: number, z: number) -> boolean, -- Applies a force (N) to a physical object for one server tick
    applyLocalForce: (self: Object, x: number, y: number, z: number) -> boolean, -- Applies a force (N) in the object's own axes (+x right, +y up, -z forward)
    applyTorque: (self: Object, x: number, y: number, z: number) -> boolean, -- Applies a world torque (N*m) to a physical object for one server tick
    applyLocalTorque: (self: Object, x: number, y: number, z: number) -> boolean, -- Applies a torque (N*m) in the object's own axes (+x pitch up, +y yaw left, -z roll right)
    setHinge: (self: Object, minDeg: number, maxDeg: number, spring: number, damping: number) -> boolean, -- Turns this object into a constrained hand-operated lever with physical angle stops
    setGimbal: (self: Object, maxPitchDeg: number, maxRollDeg: number, spring: number, damping: number) -> boolean, -- Turns this object into a constrained 2-axis stick (such as a helicopter cyclic) with circular stops
    setSlider: (self: Object, minMetres: number, maxMetres: number, spring: number, damping: number) -> boolean, -- Turns this object into a constrained linear rail slider with physical metre stops
    clearJoint: (self: Object) -> (), -- Removes any hand-control joint constraint from this object
    jointA: (self: Object) -> number, -- Primary joint axis normalized to -1..1
    jointB: (self: Object) -> number, -- Secondary joint axis normalized to -1..1 (for gimbal sticks)
    jointUnitA: (self: Object) -> number, -- Primary joint axis mapped to 0..1 (for levers and throttles)
    jointUnitB: (self: Object) -> number, -- Secondary joint axis mapped to 0..1
    setRotorcraft: (self: Object, maxThrust: number, pitchTorque: number, rollTorque: number, yawTorque: number) -> boolean, -- Enables helicopter aerodynamics on this physical object
    setRotorControls: (self: Object, collective: number, pitch: number, roll: number, yaw: number) -> boolean, -- Sets collective (0..1) and cyclic/yaw (-1..1) controls for a rotorcraft
    playersNear: (self: Object, metres: number) -> Players, -- Lists players within this distance (includes your player and others)
    wearer: (self: Object) -> Player, -- The player currently wearing this object on their avatar or HUD, or nil
}

export type Events = {
    onSpawn: (() -> ())?, -- The object was placed. Once in its life
    onLoad: ((slept: number) -> ())?, -- The script starts or wakes up. `slept` is in seconds, 0 the first time
    onUnload: (() -> ())?, -- The script goes to sleep or is replaced. Save what you need
    onTouch: ((player: Player) -> ())?, -- Somebody touches or uses it
    onPlayerNear: ((player: Player) -> ())?, -- Somebody comes near, see `object:setNear`
    onPlayerFar: ((player: Player) -> ())?, -- That person goes away again, or leaves the world
    onSit: ((player: Player) -> ())?, -- Somebody sits down on it
    onStand: ((player: Player) -> ())?, -- That person gets up
    onMenuOption: ((player: Player, name: string) -> ())?, -- Somebody picks an option added with `object:addOption`
    onMessage: ((name: string, value: Value) -> ())?, -- Another object of the same owner sent a message
    onAttach: ((player: Player, point: string) -> ())?, -- It was put on somebody
    onDetach: ((player: Player) -> ())?, -- It was taken off, by anybody
    onCollide: ((otherId: number, impactSpeed: number) -> ())?, -- Another thing hit this object
    onJointChanged: ((a: number, b: number) -> ())?, -- A player's hand moved this constrained joint control (a and b in -1..1)
    canUse: ((player: Player) -> boolean)?, -- Answer false to refuse touching and sitting. Answer at once, without `wait`
    loop: ((dt: number) -> ())?, -- Again and again. `dt` is the time since the last call in seconds
}

local object: Object = nil :: any
local wait: (seconds: number) -> () = nil :: any -- Pauses this event or thread. Everything else goes on
local after: (seconds: number, f: () -> ()) -> Timer = nil :: any -- Calls `f` once, later. The answer can cancel it
local start: (f: () -> ()) -> () = nil :: any -- Runs `f` beside everything else, as its own thread
local time: () -> number = nil :: any -- Seconds since the world started
local send: (name: string, value: Value) -> () = nil :: any -- Sends a message to the owner's other objects nearby
local print: (text: string) -> () = nil :: any -- Writes into the console, which only the owner can read
local os, debug, coroutine, require, getfenv, setfenv, loadstring = nil, nil, nil, nil, nil, nil, nil
