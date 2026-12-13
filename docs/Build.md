# Build and test

Needs CMake 3.28, Ninja, Python 3 and a C++20 compiler, on macOS or Linux.

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

For the app, see [Run it on Apple Vision Pro](VisionPro.md).

## A world with bots

```sh
build/debug/projects/VWServer/vw_server
build/debug/projects/VWBot/vw_bot --count 20 --seconds 0
```

The world is a smooth ball then; [The planet](Planet.md) says how to run the real one.

Bots are players without a headset. They use the same client code as the app.

| `--behaviour` | What they do |
|---|---|
| `stand`, `wander`, `circle` | Stay, stroll, or walk in a circle |
| `show` | The first 16 stand in a half circle 6 to 9 m east of the start and look at it: each of the eight people in their own clothes and in beach clothes. The others stroll around further out. The clothes need `--people` with 16 names and a [server that believes names](#a-world-that-knows-people), or the Nexus network |
| `travel` | Walk away from everyone |
| `teleport` | Cheat, which the server must refuse |
| `mixed` | Some of each |

They also move their hands and their head, as people with a headset do: `--hands mixed` has them
wave, talk, point, look round and bow in turn, `wave`, `talk` and `point` only one of it, and
`off` shows nothing.

`vw_bot` fails when a bot cannot join, misses updates, does not see the others, is moved
back without cheating, cheats and gets away with it, or gets no land to stand on. The test
suite runs the same check as `Headless.ServerAndBots`.

With `--echo-after 2` each bot near you sends back two seconds later what you said. So you
can try out voices alone:

```sh
build/debug/projects/VWBot/vw_bot --count 1 --seconds 0 --behaviour stand --echo-after 2
```

## The server's address

- Clients connect over TCP and UDP on the same port, 7777 unless you pass `--port`.
- These plain sockets have no encryption or sign-in. That comes from the WireGuard tunnel of
  the [Nexus network](Nexus.md), so `vw_server` listens only to its own machine.
- To try a headset in your own network, add `--listen 0.0.0.0 --unencrypted-test yes`.
  Everyone there can then read and change everything that is sent.

## A world that knows people

Over plain sockets everyone is a guest, who owns no land and has no friends. To try both,
start `build/debug/projects/VWBot/vw_trusting_server` instead, with the same options, and
the app with `-TestPerson Ada`.

That server believes every name. So it listens only on this machine or in a home network,
where it forgets land and friends when it stops. With `--things 25600` the land around the start is full of
things before anybody comes.

```sh
build/debug/projects/VWBot/vw_bot --people Grace,Alan,Katherine --agree-after 2 --answer-after 2
```

These people agree two seconds after you ask them to be friends, and let you come to them.
The one closest to you also answers now and then when you write to those nearby. Do not give
one of them your own name, as the same name is the same person.

To see something that another person imported, let two of them play it in a city that nobody has
yet. Ida puts a table there, and Max fetches all that it takes to draw it:

```sh
build/debug/projects/VWBot/vw_story --part import --names Ida,Max --city-x 3 --city-z 4
```

The last two numbers count cities to the east and to the south of where Ida arrives.
