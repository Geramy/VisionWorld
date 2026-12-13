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
