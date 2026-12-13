-- One round that is won, and one that ends too early.
math = setmetatable({random = function() return 3 end}, {__index = math})
play({
    {0, "loaded", function() fire(onLoad, 0) end},
    {1, "A touches", function() fire(onTouch, A) end},
    {4.5, "B touches", function() fire(onTouch, B) end},
    {6, "A touches", function() fire(onTouch, A) end},
    {7, "B touches", function() fire(onTouch, B) end},
}, 60)
--[[ expected
  0.0	>> loaded
  0.0	object:light	false
  0.0	text	Touch to play
  1.0	>> A touches
  1.0	text	Wait for the light
  4.0	object:light	true
  4.5	>> B touches
  4.5	object:light	false
  4.5	text	B: 0.50 s, a new record / Touch to play again
  6.0	>> A touches
  6.0	text	Wait for the light
  7.0	>> B touches
  7.0	object:light	false
  7.0	text	B was too early / Touch to play again
]]
