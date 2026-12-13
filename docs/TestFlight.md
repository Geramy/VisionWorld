# Send the app to TestFlight

```sh
tools/deploy/testflight.sh visionos archive check number send
tools/deploy/testflight_builds.py give visionos <build> [group]...
```

The first line archives the app, looks whether it is fit for testers, gives it a build number
that Apple has not seen and sends it. The second waits until Apple has the build ready, says
what to test and gives it to the groups named there. Both programs say at their top what they
need, such as a key for App Store Connect.

**The version stays 0.1.0.** Only the build number rises, which is the number of commits and needs
no hand. Apple's beta review looks at the first build of a new version for days, so testers would
wait for it. `testflight.sh` refuses to check or send any other version, until the owner of the
account decides on a new one and changes `kept_version` there.

Whenever the live world moves to a new protocol, every app that is out there has to follow. This
archives, checks and sends this commit for all three systems, and gives it to the groups:

```sh
VW_LIVE_PROTOCOLS=11 VW_GROUPS=NexusVisionWorld,Public tools/deploy/testflight_all.sh all
```

A build of `testflight.sh` alone knows no server, so people explore on their own there. With
`VW_WORLD_DOOR=nexus` in front it goes to the live world, with the settings that [The app](Nexus.md#the-app) names. The check stops
when such an app does not know the way there, when any other does, and when it finds an address of a
private network or the name of a test person.

| Group | Who | When they get a build |
|---|---|---|
| `Owner` | The owner of the account | At once |
| `Internal Team` | People with a role in the account, whom the owner chooses in App Store Connect | At once, as soon as it is sent |
| `NexusVisionWorld` | People whom the owner invites | When named, after Apple's beta review |
| `Public` | Everyone with the public link, once `open` opened it | When named, after Apple's beta review |

Apple looks at one build of a version at a time, and at no more than six a day. A build that
comes too early for that stays with the owner, and the others get a later one.

An app that goes to the world through Nexus (`VW_WORLD_DOOR=nexus`) encrypts with algorithms that
it brings itself. They are standard ones, for which Apple wants no papers outside France. Its build
needs `testflight_builds.py encryption <system> <build>` before `give`, which tells Apple so. The
command looks at App Store Connect first, and sends nothing while France is switched on there. An
algorithm of our own would need papers, and this command must not be used for it.

What the server of the world keeps about people is in `tools/deploy/collected.json`, in the words
of App Store Connect. The app's privacy file is made from it, and the check stops an app when that
file, the list and [Privacy](Privacy.md) do not name the same. Whoever lets the server keep
something new adds it to the list and the page in the same commit, and the owner changes the
answers in App Store Connect, where no program can. What the server only passes on does not
count for Apple, but belongs on the page.

The texts for testers and for Apple are the `.txt` files in `tools/deploy`. The name under the
icon, the build number and Apple's other questions are answered in `cmake/AppStore.cmake` for
every app of the project. Nothing here submits an app to the App Store.

## The page in the App Store

```sh
tools/deploy/store_page.py save <folder>
tools/deploy/store_page.py texts tools/deploy/store_page
```

The first line keeps what is on the page now, the second sends the texts. Pictures and films go
the same way; the program says at its top how their folders look. It only fills in the page of
the version that is being prepared. It never submits that version and never touches a price.

## By itself, with Xcode Cloud

Every change on `main` is built and tested on GitHub's machines, the server on Linux and the
apps for the headset, the iPhone, the iPad and the Mac on a Mac; see the [runs](https://github.com/Geramy/VisionWorld/actions). The branch `testflight`
follows `main`: it moves to the newest commit that passed, at most every six hours, and not for
text or tests alone.

Xcode Cloud is not connected yet, so builds are sent by hand as above. Once it is, it watches
that branch, builds the app, signs it and gives it to the testers. No key for it has to lie in
the repository or on GitHub.

- `apple/VisionWorld.xcodeproj` is there for Xcode Cloud, which wants a project that is always in
  the repository. It holds no sources: its only step calls `testflight.sh visionos archive check`.
  To work on the app, use the project that [CMake makes](VisionPro.md).
- `apple/ci_scripts` installs CMake there, and checks the finished archive.
- Xcode Cloud counts its builds itself, from 1000 on, so builds by hand stay below that. From
  its first build only it sends. A build by hand would take the next number, which Xcode Cloud
  then needs; in an emergency set `VW_BUILD_NUMBER` to one that neither has used.
- To archive with it on your own Mac, write `DEVELOPMENT_TEAM = <your team id>` into
  `apple/Team.xcconfig`, which git ignores.

## The people

The sixteen people are too large for the repository, so they are in a
[release](https://github.com/Geramy/VisionWorld/releases/tag/people-3) of it. This gets them,
checks their SHA-256 and prints the folder:

```sh
cmake --preset xcode -DVW_PEOPLE_DIR="$(tools/downloads/get.py people)"
```

To change them, put the files that `tools/avatar/pack_people.py` writes into a `people.tar.gz` in
a new release, `people-4` and so on, and its address and SHA-256 into
`tools/downloads/downloads.json`. Never change a release that exists, as older versions of the
code still ask for it. Only what is in [Sources](avatar/Sources.md) may be in them.
