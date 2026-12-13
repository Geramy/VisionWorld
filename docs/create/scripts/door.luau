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
