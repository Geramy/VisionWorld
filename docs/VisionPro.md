# Run it on Apple Vision Pro

Needs Xcode and `flatc` 25.12.19 on the `PATH`.

```sh
cmake --preset xcode -DVW_APPLE_TEAM=<your team id>
open build/xcode/VisionWorld.xcodeproj
```

Without more, the others are simple figures. [Get the people](TestFlight.md#the-people) to see
them as they are.

Choose the `VisionWorld` scheme and your headset or the simulator, then press Run.

The project is generated. Change `projects/VWClient/VisionWorldApp.cmake`, not the project
in Xcode, and run the first command again after adding a file.

Hold the right stick to either side to keep turning. Push it further to turn faster.

For the controller's menu, bottom buttons and Y to choose what you face, see
[Pick things with the controller](Screens.md#pick-things-with-the-controller).

## Choose the server

| When configuring | |
|---|---|
| `-DVW_WORLD_DOOR=home` | How the app reaches the world: `home`, a server in your own network, or `nexus`, which needs the [SDK](Nexus.md) |
| `-DVW_SERVER_ADDRESS=world.example.com` | The server to join. Add `:port` when it is not 7777, and commas between several to try them in order |
| `-DVW_TEST_PERSON=Ada` | Who you are on a [server that believes names](Build.md#a-world-that-knows-people). Any other server turns such an app away |

The address is `127.0.0.1` at first, which in the simulator is the Mac. Development builds,
so all but `Release`, also take both as [launch arguments](LaunchArguments.md). `Release`
builds ignore the test person.

In a development build you can also type the address of a
[server that believes names](Build.md#a-world-that-knows-people) on the settings page. It has
to be the number of a computer in your own network. The name that you first enter with is who
you are there.

## The icon

A script draws the icon for all systems. After changing it, run this again and commit the
pictures:

```sh
/Applications/Blender.app/Contents/MacOS/Blender --background --factory-startup \
    --python tools/icon/draw_icon.py -- projects/VWClient/resources/Assets.xcassets
```

`tools/icon/draw_banner.py` draws the same planet in a wide sky, for the top of the page in the
App Store and its search. It takes a folder and `header`, `search` or `universal`.
