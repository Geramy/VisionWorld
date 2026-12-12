local wearer = nil

function onSpawn()
    object:addOption("Try on hat")
    object:setText("Try my hat")
end

function onMenuOption(player, name)
    if name ~= "Try on hat" then return end
    if wearer then
        object:playSound("error")
        return
    end

    if not object:attachTo(player, "head_top") then
        object:playSound("error")
        return
    end

    wearer = player
    object:setText(player:name() .. " is trying the hat")

    local left = 60
    while left > 0 do
        wait(1)
        if wearer ~= player then return end
        left -= 1
        player:showHud("top_center", "hat", left .. " s left")
    end

    wearer = nil
    player:hideHud("hat")
    object:detach()
    object:playSound("success")
    object:setText("Try my hat")
end

function onDetach(player)
    if wearer ~= player then return end
    wearer = nil
    player:hideHud("hat")
    object:setText("Try my hat")
end
