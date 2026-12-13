local now, jobs, seq, worn = 0, {}, 0, nil
local function at(t, f) seq += 1; table.insert(jobs, {t = t, n = seq, f = f}) end
local function go(co, ...) local ok, r = coroutine.resume(co, ...); if not ok then print(now, "ERROR", r) elseif coroutine.status(co) ~= "dead" then at(now + r, function() go(co) end) end end
function wait(s) coroutine.yield(s) end
function start(f) go(coroutine.create(f)) end
function time() return now end
function after(s, f) local live = true; at(now + s, function() if live then live = false; start(f) end end); return {cancel = function() live = false end} end
local function ev(f, ...) if f then go(coroutine.create(f), ...) end end
local function say(...) print(string.format("%5.1f", now), ...) end
local P = {}; P.__index = P
function P:id() return self.n end function P:name() return self.n end function P:isFriend() return not self.stranger end function P:isOwner() return self.owner == true end
function P:showHud(p, n, t) say("HUD of " .. self.n, p, t) return true end function P:hideHud(n) say("HUD of " .. self.n, "hidden") end
A, B = setmetatable({n = "A"}, P), setmetatable({n = "B"}, P)
Owner, Stranger = setmetatable({n = "Owner", owner = true}, P), setmetatable({n = "Stranger", stranger = true}, P)
object = setmetatable({}, {__index = function(_, k) return function(_, ...) if k ~= "playSound" and k ~= "setText" then say("object:" .. k, ...) end end end})
function object:detach() local w = worn; if w then worn = nil; say("taken off", w.n); ev(onDetach, w) end end
function object:attachTo(p, q) object:detach(); worn = p; say("put on", p.n); ev(onAttach, p, q) return true end
function send(name, value) say("sent", name, value) end
local kept = {}
function object:save(name, value) kept[name] = value end
function object:saved(name, otherwise) if kept[name] == nil then return otherwise end return kept[name] end
function object:give(p, name) say("asks " .. p.n, name); wait(2); say(if p.refuses then "refused" else "given", p.n, name) return not p.refuses end
function object:setText(text) say("text", (text:gsub("\n", " / "))) end
function play(steps, stop) for _, s in steps do at(s[1], function() say(">> " .. s[2]); s[3]() end) end
  while #jobs > 0 do table.sort(jobs, function(a, b) return if a.t == b.t then a.n < b.n else a.t < b.t end); local j = table.remove(jobs, 1); if j.t > stop then break end; now = j.t; j.f() end end
function fire(f, ...) ev(f, ...) end
