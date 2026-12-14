# Run it on Mac, iPhone and iPad

The same world, drawn by the same code as on Apple Vision Pro. All apps come from one Xcode
project, which the first command in [Run it on Apple Vision Pro](VisionPro.md) makes.

| Scheme | Runs on |
|---|---|
| `VisionWorldMac` | Macs with macOS 26 |
| `VisionWorldPhone` | iPhone and iPad with iOS 26 |

The server and who you are come from the same settings as on the headset. A phone has to be
on the same network as a server at home, and asks whether the app may use that network.

## How to move

| | Mac, or a keyboard on the iPad | iPhone and iPad | Game controller |
|---|---|---|---|
| Walk | W A S D or the arrows | Left thumb on the round stick at the bottom left | Left stick |
| Run | Shift | Push further | Push further. Click the left stick to switch between running and walking. |
| Look around | Drag, or C for the mouse alone | Drag anywhere else | Right stick |
| Jump | Space | The arrow at the right | A. Release and press A again in midair to jump once more. |
| See what you can do | Right click | Hold a finger there | |
| Menu | Esc | The first button in the row at the bottom | Menu |
| Switch the microphone | M | | X |

Running starts on for a controller in each visit. Under Settings → Game controller, choose the
movement and look speeds separately. Both choices are remembered between launches.

## Pick things with the controller

Aim with the middle of the view and press Y to see the options for a nearby player, thing or
waypoint. Press down on the directional pad to select the bottom buttons. Left and right move
between them. In the menu, use the directional pad or either stick to move between rows.
A chooses, and B goes back. In Settings and Graphics, left and right also change the selected
setting. Start opens the menu from the world.

## Try it without hands

Development builds play keys and fingers for you, at seconds after the start, in points of
the window:

```sh
-EnterOnLaunch YES -ScriptedInput "6 key w 3; 10 drag 700 500 300 0; 13 right 640 560"
```

## Where the code is

`VWScreen` holds what all screens share. `VWMac` and `VWPhone` add only windows, input and the
first page of their system. What is drawn comes from `VWClient`.
