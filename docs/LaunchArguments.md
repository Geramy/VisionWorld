# Launch arguments and checks

Set them in the scheme in Xcode, or behind `devicectl device process launch`.

## Where to go and who to be

Development builds only.

| Argument | |
|---|---|
| `-ServerAddress 192.168.1.20` | The server to join |
| `-TestPerson Ada` | Who you are on a [server that believes names](Build.md#a-world-that-knows-people) |
| `-EnterOnLaunch YES` | Enter the world at once, and keep trying until it works |
| `-WasWelcomed NO` | Show the welcome for newcomers, also to someone who saw it |
| `-WelcomeAs dora` | With it, go through the welcome without hands, as that person. `-WelcomeSeconds 6` is how long each step stays |
| `-WelcomePart face`, `body`, `clothes`, `colors` | Begin with the sliders or colors of that part |

## Moving

| Argument | |
|---|---|
| `-WalkWith right`, `either` | The hand that walks; the other one chooses |
| `-WalkingSpeed slow`, `fast` | How fast you walk |
| `-Running YES` | A short pinch before a held one runs |
| `-SteerByHand YES` | Moving the hand that pinches pushes you |
| `-WalkingGesture small`, `large` | How far the hand moves for that |
| `-WalkOnAfterFlick YES` | With it, letting go while the hand moves keeps walking until the next pinch |
| `-PersonalSpace normal`, `large` | Whoever comes too close fades from sight; off at first |
| `-DarkEdges off`, `strong` | How the edges of the view darken on the move |
| `-JumpByHopping NO`, `-JumpBySwinging NO` | Switch off a way to jump |

## What is in view

| Argument | |
|---|---|
| `-ShowMap NO`, `-ShowHud NO` | Hide the map on a screen, or all but warnings and the menu's button |
| `-MapUnfolded YES` | Start with the whole round map |
| `-OwnArms NO` | Your real hands instead of those of your avatar |
| `-ShareHands NO` | Others do not learn how you hold your head and hands |
| `-ShowClock YES` | Add the time |
| `-ShowWaypoints NO` | No signs to your places |
| `-WaypointsToFriends NO`, `-WaypointsToLand`, `-WaypointsToCities`, `-WaypointsToGroups`, `-WaypointsToStart` | None of that kind |
| `-GazeOnButtons NO` | The headset does not light up the round button or the small map that you look at |
| `-GazeHighlight NO` | It lights up nothing at all, options neither |
| `-HideButtons NO` | The menu's button is bright all the time, also while you do not use it |
| `-FineDetails never`, `always` | Pores, wet lips and living eyes of the two nearest people within 1.6 m. Usually they are left out while more than 15 of 100 pictures are ready too late. `startup.log` says in how many of the frames they were there |
| `-GraphicsOwn YES` | Use an own choice as on the page Graphics: `-GraphicsPeople`, `-GraphicsGround`, `-GraphicsDistance`, `-GraphicsWater`, `-GraphicsSky` and `-GraphicsShadows`, each from 0 for the plainest up to 2 |
| `-StartEarly NO` | Pictures start when the system proposes, not 1.5 ms earlier. Early ones are ready 0.8 ms sooner, but the graphics chip takes 0.9 ms longer for each |

## Without hands

The simulator has no hands to pinch with. These play them.

| Argument | |
|---|---|
| `-ScriptedWalk YES` | Walks down the hill |
| `-ScriptedFlick 8` | Flicks every eight seconds and stops half way, with `-WalkOnAfterFlick YES` |
| `-ScriptedMap YES` | With `-MapUnfolded YES`, plays the round and the large map |
| `-ScriptedHold 8` | Holds every eight seconds and chooses the first row |
| `-ScriptedHoldRow 2`, `"6 2"` | Chooses another row, or several one after the other |
| `-ScriptedHoldDown 7`, `-ScriptedHoldLeft 10` | Looks that many degrees down or aside |
| `-ScriptedHoldDrag "0.3 0 0"` | Then pinches and drags so many metres right, up and back, and taps once |
| `-ScriptedHoldPerson YES` | Holds at someone |
| `-ScriptedHoldHand left`, `either` | Holds with the hand that walks, or as if there were only one |
| `-ScriptedHoldSeconds 6` | Holds for longer, to walk there |
| `-ScriptedHoldWalking YES` | Walks ahead all the while with the other hand |
| `-ScriptedVoice 3` | Switches the microphone on as soon as somebody is near, and sends a row of tones in its place every three seconds. The real microphone stays unused. `startup.log` then says how much went out and how loud others were |
| `-ScriptedSpeech 2` | Lets someone nearby say something every two seconds, without a chat |
| `-ScriptedButton 8` | Opens a page with the left hand and closes it with the right one, every eight seconds and one button after the other. In between it walks with the left hand, and pulls away from a button, which must do nothing |
| `-ActHands 1` | Waves with the hands of your avatar; 2 talks with them, 3 points, 0 does all in turn |
| `-HeadPitch 30`, `-HeadYaw 90` | Looks up and to the left. Negative numbers do not work, so 270 looks right |
| `-CloudTime 1800000000` | The clouds of that moment, in seconds since 1970 |

## Voices

`-VoiceTrial YES`, in development builds only, starts what "Try out voices" on the settings page
does: for one minute a figure speaks and repeats what you say after two seconds. `startup.log`
then says how the sound was set up, and how loud the microphone was in each part. "cancelled"
far below "bare" means that the system takes the figure's voice out of the microphone. Packets in
the part "cancelled" are echo that others would hear.

## Physics

`-MeasurePhysics YES`, in development builds only, starts 30 seconds after the app. It plays
physics near 1, 50 and 300 loose things, unseen and half a minute each, while the app goes on as
usual. `startup.log` then says how many milliseconds a step took, the questions of the own body
among the things, and going back six steps to play them again: median, 95 % and worst.

## Entering and leaving

`-DrillVisits 10 -DrillSeconds 3` enters and leaves ten times by itself. With `-DrillEnding
system` the system closes the world each time, and `-DrillMenu settings` also opens the menu
at that page; `home` is the first. `-DrillMenu inventory -DrillInventory list` fills the
inventory with a few things first; instead of `list` it can also be `note`, `rights`,
`choose`, `carry`, `rename` or `delete`, to see that step. `startup.log` then ends with "Drill: done".

## Looking at a file

`-ImportFile PATH` opens a `.glb` file as if the player had chosen it, and shows it once they are
in the world. `startup.log` says how many triangles and pictures it has, or why it cannot be
shown. With `-DrillImport finish` it is imported as soon as it is shown. `-DrillMenu inventory -DrillInventory import` opens the system's file chooser.

`-DrillMenu avatar -PaintSkin PATH` puts on the painted skin in that picture, as if the player had
chosen it on the page "Avatar". `-SavePaintedSkin YES` saves it, too.

## The video of the Persona

`-PersonaTest YES` asks for the camera and then looks at the video of the wearer's own Persona:
at the entrance and for a minute in the world. `startup.log` gets how many pictures came, whether
a face was found in them and its colors as numbers. No picture is kept or sent. Only an app
that was built with `-DVW_PERSONA_TEST=ON` has this test, and `tools/deploy/check_app.py`
refuses such an app for players.

## What the app writes down

In its Documents folder:

| File | |
|---|---|
| `startup.log` | When the window became active, whether the world opened, when it first drew, how connecting went, how much each eye sees, which hand held each pinch and what it was for, how evenly the frames came, how many pixels they have and how finely the system wants them, how long the graphics chip worked on the corners and on the pixels, and how much memory the app has, the most so far and how much of it is for graphics: after 20 seconds, every minute and on leaving. A headset writes it every 20 seconds and starts its pictures 1.5 ms earlier in every other line, to find the better way |
| `motion.csv` | With `-LogMotion YES`: where hand and head were in each frame, and how far the player moved |
| Pictures | With `-EnterOnLaunch YES -SaveFrames 3`: colour and depth of three frames for each eye. A headset adds the uneven pixels as they were drawn and the areas that light up. `startup.log` then counts the pixels that a headset shows as black |

```sh
xcrun devicectl device copy from --domain-type appDataContainer \
    --domain-identifier com.visionworld.client \
    --source Documents --destination <folder> --device <id>
```

## Checks

- `tools/headset/frame_times.py --device <id>` measures the installed app for about three minutes.
  It launches it with `-MeasureFrames YES`: 20 seconds after the world opened the player sees, for
  six seconds each, the usual picture, some with parts in one colour, some without a part, and a
  dark one, and then all of them again in the opposite order. A sentence in the view says so before
  and after. Look straight ahead at land and sky all the time. The times are in `startup.log` as
  soon as they are known, and in `frame-times.txt` at the end. It needs
  `cmake --build --preset release` first. `--simulator <id>` works too.
- `tools/headset/check_drawing.py <simulator> <app>` runs the app with Metal's own checks on
  and fails when they complain, or when a headset would show black somewhere. Run it after a change to drawing code.

## Adding to the app

- **A page of the menu** is one file in `projects/VWClient/src/Pages` and one line in
  `MenuPages.swift`. Its round button appears when `SideButtons` names it.
- **An option** is one `options.add` with what it is for, when it applies and what it does; see
  `TravelOptions.cpp`.
