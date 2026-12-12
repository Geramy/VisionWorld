local busy = {}

function onSpawn()
    object:addOption("Try on hat")
    object:setText("Try my hat")
end

function onMenuOption(player, name)
    if name ~= "Try on hat" then return end
    local id = player:id()
    if busy[id] then return end
    busy[id] = true

    if not object:attachTo(player, "head_top") then
        busy[id] = nil
        object:playSound("error")
        return
    end

    object:setText(player:name() .. " is trying the hat")
    local left = 60
    while left > 0 do
        wait(1)
        left -= 1
        player:showHud("top_center", "hat", left .. " s left")
    end

    busy[id] = nil
    player:hideHud("hat")
    object:detach()
    object:playSound("success")
    object:setText("Try my hat")
end

function onDetach(player)
    local id = player:id()
    if not busy[id] then return end
    busy[id] = nil
    player:hideHud("hat")
    object:setText("Try my hat")
end
