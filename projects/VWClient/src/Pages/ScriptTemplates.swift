/// Built-in starter Luau scripts for Object Edit Mode's Scripts tab.
enum ScriptTemplates {
    static let blank = """
--!strict
-- @name main.luau
function onTick(dt)
end
"""

    static let helicopterTwoSeat = """
--!strict
-- @name helicopter.luau
-- Vision World All-in-One 2-Seat Helicopter Script (single file — no other scripts needed)
object:setRotorcraft(44000, 18000, 14000, 12000)

-- Two cockpit seats (pilot + copilot); clicking Sit picks the first available chair
object:addSeat("pilot", 0.79, -1.78, 3.65, 180)
object:addSeat("copilot", -0.15, -1.78, 3.65, 180)

-- Physical Vision Pro hand controls (plus close-range Mac/iOS pointer drag)
object:addControl("CyclicStick", "joystick", { minX = -25, maxX = 25, minY = -25, maxY = 25, reach = 0.95 })
object:addControl("CollectiveLever", "lever", { minX = 0, maxX = -40, reach = 0.85 })

local doorOpen, engineRunning = false, false
local collective, pitch, roll, yaw = 0.0, 0.0, 0.0, 0.0

local function applyFlight()
    object:setRotorControls(collective, pitch, roll, yaw)
end

local function refreshMenu()
    local items = {
        { id = "sit", label = "Sit", symbol = "chair" },
        { id = "door", label = if doorOpen then "Close Door" else "Open Door",
          symbol = if doorOpen then "door.left.hand.closed" else "door.left.hand.open" },
        { id = "engine", label = if engineRunning then "Stop Engine" else "Start Engine",
          symbol = if engineRunning then "stop.circle" else "fan.fill" },
    }
    if engineRunning then
        table.insert(items, { id = "climb", label = "Lift Off / Climb", symbol = "arrow.up.circle" })
        table.insert(items, { id = "hover", label = "Hover", symbol = "equal.circle" })
        table.insert(items, { id = "land", label = "Descend / Land", symbol = "arrow.down.circle" })
    end
    object:setMenu(items)
end

local function toggleDoor()
    doorOpen = not doorOpen
    object:playAnimation(if doorOpen then "OpenDoor" else "CloseDoor", false, 1.0)
    object:setPartSolid("CabinDoor", not doorOpen)
    refreshMenu()
end

local function setEngine(on: boolean)
    if engineRunning == on then return end
    engineRunning = on
    if engineRunning then
        object:playAnimation("SpinRotors", true, 3.0)
        collective = 0.42
    else
        object:stopAnimation("SpinRotors")
        collective, pitch, roll, yaw = 0.0, 0.0, 0.0, 0.0
    end
    applyFlight()
    refreshMenu()
end

refreshMenu()

object:onMenuAction(function(player, actionId: string)
    if actionId == "sit" then
        local seat = object:sit(player)
        print(if seat then ("Seated in " .. seat) else "Both seats are occupied")
    elseif actionId == "door" then toggleDoor()
    elseif actionId == "engine" then setEngine(not engineRunning)
    elseif actionId == "climb" and engineRunning then collective = 0.65; applyFlight()
    elseif actionId == "hover" and engineRunning then collective = 0.46; pitch = 0.0; roll = 0.0; applyFlight()
    elseif actionId == "land" and engineRunning then collective = 0.30; applyFlight()
    end
end)

object:onControl("CyclicStick", function(_p, x: number, y: number, active: boolean)
    if not engineRunning then return end
    roll = if active then x else 0.0
    pitch = if active then y else 0.0
    applyFlight()
end)

object:onControl("CollectiveLever", function(_p, x: number, _y: number, _active: boolean)
    if not engineRunning and x > 0.15 then setEngine(true) end
    collective = x
    applyFlight()
end)

object:onPartClick("CabinDoor", function(_p, _name, _id) toggleDoor() end)

function onSit(_p, seatId: string)
    print("Seated in " .. seatId .. " — pinch CyclicStick or CollectiveLever to fly!")
end

function onStand(_p, seatId: string)
    print("Stood up from " .. seatId)
end
"""
}
