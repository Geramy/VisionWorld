-- Somebody leaves and comes back before the door has closed, and a stranger is left outside.
play({
    {1, "A comes", function() fire(onPlayerNear, A) end},
    {2, "A goes", function() fire(onPlayerFar, A) end},
    {3, "A comes again", function() fire(onPlayerNear, A) end},
    {4, "A goes", function() fire(onPlayerFar, A) end},
    {10, "a stranger comes", function() fire(onPlayerNear, Stranger) end},
    {11, "a stranger goes", function() fire(onPlayerFar, Stranger) end},
}, 60)
--[[ expected
  1.0	>> A comes
  1.0	object:open
  2.0	>> A goes
  3.0	>> A comes again
  3.0	object:open
  4.0	>> A goes
  7.0	object:close
 10.0	>> a stranger comes
 11.0	>> a stranger goes
]]
