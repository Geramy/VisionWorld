# Send the app to TestFlight

```sh
tools/deploy/testflight.sh visionos archive check number send
tools/deploy/testflight_builds.py give visionos <build> [group]...
```

The first line archives the app, looks whether it is fit for testers, gives it a build number
that Apple has not seen and sends it. The second waits until Apple has the build ready, says
what to test and gives it to the groups named there. Both programs say at their top what they
need, such as a key for App Store Connect.

The build knows no server, so people explore on their own there. The check stops when it finds
an address of a private network or the name of a test person in the app.

| Group | Who | When they get a build |
|---|---|---|
| `Owner` | The owner of the account | At once |
| `NexusVisionWorld` | People whom the owner invites | When named, after Apple's beta review |
| `Public` | Everyone with the public link, once `open` opened it | When named, after Apple's beta review |

Apple looks at one build of a version at a time, and at no more than six a day. A build that
comes too early for that stays with the owner, and the others get a later one.

The texts for testers and for Apple are the `.txt` files in `tools/deploy`. The name under the
icon, the build number and Apple's other questions are answered in `cmake/AppStore.cmake` for
every app of the project. Nothing here submits an app to the App Store.
