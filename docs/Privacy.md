# Privacy

What Nexus Vision World knows about you, where it is, and how to get rid of it. This page
is for the app and for the world that the project runs. "We" are the makers of the project,
and [Support](Support.md) says how to reach us. Written on 12 December 2026.

**In short:** there are no advertisements, no tracking and no tools of others that watch
what you do. The app needs no account, and no mail address, phone number or real name. Any name
will do.

## What stays on your device

- **Your settings**, and whom you muted. Your name and your look are there too, and go to the
  world when you enter it.
- **A secret key**, made at random. It shows the world that you are the same person as last
  time. It lies in the Keychain, and can come to your other devices through iCloud Keychain, if
  you use that.
- **The pair of your headset and your phone**, if you pair them: a key made at random and the day,
  without any name. It stays in the Keychain of these two devices and goes to no other one. They
  talk to each other only in your own network, encrypted, and no server takes part. While a phone
  is paired, the headset makes itself known there under a number that changes every ten minutes, so
  that others cannot follow it. Remove the pair on "My phone" or "My glasses", on both devices.
  What you type on the phone for the headset goes only over this connection. The phone stores
  none of it.
- **Lemon Bot** sends conversation text to the Lemonade machine you choose. On Vision Pro,
  the default speech recognition keeps the microphone recording on your headset. If you choose
  Lemonade Whisper in settings, or use Lemon Bot on Mac, the app sends the recording to the
  selected machine for transcription. On-device recognition never falls back to sending audio.
  Use a machine you trust. An ordinary HTTP connection on the local
  network is unencrypted. The app keeps no recording on disk. Other players receive neither
  the recording, the reply nor the transcript. They can see the bot. Replies play on your
  own audio output, so people in your physical room may hear them. Signed-in players can
  resume the latest conversation on this device with the same machine, or erase it with
  **Start Fresh**. When you ask about the game, the selected machine can receive the relevant
  game facts, such as your game location, a pointed-at object's public owner name, or the count
  in your open inventory view. The app checks these requests against your question. It sends
  these facts only to the selected machine and does not give the machine access to your game
  credentials or controls.
- **The chat**, at most the last 100 messages of each conversation, until you close the app.
- **A log** named `startup.log`: when the app started, its version and that of the system,
  how connecting went, how evenly the pictures came, how high your eyes are, and which
  options you chose. It starts over once it is 64 KB long. Nobody gets it unless you send it.

## Your hands, your head and your room

- **Hands:** the app asks for permission to track them, for three things: to know which of your
  hands pinches, as one walks and the other one chooses, to move your avatar's arms and hands like
  yours, and to let you jump by swinging both hands up. For that it reads where the joints of your
  hands and your elbows are, many times a second. In a world with others, it sends where your wrists
  are, which way your forearms point and how your fingers are bent, so that people near you see your
  avatar move like you. Switch "Show others my hands" off, and none of that is sent. If you say no to
  the permission and the headset does not name your hands either, choose "Walk with: Either hand" in
  the settings. Everything else works without it.
- **Eyes:** visionOS does not tell apps where you look. When you pinch, the app learns what
  you pinched at.
- **Head:** the app has to know where your head is to draw the world around you. In a world with
  others, it sends where you stand, how you move and which way you face. While "Show others my
  hands" is on, it also sends how you hold your head: how high it is, how it leans and where it is
  turned.
- **Your room:** the app does not look at it. It uses no camera.
- **Your microphone:** it is off until you press its button, at every start, and goes off when
  you take the headset off. The first time, the system asks you. When you switch it off, the
  app lets go of it at once, so it hears nothing. In the welcome you can say one sentence, if
  you want, and hear it once. It stays in the memory of your device, is forgotten right after
  that, and nobody else hears it.

## What goes to the world

When the app is connected to a world, this goes to its server, as the world would not work
without it:

| What | Who sees it | How long the server keeps it |
|---|---|---|
| The name you typed | Everyone near you, your friends, and those who see whose land it is | Until you remove it |
| The look you chose for your figure | Those near you | Until you remove it |
| Where you are in the world, how you move and which way you face | Those near you | Only while you are there |
| How you hold your head, your hands and your fingers, while "Show others my hands" is on | Those near you, but nobody whom you blocked or who blocked you | Not at all. It is passed on at once |
| What you say while your microphone is on, and that it is on | The devices of the up to eight people nearest to you, within 55 m. They can hear you within 25 m | Not at all. It is passed on at once and never recorded |
| Where your device is on the internet, and a key for the connection. Your voice and movements can then go to your friend directly. An address tells roughly the town and the internet provider | The devices of friends while they are near you. Both of you must have agreed to be friends. Nobody else | The server passes it on for as long as you are near each other. A friend's device could remember the address |
| What you write to those nearby | Everyone within 25 m | Not at all. It is passed on at once |
| What you write to a friend or a group | Your friend, or everyone in the group | Until they have read it, at most 30 days. Not in backups |
| A report about somebody: both names, your reason, and up to 10 of their messages, or what they built and who brought the file for it | We do. The other person is not told | Until we have dealt with it, at most 90 days |
| Friends, requests and blocks | You and the other person. Nobody is told that they were blocked | Until you end them |
| Groups, their names, who is in them and what each may do | The people in the group. Everyone sees the name of a group that has land | Until you leave it, or the group ends |
| Your inventory: folders, notes and the places you saved | Only you, and the server. A friend sees what you give them | Until you delete it and empty the trash. What a friend took from you is theirs |
| What you import from a file: its shape and its pictures, with the name that you give it. Only after "Finish import" | You, whoever you give it to, and everyone who comes near where it stands. Those who come near have a copy of it on their device | Until nobody has it in their inventory or on land, and then up to a week |
| A skin that you painted yourself: its pictures. Only after you save it as your look | Those near you, who then have a copy of it on their device | Until nobody wears it, and then up to a week |
| That you were the first to import it or to bring that skin, and when | We do | As long as it is there, or until you remove your data |
| Land, its name and its rights | Everyone | Until you let it go |
| What you built, and where it stands | Everyone who comes near | Until you take it away |
| The public half of your key and of that of your device, and when the device last came | The server | Until you remove it |
| Your network address | The server, and the company whose machine it runs on | While you are connected, and some minutes longer, so that nobody can come in over and over |
| The public keys of your device and its last network address | The servers of Nexus, the network that carries the world, and the world's server. Other players do not see them, except friends near you, as said above | For now without an end, see [Getting rid of it](#getting-rid-of-it) |

Without a world to connect to, the app says that you are exploring on your own, and
nothing of this leaves the device.

So that nothing is lost when a machine breaks, the database of the world is copied every
hour and every day. The copies are encrypted, and are deleted after 14 days at the latest. So what
you remove is gone from them 14 days later. Only when no new copy can be made does the last one
stay until that is repaired. Messages that wait to be read are in none.

The way between your device and the server of the world is encrypted, so nobody in between, such
as on an open Wi-Fi, can read it. The server itself has to read it to run the world.

We use all this to run the world and to keep it safe, and for nothing else. We do not sell it or
give it to others.

## In Apple's words

The App Store shows what an app collects, under names that are the same for all apps. Passing
something on at once does not count there, so your place in the world, how you hold your head and
your hands, and what you say to those nearby are only in the table above. This does count, only to
make the app work, linked to your name in the world, and never to follow you elsewhere:

| Apple's name | Here it is |
|---|---|
| Contacts | Your friends, requests, blocks and groups in this world. The app never reads the contacts on your device |
| Emails or Text Messages | What you write to a friend or a group, until it is read |
| Gameplay Content | The look of your figure, your land and cities, their names and their rights, the folders and saved places in your inventory, the shapes and pictures that you import, and the skin that you painted |
| Other User Content | What you write into notes in your inventory. What you report about somebody, with up to 10 of their messages, at most 90 days |
| User ID | The name you typed, and the public half of your key |
| Device ID | The public halves of keys that the app makes on each device, and its last network address. No number of the device itself |
| Product Interaction | When each of your devices last came |

A version without a world collects nothing.

## Getting rid of it

- **On the device:** delete the app. That removes your name, settings, look and log. The keys in
  the Keychain can stay; without the app they do nothing.
- **Friends and blocks:** end them on the Friends page.
- **Inventory:** delete what you want gone, then empty the trash.
- **A skin that you painted:** choose "Take the painted skin off" on the Avatar page and save. It goes
  within a week then, unless somebody else wears it.
- **What you imported:** take it away from land, and delete it in your inventory. Then it goes after a
  week. What others got from you stays theirs.
- **Land:** hold a pinch on it and choose "Let this land go".
- **Everything at once:** choose "Remove my data" in the settings while you are in the world. It
  removes your name, look, key, friends, groups, blocks, inventory, reports, waiting messages and
  all that you built from the server, and your name, look and key from the device. A friend can get your land;
  otherwise it is free. What a friend took as a gift from you stays with them, without you as its
  maker. Reports about you stay until we have dealt with them, at most 90 days.
  The copies of the database that are described above keep what you removed for up to 14 days
  more, and reports too.
- **In the Nexus network**, which carries the world, the entry of your device still stays
  then, with its last network address and without your name. The app cannot remove it yet. The
  servers of that network also keep a history of such entries, logs and copies, and no day is
  fixed yet on which those are deleted.
- **In the world** the server writes down who claimed, split or gave away which land, by a
  number and without a name. That list only grows, so that nobody can take land by
  rewriting it. If you cannot enter the world any more, [write to us](Support.md) to be removed.

## Children

Strangers can write and talk to each other in the world. The app covers rude words that are
written in English, and anyone who is at least 18 can switch that off, but nobody checks what
people write or say. To hear nobody, hold a pinch on a person and choose "Mute everybody near
me". Parents should decide whether a child may go there, and stay near.

## Questions and changes

[Write to us](Support.md) with any question. When something here changes, this page changes with it, and
its [history](https://github.com/Geramy/VisionWorld/commits/main/docs/Privacy.md) shows what and when.
