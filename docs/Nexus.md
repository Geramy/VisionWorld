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
| `vw_town_nexus` | Builds [a small town](Things.md#a-town-that-a-tool-builds) as a player would, or takes it away |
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

An app without your signature cannot use the Keychain, so you enter as a guest with it.

### When the app sleeps or the network changes

The system stops an app that nobody uses, and takes its sockets away without an error. All apps
handle that in the one thread that keeps the connection (`WorldConnection`, `AwayLink`):

| What happens | What the app does |
|---|---|
| The system says that the app will sleep | Leaves the world and closes all sockets itself |
| The app stood still for 2 s or more, announced or not | Takes its connections for dead |
| The server is silent for 3 s | The same. A server answers every sign of life |
| Another Wi-Fi, mobile network or VPN | The same |
| The app is back | New sockets, and straight to the same world server |
| The app was away for 5 s or more | Gives the two tunnels a moment to greet each other before it asks, as long as that server took for its last answer |
| Nothing comes back within 0.25 s, or longer for a server far away | New sockets and a new greeting, and asks again |
| That server does not answer within 1.5 s | Joins Nexus anew, as after a start |

The server keeps the place of a person for 10 minutes. Sleep and network changes come from
`SleepWatch` and `PathWatch`. `returning_check.py` stops a player in all these ways.

Why a greeting gets lost: while an app stands still with open sockets, the server keeps greeting
it, and all of that waits in the socket. The app answers the old greetings first when it goes on.
The tunnel takes only ten such messages in a second, so the answer to the app's own one may be
thrown away. The server has then given up the old keys, and the app does not have the new ones.
Mostly the second greeting gets through, and the player is back within a second. When the second in
which ten messages count has only just begun, it can take a little over two.

## Players beside each other

The server passes voices on to the eight people nearest to you. Between friends they go from one
device straight to the other, and movements too:

1. The server notices that two friends are near each other. It sends each a letter about the
   other, signed with the key that it has shown to run the world. The letter is worth nothing on
   any other device or after five minutes, and the server writes a new one every minute.
2. Both devices then try to reach each other, over a relay of the network if need be. The relay
   cannot read anything. They reach one port of the other device and nothing else.
3. Until that works, and whenever it fails, the server passes their voices on.
4. When the two walk apart, end their friendship or block each other, the server writes that
   there is nobody any more, and the devices let go.

The letters hold a key and the address of a device on the internet. Nobody gets one about
somebody who is no friend. `vw_server_nexus --join-friends no` switches them off for a world.

## On a server

Build for Ubuntu 24.04 with `tools/deploy/build_server.sh` and run
`tools/deploy/install_server.sh` there. Read [The server](Server.md) first: whoever loses the
keeper's identity file loses the group of all players.

## Invite a Lemonade machine

Use a Nexus build of the game. Sign in and open **Settings → Artificial Intelligence →
My account → Invite a Lemonade machine**. Enter the eight digits within ten minutes in
Lemonade's **Account → Enable Mesh** or **Join another network**. Keep the code private.
Use a mesh-capable `lemond` from [Lemonade #3930](https://github.com/lemonade-sdk/lemonade/pull/3930)
(revision `2205b02e`). A server with only LAN discovery cannot take the invitation.

The game joins Nexus with the player's identity separately from the device that joined the
world. The invite grants read and private connection access in the player's own group. It
does not invite the machine into the world. Choose **Find my mesh devices**, pick the machine
and select a downloaded chat model. Install Whisper-Base there for speech recognition.

The game remembers the node and model on this device. It checks the player's group and
connection rights again before opening a tunnel to that node's inference service on port
13305. An unavailable machine is never replaced automatically. Local network discovery
and typing a server address are separate choices. A plain HTTP address sends speech and text
without encryption on that network.
