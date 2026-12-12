# Privacy

What Nexus Vision World knows about you, where it is, and how to get rid of it. This page
is for the app and for the world that the project runs. "We" are the makers of the project,
and [Support](Support.md) says how to reach us. Written on 12 December 2026.

**In short:** there are no advertisements, no tracking and no tools of others that watch
what you do. The app needs no account, and no mail address, phone number or real name. Any name
will do.

## What stays on your device

- **Your name in the world**, your settings, your look, and whom you muted.
- **A secret key**, made at random. It shows the world that you are the same person as last
  time. It lies in the Keychain. The one for the permanent world can come to your other
  devices through iCloud Keychain, if you use that.
- **The chat**, at most the last 100 messages of each conversation, until you close the app.
- **A log** named `startup.log`: when the app started, its version and that of the system,
  how connecting went, how evenly the pictures came, how high your eyes are, and which
  options you chose. It starts over once it is 64 KB long. Nobody gets it unless you send it.

## Your hands, your head and your room

- **Hands:** the app asks for permission to track them, and needs it for one thing only: to see
  that you swing both hands up, and let you jump. It reads how high your hands are. That
  never leaves the device. Everything else works if you say no, or switch off
  "Jump by swinging both hands up".
- **Eyes:** visionOS does not tell apps where you look. When you pinch, the app learns what
  you pinched at.
- **Head:** the app has to know where your head is to draw the world around you. In a world with
  others, it sends where you stand, how you move and which way you face, not how you hold your head.
- **Your room:** the app does not look at it. It uses no camera and no microphone.

## What goes to the world

When the app is connected to a world, this goes to its server, as the world would not work
without it:

| What | Who sees it | How long the server keeps it |
|---|---|---|
| The name you typed | Everyone near you, your friends, and those who see whose land it is | Until you ask us to remove it |
| Where you are in the world, how you move and which way you face | Those near you | Only while you are there |
| What you write to those nearby | Everyone within 25 m | Not at all. It is passed on at once |
| What you write to a friend or a group | Your friend, or everyone in the group | Until they have read it, at most 30 days. Not in backups |
| Friends, requests and blocks | You and the other person. Nobody is told that they were blocked | Until you end them |
| Land, its name and its rights | Everyone | Until you let it go |
| The public half of your key and of that of your device, and when the device last came | The server | Until you ask us to remove it |
| Your network address | The server, and the company whose machine it runs on | While you are connected, and some minutes longer, so that nobody can come in over and over |

Without a world to connect to, the app says that you are exploring on your own, and
nothing of this leaves the device.

We use all this to run the world and to keep it safe, and for nothing else. We do not sell it or
give it to others.

## The test world

The first world that opens for everyone is a test. Two things are different there:

- **It is not encrypted.** Whoever can listen on the way, such as on an open Wi-Fi, could read what
  you write, or pretend to be you in this world. Write nothing there that is not meant for everyone.
- **It keeps nothing for long.** Names, friends and land are only in the memory of the
  server, and are gone each time it starts again.

The permanent world will use an encrypted connection and a database.

## Getting rid of it

- **On the device:** delete the app. That removes your name, settings, look and log. The keys in
  the Keychain can stay; without the app they do nothing.
- **Friends and blocks:** end them on the Friends page.
- **Land:** hold a pinch on it and choose "Let this land go".
- **In the test world:** everything goes when it starts again.
- **In the permanent world** the server writes down who claimed, split or gave away which land, by a
  number and without a name. That list only grows, so that nobody can take land by
  rewriting it. To have everything else about you removed, [write to us](Support.md).

## Children

Strangers can write to each other in the world, and messages are not checked before they
appear. Parents should decide whether a child may go there, and stay near.

## Questions and changes

[Write to us](Support.md) with any question. When something here changes, this page changes with it, and
its [history](https://github.com/Geramy/VisionWorld/commits/main/docs/Privacy.md) shows what and when.
