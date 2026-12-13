-- The button on the upper floor. It calls the lift, which is another object of yours.
function onTouch(player)
    object:playSound("click")
    send("lift", "up")
end
