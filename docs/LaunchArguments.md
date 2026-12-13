# Launch arguments and checks

Set them in the scheme in Xcode, or behind `devicectl device process launch`.

## Where to go and who to be

Development builds only.

| Argument | |
|---|---|
| `-ServerAddress 192.168.1.20` | The server to join |
| `-TestPerson Ada` | Who you are on a [server that believes names](Build.md#a-world-that-knows-people) |
| `-EnterOnLaunch YES` | Enter the world at once, and keep trying until it works |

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
| `-ShowMap NO`, `-ShowHud NO` | Hide the map, or all but warnings and the menu's button |
| `-MapUnfolded YES` | Start with the whole round map |
| `-MapPoint top_left` | With `-ButtonsAtSides YES`, another corner for the map, as `HudPoints` names them |
| `-OwnArms NO` | Your real hands instead of those of your avatar |
| `-ShareHands NO` | Others do not learn how you hold your head and hands |
| `-ShowClock YES` | Add the time |
| `-GazeOnButtons NO` | The headset does not light up the round button or the small map that you look at |
| `-GazeHighlight NO` | It lights up nothing at all, options neither |
| `-HideButtons NO` | The row of buttons is bright all the time, also while you do not use it |
| `-ButtonsAtSides YES` | The buttons in a column at the left and the map in a corner, as `-MapPoint` says |
| `-ButtonsOnRight YES` | With that, the buttons at the other side |
| `-HudSide 39` | How far out everything at the sides ends, in degrees from the middle: 33 is usual, 22 the least. It ends earlier where not both eyes would see all of it. The row at the bottom hangs lower in the same measure: 30 degrees for 33, and 34 at most |
| `-FineDetails never`, `always` | Pores, wet lips and living eyes of the two nearest people within 1.6 m. Usually they are left out while the graphics chip runs out of time |

## Without hands

The simulator has no hands to pinch with. These play them.

| Argument | |
|---|---|
| `-ScriptedWalk YES` | Walks down the hill |
| `-ScriptedFlick 8` | Flicks every eight seconds and stops half way, with `-WalkOnAfterFlick YES` |
| `-ScriptedMap YES` | Plays the round and the large map |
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
| `-ScriptedButton 8` | Pinches a side button every eight seconds, each with the left and then the right hand. In between it walks with the left one, and pulls away from the button, which must do nothing |
| `-ActHands 1` | Waves with the hands of your avatar; 2 talks with them, 3 points, 0 does all in turn |
| `-HeadPitch 30`, `-HeadYaw 90` | Looks up and to the left. Negative numbers do not work, so 270 looks right |
| `-CloudTime 1800000000` | The clouds of that moment, in seconds since 1970 |

## Voices

`-VoiceTrial YES`, in development builds only, starts what "Try out voices" on the settings page
does: for one minute a figure speaks and repeats what you say after two seconds. `startup.log`
then says how the sound was set up, and how loud the microphone was in each part. "cancelled"
far below "bare" means that the system takes the figure's voice out of the microphone. Packets in
the part "cancelled" are echo that others would hear.

## Entering and leaving

`-DrillVisits 10 -DrillSeconds 3` enters and leaves ten times by itself. With `-DrillEnding
system` the system closes the world each time, and `-DrillMenu settings` also opens the menu
at that page; `home` is the first. `-DrillMenu inventory -DrillInventory list` fills the
inventory with a few things first; instead of `list` it can also be `note`, `rights`,
`choose`, `carry`, `rename` or `delete`, to see that step. `startup.log` then ends with "Drill: done".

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
| `startup.log` | When the window became active, whether the world opened, when it first drew, how connecting went, how much each eye sees, which hand held each pinch and what it was for, and how evenly the frames came: after 20 seconds, every minute and on leaving. A headset writes it every 20 seconds and starts its pictures 1.5 ms earlier in every other line, to find the better way |
| `motion.csv` | With `-LogMotion YES`: where hand and head were in each frame, and how far the player moved |
| Pictures | With `-EnterOnLaunch YES -SaveFrames 3`: colour and depth of three frames for each eye. A headset adds the uneven pixels as they were drawn and the areas that light up. `startup.log` then counts the pixels that a headset shows as black |

```sh
xcrun devicectl device copy from --domain-type appDataContainer \
    --domain-identifier com.visionworld.client \
    --source Documents --destination <folder> --device <id>
```

## Checks

- `tools/headset/frame_times.py --device <id>` measures the installed app for about a minute. It
  launches it with `-MeasureFrames YES`: 20 seconds after the world opened the player sees, for six
  seconds each, the usual picture, one without people, only the sky, nothing, and the usual one
  again. A sentence in the view says so before and after. Look straight ahead at land and sky all
  the time. The times are in `frame-times.txt` and `startup.log`. It needs
  `cmake --build --preset release` first. `--simulator <id>` works too.
- `tools/headset/check_drawing.py <simulator> <app>` runs the app with Metal's own checks on
  and fails when they complain, or when a headset would show black somewhere. Run it after a change to drawing code.

## Adding to the app

- **A page of the menu** is one file in `projects/VWClient/src/Pages` and one line in
  `MenuPages.swift`. Its round button appears when `SideButtons` names it.
- **An option** is one `options.add` with what it is for, when it applies and what it does; see
  `TravelOptions.cpp`.
