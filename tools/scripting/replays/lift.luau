-- Two touches quickly, then a call from the floor where the lift is already, then one from the other.
play({
    {1, "A touches", function() fire(onTouch, A) end},
    {2, "B touches", function() fire(onTouch, B) end},
    {8, "called up", function() fire(onMessage, "lift", "up") end},
    {9, "called down", function() fire(onMessage, "lift", "down") end},
}, 60)
--[[ expected
  1.0	>> A touches
  1.0	object:moveTo	0	4	0	5
  2.0	>> B touches
  8.0	>> called up
  9.0	>> called down
  9.0	object:moveTo	0	0	0	5
]]
