# Scripts

> **This is the design. No script runs in the world yet.** You can read it, write scripts by it and check
> them on your computer. Names may still change before the first script runs.

A script makes an object do something: a door opens, a lamp remembers that it was on, a game counts
points. You write it in [Luau](https://luau.org), a small and friendly language that grew out of
Lua.

## The first script

```lua
local visits = 0

function onTouch(player)
    visits += 1
    object:setText(player:name() .. " is visitor " .. visits)
end
```

Whenever somebody touches the object, the world calls `onTouch` and says who it was. That is the
whole idea: **you write what happens when something happens.**

## How scripts work

- **A script belongs to one object.** `object` is that one. A hundred equal lamps share one script,
  but each has its own values.
- **It runs on the world's server only.** The devices of the people get the result: a movement, a
  colour, a text. So everybody sees the same, and nobody can cheat by changing their app.
- **It sleeps most of the time.** It only works when an event comes.
- **One thing at a time.** Two events of one object never run in the same moment. But while one of
  them waits, others may run.
- **There is only what stands on this page,** and Luau's own `math`, `string` and `table`. No files,
  no internet, no other people's objects.

## The life of a script

| When | What is called | What to do there |
|---|---|---|
| The object is placed | `onSpawn`, once in its life, then `onLoad(0)` | Add the options of its menu |
| People are near | The events below | The work |
| Nobody is near for a while | `onUnload`, then the script sleeps. Its threads, timers and `local` values are gone | Save what you need |
| Somebody comes | The script starts from the top, then `onLoad(slept)` | Read what you saved |
| You change the script | `onUnload` in the old one, `onLoad` in the new one | Nothing more |
| The object is taken away | It sleeps. What it saved stays with it | |

## Events

Write a function with exactly this name. Write only those that you need. A wrong name, such as
`onTuch`, is found by the check.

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

You need not write the types of `player` and the others: the world knows what it hands over.

## Functions

Lengths are in **metres**, times in **seconds**, angles in **degrees**, colours from **0 to 1**.

### For time and messages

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

<!-- table: script-timer -->

| Function | What it does |
| --- | --- |
| `timer:cancel()` | Forgets the timer. Does nothing if it is over |

<!-- end -->

### For the object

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

### For a person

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

The points for `attachTo` and `showHud` are in the [script
guide](../scripting/ScriptGuide.md#points), and pictures of them in [Attach
things](../avatar/AttachThings.md).

## Values and types

| Type | Example |
|---|---|
| `boolean` | `true`, `false` |
| `number` | `4`, `0.5` |
| `string` | `"Hello"` |
| `nil` | Nothing there |
| table | `{}`, a list or a set of pairs |
| `Player`, `Timer` | Given to you by the world |

Types are found by themselves. Only a value that is empty at first needs help, because nobody can
guess what will come:

```lua
local closing: Timer? = nil
```

The question mark means "or nothing".

## Movement

Say **where to and how long**, not every small step:

```lua
object:moveTo(0, 4, 0, 5) -- 4 m up in 5 seconds
object:spin(10)           -- 10 degrees each second, until you say 0
```

Each headset then draws the movement smoothly by itself, at its full speed. A `loop` that moves the
object a little each time would stutter and cost far more messages.

`moveTo` does not wait until the thing has arrived. If something should happen then, write `wait`
with the same time.

## Waiting, and what can happen meanwhile

`wait(3)` stops only this event. Meanwhile somebody may touch the object again, go away, or take it
off. Asking a person something, as `attachTo`, `showHud` and `give` do, is a wait as well. It is the
most common mistake in scripts, and there are three ways out:

1. **Set a mark before you wait,** such as `isMoving = true`, and look at it at the start.
2. **Look again after the wait** whether everything is still as it was.
3. **Use `after`** when something may be called off, and cancel the old timer.

## Keeping values

`local` values are lost when the script sleeps. Keep what matters:

```lua
object:save("record", 12.5)
local record = object:saved("record", 60) -- 60 if there is none yet
```

A value can be a `boolean`, a `number` or a `string`. It stays with the object, also when the world
restarts.

Keep only what you need about people. Use `player:id()` and never the name.

## Objects that talk to each other

`send("lift", "up")` goes to the other objects **of the same owner** nearby. Each that has
`onMessage` hears it and looks at the name whether it is meant. Objects of other people neither hear
it nor can send to yours.

## When something goes wrong

- **Before it runs:** the check finds wrong names, wrong types and missing values, with the line.
- **While it runs:** an error ends only this event. Others go on, and the script keeps running. The
  line and the reason are in the console, which only the owner can read.
- **Something is refused:** `attachTo`, `showHud` and `give` ask the person first. They answer
  `false` if the person said no. That is not an error, so always look at the answer.
- **The person is gone:** functions for somebody who has left do nothing, and those that answer say
  `false`.

## Time and memory

Scripts share one server, so each gets a fair part. Over it, a script is first **slowed**, then
**stopped**, and its owner reads why. Others do not notice. A loop without `wait` cannot freeze the
world either.

How much a script gets will be measured before the first one runs, and then stands here. What will
always be light:

- Events instead of `loop`. A sleeping script costs no computing time.
- If you need `loop`, do little in it.
- One message when something changes, not one each second.
- Tables that do not grow for ever. Remove people who have gone.

## Who may do what

| | |
|---|---|
| Write or change the script | Only the owner of the object, and those whom they allow |
| Touch and use the object | Everybody, unless `canUse` answers `false` |
| Put something on a person, or a text in their view | Only after that person said yes. They can take it off at any time |
| Move, push or hurt other people | No. Games may allow it later, on land where people go for that |
| Know where somebody looks, their face, their hands, their room or their device | Never. A script does not get it |

So check `player:isOwner()` before anything that only you should do. Everybody can pick an option of
the menu.

## Examples

All of them are checked by Luau's own type checker, and played through with pretend people. The
files are in [scripts](scripts).

### A door for friends

It shows how to call something off: if the last friend comes back within three seconds, the door
stays open.

<!-- table: example-door -->


```lua
-- A door that opens for friends and closes when the last one has gone.
local inside = {}
local closing: Timer? = nil

function onPlayerNear(player)
    if not player:isFriend() and not player:isOwner() then
        return
    end
    inside[player:id()] = true
    if closing then
        closing:cancel()
        closing = nil
    end
    object:open()
end

function onPlayerFar(player)
    if not inside[player:id()] then
        return
    end
    inside[player:id()] = nil
    if next(inside) == nil then
        closing = after(3, function()
            closing = nil
            object:close()
        end)
    end
end
```

<!-- end -->

### A lamp that remembers

<!-- table: example-lamp -->


```lua
-- A lamp with a switch. It remembers whether it was on.
local isOn = false

local function show()
    object:light(isOn)
    if isOn then
        object:setColor(1, 0.85, 0.6)
    else
        object:setColor(0.3, 0.3, 0.3)
    end
end

function onLoad(slept)
    isOn = object:saved("on", false)
    show()
end

function onTouch(player)
    isOn = not isOn
    object:save("on", isOn)
    object:playSound("click")
    show()
end
```

<!-- end -->

### A lift

`isMoving` keeps a second touch from sending it off again. How people ride along is still being
designed.

<!-- table: example-lift -->


```lua
-- A platform that goes up and down between two floors. A touch or a button calls it.
local HEIGHT = 4 -- metres
local SECONDS = 5

local isUp = false
local isMoving = false

local function go()
    if isMoving then
        return
    end
    isMoving = true
    isUp = not isUp
    object:playSound("bell")
    object:moveTo(0, if isUp then HEIGHT else 0, 0, SECONDS)
    wait(SECONDS)
    isMoving = false
end

function onTouch(player)
    go()
end

function onMessage(name, value)
    if name == "lift" and (value == "up") ~= isUp then
        go()
    end
end
```

<!-- end -->

And its button on the upper floor, a second object:

<!-- table: example-lift-button -->


```lua
-- The button on the upper floor. It calls the lift, which is another object of yours.
function onTouch(player)
    object:playSound("click")
    send("lift", "up")
end
```

<!-- end -->

### A vending machine

It puts the cup aside before it asks, so two people never get the last one.

<!-- table: example-vending-machine -->


```lua
-- Gives everybody one free cup a day. The owner fills it up again.
-- It knows how many are left for good, but forgets who had one when it goes to sleep.
local FULL = 20
local DAY = 24 * 60 * 60

local left = FULL
local lastCup = {}
local asking = {}

local function show()
    object:setText(if left > 0 then "Free cups: " .. left else "Empty, sorry")
end

function onSpawn()
    object:addOption("Fill up")
end

function onLoad(slept)
    left = object:saved("left", FULL)
    show()
end

function onTouch(player)
    local id = player:id()
    local last = lastCup[id]
    if asking[id] or left == 0 or (last and time() - last < DAY) then
        object:playSound("error")
        return
    end

    -- The question may take a while. Put the cup aside first, so that nobody else gets the same one.
    asking[id] = true
    left -= 1
    if object:give(player, "Cup") then
        lastCup[id] = time()
        object:playSound("success")
    else
        left += 1
    end
    asking[id] = nil
    object:save("left", left)
    show()
end

function onMenuOption(player, name)
    if name == "Fill up" and player:isOwner() then
        left = FULL
        object:save("left", left)
        show()
    end
end
```

<!-- end -->

### A small game

<!-- table: example-quick-hands -->


```lua
-- A game: wait for the light, then be the first to touch. Too early, and the round is over.
local round: Timer? = nil
local litAt: number? = nil
local record = 60

function onLoad(slept)
    record = object:saved("record", 60)
    object:light(false)
    object:setText("Touch to play")
end

local function finish(text: string)
    if round then
        round:cancel()
        round = nil
    end
    litAt = nil
    object:light(false)
    object:setText(text .. "\nTouch to play again")
end

function onTouch(player)
    if litAt then
        local seconds = time() - litAt
        local text = string.format("%s: %.2f s", player:name(), seconds)
        if seconds < record then
            record = seconds
            object:save("record", record)
            text ..= ", a new record"
        end
        finish(text)
    elseif round then
        finish(player:name() .. " was too early")
    else
        object:setText("Wait for the light")
        round = after(math.random(2, 6), function()
            round = nil
            litAt = time()
            object:light(true)
        end)
    end
end
```

<!-- end -->

## Check your script today

You need our files and Luau's own programs, [from its
makers](https://github.com/luau-lang/luau/releases).

```
python3 tools/scripting/check_types.py luau-analyze my_script.luau
```

It prints nothing when all is well. Otherwise it names the line:

```
my_script.luau:4: TypeError: Key 'nme' not found in table 'Player'
```

Everything that a script can use is in one file: [definition.luau](scripts/definition.luau).
