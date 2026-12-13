-- The lamp is switched on, sleeps, and is still on.
play({
    {0, "loaded", function() fire(onLoad, 0) end},
    {1, "A touches", function() fire(onTouch, A) end},
    {100, "wakes", function() fire(onLoad, 90) end},
}, 200)
--[[ expected
  0.0	>> loaded
  0.0	object:light	false
  0.0	object:setColor	0.3	0.3	0.3
  1.0	>> A touches
  1.0	object:light	true
  1.0	object:setColor	1	0.85	0.6
100.0	>> wakes
100.0	object:light	true
100.0	object:setColor	1	0.85	0.6
]]
