# Round buttons

The buttons in the player's view all come out of the same code, so that they look the same.
Whoever needs one more uses it too, and does not draw a disc of their own.

| Part | Look | Where it is set |
|---|---|---|
| Size | 4.6 cm in radius and 1.75 m away: 3 degrees across. 44 points on a screen | `SideButtons::kRadiusMetres`, `ScreenLayout` |
| Disc | Light grey glass; a switch that is on is almost white, and the microphone green while it is on | `Glass.h`, `MicrophonePass` |
| Rim | White, the outer 4 % of the radius, brighter at the top | `Glass.h`, `RoundButton.metal` |
| Symbol | An SF Symbol, filled where there is such a kind, white at 98 %, bold. As large as letters of one radius, at most 1.3 radii wide | `ButtonPictures.mm`, `Brush` |
| Number | White, bold, on #ED292E, at the upper right. Above 99 it says 99+ | `ButtonPictures.mm` |
| Pressed | 12 % smaller, and the disc gets lighter | `RoundButton.metal` |
| At rest | 95 % of the size and 65 % visible. One with a number never rests | `RestLook`, `HudWake` |
| Looked at | The headset lights it up by itself and does not tell the app | `GazeAreas` |
| Name | In the bar, bold, half a radius high, 1.5 radii below the middle | `ButtonPictures.mm` |

The symbols are painted at 256 pixels, with smaller copies for buttons that are further away.
The colours are those of a finished picture of the simulator; the shader has them as linear
light.

## One more button

For a page of the menu, add a line with its name, symbol, page and title to `SideButtons::kAll`.
Its place there is its place in the bar, and it appears as soon as the page exists. Screens have
a row instead of the bar, without those that are `is_only_in_bar`. `SideMenu` says
which number it shows.

Anything else that always stands beside the first button is a `HudItem` with `is_in_row` and an
`importance` between 80 and 100, as the microphone has with 90. On screens the highest is at the
left: the buttons count down from 100, and the map has 1. While it rests, it takes its size and
how visible it is from `RestLook::of(hud.awake())`.

## The bar

In a headset only the first button is there at rest, at the lower left of the view, with the sum
of all numbers. `MenuBar` says what happens then. One pinch of either hand lets the others slide
out of it to the right in 0.2 seconds, and it becomes an arrow to the left. The second pinch opens
a page, and the bar folds again. The arrow folds it too, and a pinch beside it, or eight seconds in
which the head did not point within 15 degrees of it, or 25 from below. The bar takes only pinches on its buttons;
all others walk and choose as without it. The hand that walks presses a button with less than 0.3
seconds and walks with longer ones; see `RoundButton::kWalkersSeconds`.

A button with `is_switch` turns something in the view on or off. While it is on, `ButtonLook::is_on`
makes it light, with a dark symbol and a short line below that. The bar stays open after it.

The microphone hangs beside the first button all the time, small while the bar is folded. A press
switches it and folds nothing.

"Waypoints" shows and hides the signs to places. It has a page too, for the kinds of places, but the
button itself only switches; see `WaypointSettings`.

"Map" unfolds the small round map above the right end of the bar, and folds it again. That is
remembered, and at first it is folded.

`HudLayout::with_menu_bar` says where the bar hangs: 25 degrees below the middle of the view,
from 26 degrees at the left, in a line that looks straight. `HudLayout::kBarPitch` alone moves it up
or down. `HudFollow` keeps it there whichever way the player looks: nods of 7 degrees upwards and
turns of 8 move nothing, after larger ones it comes along softly, and while the bar is open or the
head turns towards the first button it waits for a head that turns aside. A head that tips down
comes nearer to the bar, which stays where it is until the head is 42 degrees down. On a
device that shows less, `HudFrame::lowest` raises it until both eyes see all of it, the names and
the messages. `HudWake` lets the first button rest while nobody uses it. Messages with `wakes_row`
hang below it at `HudPoint::BottomCenter`. While options are open, the buttons are gone.

The headset lights up the button that the eyes are on and tells the app only with a pinch, by the
name of its area. The app never learns where somebody merely looks, so the head counts as a look
at the bar.

## Pages

A page opens in a window of the system, which hangs it up in front of the head, whichever way that
faces. Players move it by its bar as any window. No app can move a window or say where it opens.

`FrontKeeper` alone decides when something that hangs before the player comes in front of them
again: when the head has been more than 45 degrees away from it for half a second and has come to
rest, or when it opened more than 20 degrees aside. It never comes while a hand is on it, while it
asks something or while somebody writes. The large map uses the same rule and glides there; a page
closes and opens again.

So a page must not lose anything when it closes and opens at once. `PageUse` knows when it would,
as with words that were not sent yet: then the page stays where it is.

Right after it opened, the system says that a window lies at the player's feet. That is not its
place yet: `PagePlace::is_hung_up`. `startup.log` says where each page hung and when it came.
