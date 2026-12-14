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
| Run | Shift | Push further | Push further |
| Look around | Drag, or C for the mouse alone | Drag anywhere else | Right stick |
| Jump | Space | The arrow at the right | A |
| See what you can do | Right click | Hold a finger there | |
| Menu | Esc | The first button in the row at the bottom | Menu |
| Switch the microphone | M | | X |

## Try it without hands

Development builds play keys and fingers for you, at seconds after the start, in points of
the window:

```sh
-EnterOnLaunch YES -ScriptedInput "6 key w 3; 10 drag 700 500 300 0; 13 right 640 560"
```

## Where the code is

`VWScreen` holds what all screens share. `VWMac` and `VWPhone` add only windows, input and the
first page of their system. What is drawn comes from `VWClient`.
