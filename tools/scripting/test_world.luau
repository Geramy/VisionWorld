local now, jobs, seq, worn = 0, {}, 0, nil
local function at(t, f) seq += 1; table.insert(jobs, {t = t, n = seq, f = f}) end
local function go(co, ...) local ok, r = coroutine.resume(co, ...); if not ok then print(now, "ERROR", r) elseif coroutine.status(co) ~= "dead" then at(now + r, function() go(co) end) end end
function wait(s) coroutine.yield(s) end
function start(f) go(coroutine.create(f)) end
function time() return now end
local function ev(f, ...) if f then go(coroutine.create(f), ...) end end
local function say(...) print(string.format("%5.1f", now), ...) end
local P = {}; P.__index = P
function P:id() return self.n end function P:name() return self.n end function P:isFriend() return true end function P:isOwner() return false end
function P:showHud(p, n, t) say("HUD of " .. self.n, p, t) return true end function P:hideHud(n) say("HUD of " .. self.n, "hidden") end
A, B = setmetatable({n = "A"}, P), setmetatable({n = "B"}, P)
object = setmetatable({}, {__index = function(_, k) return function(_, ...) if k ~= "playSound" and k ~= "setText" then say("object:" .. k, ...) end end end})
function object:detach() local w = worn; if w then worn = nil; say("taken off", w.n); ev(onDetach, w) end end
function object:attachTo(p, q) object:detach(); worn = p; say("put on", p.n); ev(onAttach, p, q) return true end
function play(steps, stop) for _, s in steps do at(s[1], function() say(">> " .. s[2]); s[3]() end) end
  while #jobs > 0 do table.sort(jobs, function(a, b) return if a.t == b.t then a.n < b.n else a.t < b.t end); local j = table.remove(jobs, 1); if j.t > stop then break end; now = j.t; j.f() end end
function fire(f, ...) ev(f, ...) end
