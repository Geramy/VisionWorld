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
| `onAttach(player, point)`, `onDetach(player)` | It was put on someone, or taken off |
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
| `object:attachTo(player, point): boolean` | Puts it on a body point; false if the player said no |
| `object:detach()` | Takes it off and puts it back where it was placed |
| `player:showHud(point, name, text): boolean` | Shows or changes a text in that player's own view; false if the player said no |
| `player:hideHud(name)` | Removes that text |

## Points

Body points are seen by everybody. HUD points are seen only by that player. Pictures of all body points are in [AttachThings.md](../avatar/AttachThings.md).

- **Body:** `"head_top"`, `"forehead"`, `"face"`, `"left_ear"`, `"right_ear"`, `"mouth"`, `"neck"`, `"chest"`, `"upper_back"`, `"lower_back"`, `"waist_front"`, `"waist_back"`, `"left_shoulder"`, `"right_shoulder"`, `"left_upper_arm"`, `"right_upper_arm"`, `"left_wrist"`, `"right_wrist"`, `"left_hand"`, `"right_hand"`, `"left_thumb_tip"`, `"right_thumb_tip"`, `"left_index_tip"`, `"right_index_tip"`, `"left_middle_tip"`, `"right_middle_tip"`, `"left_ring_tip"`, `"right_ring_tip"`, `"left_little_tip"`, `"right_little_tip"`, `"left_ring_finger"`, `"right_ring_finger"`, `"left_hip"`, `"right_hip"`, `"left_thigh"`, `"right_thigh"`, `"left_ankle"`, `"right_ankle"`, `"left_foot"`, `"right_foot"`, `"seat"`, `"name_tag"`, `"body_center"`
- **HUD:** `"top_left"`, `"top_center"`, `"top_right"`, `"left"`, `"right"`, `"bottom_left"`, `"bottom_center"`, `"bottom_right"`

The first `attachTo` or `showHud` for a player asks that player and waits for the answer. Players can take anything off and hide any text at any time, so handle `false` and `onDetach`.
