-- A game: wait for the light, then be the first to touch. Too early, and the round is over.
local round: Timer? = nil
local litAt: number? = nil
local record = 60

function onLoad(slept)
    record = object:saved("record", 60)
    object:light(false)
    object:setText("Touch to play")
end

local function finish(text: string)
    if round then
        round:cancel()
        round = nil
    end
    litAt = nil
    object:light(false)
    object:setText(text .. "\nTouch to play again")
end

function onTouch(player)
    if litAt then
        local seconds = time() - litAt
        local text = string.format("%s: %.2f s", player:name(), seconds)
        if seconds < record then
            record = seconds
            object:save("record", record)
            text ..= ", a new record"
        end
        finish(text)
    elseif round then
        finish(player:name() .. " was too early")
    else
        object:setText("Wait for the light")
        round = after(math.random(2, 6), function()
            round = nil
            litAt = time()
            object:light(true)
        end)
    end
end
