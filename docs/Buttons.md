# Round buttons

The buttons in the player's view all come out of the same code, so that they look the same.
Whoever needs one more uses it too, and does not draw a disc of their own.

| Part | Look | Where it is set |
|---|---|---|
| Size | 4.6 cm in radius and 1.75 m away: 3 degrees across. 44 points on a screen | `SideButtons::kRadiusMetres`, `ScreenLayout` |
| Disc | #1D2127, filled | `RoundButton.metal` |
| Rim | #E7E7E7, the outer 9 % of the radius | `RoundButton.metal` |
| Symbol | An SF Symbol, filled where there is such a kind, white at 98 %, bold. As large as letters of one radius, at most 1.3 radii wide | `ButtonPictures.mm`, `Brush` |
| Number | White, bold, on #ED292E, at the upper right. Above 99 it says 99+ | `ButtonPictures.mm` |
| Pressed | 12 % smaller, and the disc gets lighter | `RoundButton.metal` |
| At rest | 95 % of the size and 65 % visible. One with a number never rests | `RestLook`, `HudWake` |
| Looked at | The headset lights it up by itself and does not tell the app | `GazeAreas` |

The symbols are painted at 128 pixels, with smaller copies for buttons that are further away.
The colours are those of a finished picture of the simulator; the shader has them as linear
light.

In development builds the headset itself shows these buttons, as only then they can grow while
the player looks at them; no app learns where the eyes look. This is a trial with a switch in
the settings. `GrownRowView` draws the buttons by the same table: under the eyes all of them
are 1.8 times as large and 7 degrees higher within 0.2 seconds, and they wait 0.4 seconds before
they go back. `VWGrownRow` hangs them in a volume that the system keeps still in the room. Its
floor is 45 cm below the eyes, so the lower the row, the nearer it hangs: 80 cm away at 30
degrees. Whoever looks further down than 20 degrees sees the app's own row, and so does who
turns round, until the volume has opened again before them.

## One more button

For a page of the menu, add a line with its name, symbol and page to `SideButtons::kAll`. Its
place there is its place in the row, and it appears as soon as the page exists. `SideMenu` says
which number it shows.

Anything else that stands in the row is a `HudItem` with `is_in_row`. The highest `importance`
is at the left: the buttons count down from 100, and the map has 1. While it rests, it takes its
size and how visible it is from `RestLook::of(hud.awake())`.

## The row

`HudLayout::with_row` says where it hangs: at the bottom of the view, 30 degrees below its
middle, which eyes reach without the head. `HudFollow` keeps it there whichever way the player
looks, also up and down: nods of 7 degrees and turns of 8 move nothing, after larger ones it
comes along softly. `HudWake` wakes it while it is pinched, for three seconds afterwards, and
while a message hangs there; moving the head never does. Messages with `wakes_row` hang below
it at `HudPoint::BottomCenter`. While options are open, the buttons are gone and the rest of the
row keeps its place.
