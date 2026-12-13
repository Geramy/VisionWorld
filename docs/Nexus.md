# Playing through the Nexus network

Players and the server meet in the Lemonade Nexus network. Its WireGuard tunnel encrypts
everything and shows the server to nobody else. A new app asks the desk of the world for an
invite over HTTPS, accepts it, and from then on finds the world by itself. Nobody types a code.

## Build with it

Needs `rustup`. Build the Nexus SDK once, then point the build at it:

```sh
third_party/lemonade-nexus/build.sh macos build/nexus-sdk/macos
cmake --preset release -DVW_NEXUS_SDK_DIR=$PWD/build/nexus-sdk/macos
cmake --build --preset release
```

A debug build, which checks addresses, needs an SDK built with `--sanitize`.

## The programs

Run any of them without options to see these.

| Program | What it does |
|---|---|
| `vw_keeper` | Owns the group of all players and prints the public key that apps need |
| `vw_desk` | Gives new players their invite |
| `vw_server_nexus` | Runs the world |
| `vw_bot_nexus` | Starts as a new app does |
| `vw_test_network` | Stands in for the network on this machine; `Nexus.ServerAndBots` uses it |

## The app

Build the SDK once for each system that you want an app for, into folders with these names:
`visionos`, `visionos-simulator`, `ios`, `ios-simulator` and `macos`.

```sh
for system in visionos ios macos; do
  third_party/lemonade-nexus/build.sh $system build/nexus-sdk/$system
done
```

The Xcode project takes the one that fits. Then configure with:

| | |
|---|---|
| `-DVW_WORLD_DOOR=nexus` | The app goes through the tunnel |
| `-DVW_NEXUS_SDK_DIR=<folder>` | The folder with all these SDKs. With a single one, only the headset uses it |
| `-DVW_DESK=<address>` | The desk of the world |
| `-DVW_DESK_KEY=<key>` | The public key of the keeper |
| `-DVW_NEXUS_KEY=<key>` | Optional, an extra lock: the network key from the server's log |

The app finds the network by itself and remembers its key.

A Mac app signed for development only has no share in the Keychain of your other devices, so
you enter as a guest with it. From TestFlight and the App Store you are the same person on all.

## On a server

Build for Ubuntu 24.04 with `tools/deploy/build_server.sh` and run
`tools/deploy/install_server.sh` there. Read [The server](Server.md) first: whoever loses the
keeper's identity file loses the group of all players.
