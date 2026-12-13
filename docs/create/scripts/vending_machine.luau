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
