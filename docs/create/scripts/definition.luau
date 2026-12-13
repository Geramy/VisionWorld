--!strict
-- Everything a script can use, for people, for editors and for checking. The tables in the guides are
-- made from this file. DESIGN: no script runs in the world yet, and names can still change.

export type Value = boolean | number | string

export type Timer = {
    cancel: (self: Timer) -> (), -- Forgets the timer. Does nothing if it is over
}

export type Player = {
    id: (self: Player) -> string, -- The same for this person every time, and different for everyone
    name: (self: Player) -> string, -- The name above the head. It can change, and two people can have the same
    isOwner: (self: Player) -> boolean, -- Whether the object belongs to this person
    isFriend: (self: Player) -> boolean, -- Whether this person is a friend of the owner
    showHud: (self: Player, point: string, name: string, text: string) -> boolean, -- Shows or changes a text in this person's own view. False if they said no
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
