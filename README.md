# Vision World

A shared virtual world for Apple Vision Pro, with an authoritative C++ server.

## Build

Needs CMake 3.28, Ninja, Python 3 and a C++20 compiler.

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

## Run a server with bots

```sh
build/debug/projects/VWServer/vw_server
build/debug/projects/VWBot/vw_bot --count 20 --seconds 0
```

Bots are players without a headset. They use the same client code as the app.
`--behaviour` picks `stand`, `wander`, `circle`, `travel` (away from everyone),
`teleport` (a cheater that the server must refuse) or `mixed`. `vw_bot` fails
when a bot cannot join, misses updates, does not see the others, is moved back
without cheating, cheats and gets away with it, or gets no land to stand on. The
test suite runs the same check as `Headless.ServerAndBots`.

Clients connect over TCP and UDP on the same port, 7777 unless you pass `--port`.
These plain sockets have no encryption or sign-in: that comes from the WireGuard
tunnel they run through. So `vw_server` listens only to its own machine. To try a
headset in your own network, add `--listen 0.0.0.0 --unencrypted-test yes`; everyone
there can then read and change everything that is sent.

## Play inside the Nexus network

Players and the server meet in the existing Lemonade Nexus network, whose WireGuard
tunnel encrypts everything and shows the server to nobody else. A new app asks the desk
of the world for a Nexus invite over HTTPS, accepts it, and from then on finds the world
by itself. Nobody types a code.

Needs `rustup`. Build the Nexus SDK once, then point the build at it:

```sh
third_party/lemonade-nexus/build.sh macos build/nexus-sdk/macos
cmake --preset release -DVW_NEXUS_SDK_DIR=$PWD/build/nexus-sdk/macos
cmake --build --preset release
```

The server is three programs: `vw_keeper` owns the group of all players and prints the
public key that apps need, `vw_desk` gives new players their invite, and
`vw_server_nexus` runs the world. [docs/Server.md](docs/Server.md) says why, and what to
back up. `vw_bot_nexus` starts as a new app does. Run any of them without options to see
these. For tests without the real network,
`vw_test_network` is a stand-in on this machine; `Nexus.ServerAndBots` uses it. A
debug build, which checks addresses, needs an SDK built with `--sanitize`.

For the app, build the SDK for `visionos` or `visionos-simulator` and configure with
its folder and with `-DVW_DESK=<address of the desk>` and `-DVW_DESK_KEY=<public
key of the keeper>`. The app finds the network by itself and remembers its key. To build the
key in as an extra lock, add `-DVW_NEXUS_KEY=<network key from the server's log>`.

To put the server on Ubuntu 24.04, build it with `tools/deploy/build_server.sh` and
run `tools/deploy/install_server.sh` there. Read [docs/Server.md](docs/Server.md) first:
whoever loses the keeper's identity file loses the group of all players.

## Compute kernels in Loom

Kernels for the M5 can be written in Loom, whose compiler writes Metal libraries. This
is off by default and no kernel of the app uses it yet. Switch it on when configuring:

```sh
cmake --preset xcode -DVW_LOOM=ON
```

The first build gets the compiler at the commit in `cmake/libraries/loom.cmake` and
builds it for this Mac, about a minute on an M5 Max. It is then kept in
`~/Library/Caches/VisionWorld/loom` for all build folders. To put a kernel into the
app, call `vw_add_loom_kernels(VisionWorld src/Work/Move.loom)`.

Kernels are compiled for the M5 alone, and matrix kernels, which use its neural
accelerators, run only there. So every kernel needs a version in Metal's language for
the M2 and for whenever the system refuses the library. Libraries from this compiler
have run on an M5 Mac and in the simulator, never on a real headset.

## Run on Apple Vision Pro

Needs Xcode and `flatc` 25.12.19 on the `PATH`.

```sh
cmake --preset xcode -DVW_APPLE_TEAM=<your team id>
open build/xcode/VisionWorld.xcodeproj
```

Choose the `VisionWorld` scheme and your headset, then press Run. The project is
generated: change `projects/VWClient/VisionWorldApp.cmake`, not the project in
Xcode, and run the first command again after adding a file.

The app joins its server by itself. Choose which one when configuring, with
`-DVW_SERVER_ADDRESS=world.example.com`. Add `:port` when it is not 7777, and put
commas between several to try them in order. Until there is a real server it is
`127.0.0.1`, which in the simulator is the Mac. Development builds, so all but
`Release`, also take `-ServerAddress 192.168.1.20` as a launch argument.

Over plain sockets everyone is a guest, who owns no land and has no friends. To try both,
start `build/debug/projects/VWBot/vw_trusting_server` instead of `vw_server`, with the same
options, and the app with `-TestPerson Ada`. To be Ada without a launch argument, as when
you tap the app's icon, configure it with `-DVW_TEST_PERSON=Ada`; `Release` builds ignore
both. That server believes every name, so it listens only on this machine or in a home
network, where it forgets land and friends when it stops. Any other server turns such an
app away.

`vw_bot --people Grace,Alan,Katherine --agree-after 2` brings people with these names to
that server. They agree two seconds after you ask them to be friends, and let you come to
them. With `--answer-after 2` the one closest to you also answers now and then when you write
to those nearby. Do not give one of them your own name, as the same name is the same person.

In the world, pinch with either hand and move it a little, as if you scrolled: up or
away to walk where you look, down or towards you to walk backwards, clearly sideways to
walk sideways. Walking begins at 8 mm, and 4.5 cm are a normal walk. Let go to stop.
`-WalkingGesture small` or `large` changes how far the hand moves, `-WalkingSpeed slow`
or `fast` changes the speed, and with `-Running YES` a much longer push runs;
`-DarkEdges off` or `strong` changes how the edges of the view darken on the move. To
jump, hop, or swing both hands up quickly while neither pinches; the second needs the
permission to track hands, which the headset asks for. `-JumpByHopping NO` and
`-JumpBySwinging NO` switch them off.

The round buttons at the left of the view open the menu at a page, and the same button
closes it: look at one and pinch. The first, with three lines, opens the first page. A
button is there when its page is; `SideButtons` names them all. `-ButtonsOnRight YES`
puts them at the other side. `-HudSide 39` moves the map, the buttons and all else at the
sides and in the corners out until it ends 39 degrees from the middle of the view; 33 is
usual, and 22 is the least. It ends earlier where not both eyes would see all of it.
`startup.log` tells how much each eye sees.
The menu's settings change how moving feels and hide the map. On a game controller the
left stick walks and the right one turns, and the menu button opens the menu. The simulator has no hands to pinch with, so `-ScriptedWalk YES` plays a walk down
the hill. With `-LogMotion YES` the app writes to `motion.csv` in its Documents folder,
for each frame, where hand and head were and how far the player moved.

A small round map stays in the upper right of the view. It shows 160 m of land around
the player with the direction of their head up, and the people nearby. `-ShowMap NO` hides it.
It starts as a small button: look at that and pinch to unfold it, and again to fold it;
`-MapFolded NO` starts with all of it. The
simulator has no hands for this and for the large map, so `-ScriptedMap YES` plays it all.
`-MapPoint top_left` puts it into another corner of the view, as `HudPoints` names them; `-ShowClock YES` adds the time, and `-ShowHud NO` hides all but warnings and the menu's button.
The same is in the settings.

Pinch and hold still for half a second to see what you can do with the thing that you look
at: the ground, a person, or a place on a map. Pinch one of the rows that appear beside it,
or anything else to put them away. Only what you can do at that moment is there. A hand that
moves walks instead. `-ScriptedHold 8` does this every eight seconds and chooses the first
row, or `-ScriptedHoldRow 2`; `-ScriptedHoldDown 7` and `-ScriptedHoldLeft 10` look that many
degrees down or aside, and `-ScriptedHoldPerson YES` at someone.

The land that you look at lights up at its borders, and the rows say whose it is. Claim free
land by giving it a name: a city is one kilometre long and wide. On your own land, split off
pieces of 32 to 256 m, join pieces that lie side by side, or make one a road, which everyone
may walk. The server decides what you may do, and the app only shows that.

Hold on the small map and choose "Big map" to open a large one in front of you. Pull the
land with one hand, and spread or squeeze it with two, from 300 m to 16 km around the
middle. Pinch the cross, or beside the map, to close it. On both maps you can mark a place.

At a person you can ask to be friends, agree when they asked, or block them and take that
back. Friends are blocked on the Friends page, which asks first. Guests see none of it.

A new option is one `options.add` with what it is for, when it applies and what it does; see
`TravelOptions.cpp`.

`startup.log` in the app's Documents folder says how each launch went: when the window
became active, whether the world opened, when it first drew and how connecting went.
After 20 seconds, every minute and on leaving it says how evenly the frames came. With
`-EnterOnLaunch YES` the app keeps trying to enter until it works.

The entrance window closes in the world and comes back afterwards. `-DrillVisits 10
-DrillSeconds 3` enters and leaves ten times by itself, and with `-DrillEnding system`
the system closes the world each time. `startup.log` then ends with "Drill: done".
`-DrillMenu settings` also opens the menu at that page each time; `home` is the first
page. `-ScriptedButton 6` pinches a button at the side every six seconds, each one twice, and
in between pulls away from it, which must do nothing.

A new page for the menu is one file in `projects/VWClient/src/Pages` and one line in
`MenuPages.swift`.

`tools/headset/frame_times.py --device <id>` measures the installed app for about a
minute and a half, with and without clouds and people, and prints the result. It needs
`cmake --build --preset release` first. `--simulator <id>` works too.

After a change to drawing code, `tools/headset/check_drawing.py <simulator> <app>` runs
the app with Metal's own checks on and fails when they complain.

To see what the app draws, launch it with `-EnterOnLaunch YES -SaveFrames 3`. It
saves the colour and depth of three frames for each eye in its Documents folder,
and logs how much of the picture is empty. Fetch them with `xcrun devicectl device
copy from --domain-type appDataContainer --domain-identifier com.visionworld.client
--source Documents --destination <folder> --device <id>`. In the simulator,
`-HeadPitch 30 -HeadYaw 90` looks up and to the left. Negative numbers do not work,
so write 270 to look right. `-CloudTime 1800000000` shows the clouds of that moment,
in seconds since 1970.

See [docs/CodeStyle.md](docs/CodeStyle.md) before adding code.
