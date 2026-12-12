local friends = {}

local function friendCount()
    local n = 0
    for _ in pairs(friends) do
        n += 1
    end
    return n
end

function onPlayerNear(player)
    if not player:isFriend() then
        return
    end
    friends[player:id()] = true
    object:open()
end

function onPlayerFar(player)
    friends[player:id()] = nil
    if friendCount() == 0 then
        start(function()
            wait(3)
            if friendCount() == 0 then
                object:close()
            end
        end)
    end
end
