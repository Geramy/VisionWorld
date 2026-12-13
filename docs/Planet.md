# The planet

The world is a ball with a radius of 1440 km. Its land is a function of the direction from the
middle, so it has no edges and no seams, and its poles are ordinary places.

## Three steps

1. **The plan** holds the planet in 5.3 million cells of about 2.2 km: heights, warmth, rain,
   lakes, the way of the water, great rivers and their deltas. `tools/planet` works it out once. Plates drift and meet,
   winds carry rain over the mountains, and water wears the land.
2. **The ground** is made from the plan on the spot, as finely as it is asked for.
   `vw::nature::Planet` does this in the app and in the server, so nobody has to send it.
3. **Running water** shapes the land that people walk on: valleys, streams, rivers with islands and
   bends, beaches in the bays. `vw::nature::PlanetGround` works it out for one area at a time,
   on a thread of its own, when somebody comes near.

All three use only arithmetic that every machine rounds alike. The same plan gives the same ground,
bit for bit, on a headset and on a Linux server. `PlanetTest` and `PlanetGroundTest` check that.

## Areas

An area is the land whose water comes to the same stretch of a river, about 20 km wide. Its border
runs along the ridges, where no water crosses it. Towards the border the worn ground becomes the
ground of the plan again, so neighbours meet without knowing each other. Rivers are the only thing
that crosses a border. Their courses, levels and widths come from the plan alone (`ChannelCourse`),
so both sides draw the same river.

`PlanetGround::is_ready()` says whether the land under a piece is worked out, and asks for it if
not. `heights()` and `water()` wait for it. Pieces with cells of more than 70 m show the ground of
the plan and never wait.

## The file

The plan is one file of 6 MB, `assets-built/planet/planet.plan`. It is not in the repository.
Make it in a build folder for macOS or Linux:

```
cmake --build --preset release --target vw_make_planet
mkdir -p assets-built/planet
$(find build/release -name vw_make_planet -type f) assets-built/planet/planet.plan
```

The tool prints a check sum. `PlanetTest` names the one of the planet that everybody plays on.
Without the file the tests that need it are skipped.

A server keeps the plan in about 70 MB: each cell holds which of a few numbers it has (`KeptPlan`),
so nothing is rounded and the ground is the same to the last bit.

`Planet` takes the bytes of the file, not a path. `Planet::mark()` gives the number of the recipe
and the check sum. Two programs with the same mark have the same ground. `PlanFile::kRecipe` goes
up whenever the same plan gives other ground.

## Running it

A server takes a folder with `planet.plan` and `places.txt`:

```
cp projects/VWNature/resources/places.txt assets-built/planet/
build/release/projects/VWServer/vw_server --planet assets-built/planet
```

Newcomers arrive at the first start in `places.txt`, or so many metres east of it as `--arrive-east
631` says: on the square of a town, for example. The grid of cities begins at the start in both
cases, so never move the start of a world that has cities. Without `--planet` the world is a smooth
ball, which is what the tests use. `vw_server_nexus` reads `/usr/local/share/vision-world/planet`,
where the scripts in `tools/deploy` put both files, and does not start without them.

Apps load no such file. They get their land from the server, also what they show from afar.

## Names and places to start

`projects/VWNature/resources/places.txt` holds the names of continents, seas, mountains, rivers and
the places where people can start. The first start is the one for new people. Change the file at
will: the land does not depend on it. Programs are built with this file too, so that the app knows
where the first start is. `StartsTest` checks that every start is dry and level.
