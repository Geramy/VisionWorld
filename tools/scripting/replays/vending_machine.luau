-- The last cup goes to one of two. Who says no keeps the right to one. Only the owner fills up.
object:save("left", 1)
play({
    {0, "loaded", function() fire(onLoad, 0) end},
    {1, "B touches and will refuse", function() B.refuses = true; fire(onTouch, B) end},
    {2, "A touches meanwhile", function() fire(onTouch, A) end},
    {4, "A touches", function() fire(onTouch, A) end},
    {7, "A touches again", function() fire(onTouch, A) end},
    {8, "A wants to fill up", function() fire(onMenuOption, A, "Fill up") end},
    {9, "the owner fills up", function() fire(onMenuOption, Owner, "Fill up") end},
    {10, "A touches again", function() fire(onTouch, A) end},
}, 60)
--[[ expected
  0.0	>> loaded
  0.0	text	Free cups: 1
  1.0	>> B touches and will refuse
  1.0	asks B	Cup
  2.0	>> A touches meanwhile
  3.0	refused	B	Cup
  3.0	text	Free cups: 1
  4.0	>> A touches
  4.0	asks A	Cup
  6.0	given	A	Cup
  6.0	text	Empty, sorry
  7.0	>> A touches again
  8.0	>> A wants to fill up
  9.0	>> the owner fills up
  9.0	text	Free cups: 20
 10.0	>> A touches again
]]
