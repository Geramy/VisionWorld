# Vision World script guide (draft)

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

| Event | When |
|---|---|
| `onSpawn()` | The object was placed |
| `onLoad(slept)` | The script starts or wakes; `slept` is in seconds |
| `onTouch(player)` | Someone touches it |
| `onPlayerNear(player)` | Someone comes within 4 m |
| `onPlayerFar(player)` | That person goes away again, or leaves the world |
| `onSit(player)`, `onStand(player)` | Someone sits down or gets up |
| `onMenuOption(player, name)` | Someone picks an option added with `object:addOption` |
| `onMessage(name, value)` | Another object of the same owner sent a message |
| `canUse(player): boolean` | Return false to refuse touching and sitting |
| `loop(dt)` | Again and again; `dt` is the time since the last call in seconds |

## Functions

| Function | What it does |
|---|---|
| `wait(seconds)` | Pauses this event or thread |
| `start(f)` | Runs `f` as its own thread |
| `time(): number` | Seconds since the world started |
| `print(text)` | Writes to the owner's console |
| `send(name, value)` | Sends a message to the owner's other objects nearby |
| `object:open()`, `object:close()` | For doors and lids |
| `object:moveTo(x, y, z, seconds)` | Moves smoothly, in metres from where it was placed |
| `object:turnTo(degrees, seconds)` | Turns smoothly to an angle |
| `object:spin(degreesPerSecond)` | Keeps turning; 0 stops |
| `object:setColor(r, g, b)` | Each from 0 to 1 |
| `object:light(on)` | Switches its light |
| `object:setText(text)` | Text on the object; `\n` starts a new line |
| `object:playSound(name)` | `"click"`, `"bell"`, `"success"` or `"error"` |
| `object:addOption(name)` | Adds an option to its menu |
| `player:name(): string`, `player:id(): string` | Shown name; lasting id |
| `player:isFriend(): boolean`, `player:isOwner(): boolean` | Friend of the owner; the owner |
