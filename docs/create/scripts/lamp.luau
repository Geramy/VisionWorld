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
