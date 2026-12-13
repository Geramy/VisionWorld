# The planet

The world is a ball with a radius of 1440 km. Its land is a function of the direction from the
middle, so it has no edges and no seams, and its poles are ordinary places.

## Two steps

1. **The plan** holds the planet in 5.3 million cells of about 2.2 km: heights, warmth, rain,
   lakes, great rivers and their deltas. `tools/planet` works it out once. Plates drift and meet,
   winds carry rain over the mountains, and water wears the land.
2. **The ground** is made from the plan on the spot, as finely as it is asked for.
   `vw::nature::Planet` does this in the app and in the server, so nobody has to send it.

Both use only arithmetic that every machine rounds alike. The same plan gives the same ground,
bit for bit, on a headset and on a Linux server. `PlanetTest` checks that.

## The file

The plan is one file of 5 MB, `assets-built/planet/planet.plan`. It is not in the repository.
Make it in a build folder for macOS or Linux:

```
cmake --build --preset release --target vw_make_planet
mkdir -p assets-built/planet
$(find build/release -name vw_make_planet -type f) assets-built/planet/planet.plan
```

The tool prints a check sum. `PlanetTest` names the one of the planet that everybody plays on.
Without the file the tests that need it are skipped.

`Planet` takes the bytes of the file, not a path. `Planet::mark()` gives the number of the recipe
and the check sum. Two programs with the same mark have the same ground. `PlanFile::kRecipe` goes
up whenever the same plan gives other ground.

## Names and places to start

`projects/VWNature/resources/places.txt` holds the names of continents, seas, mountains, rivers and
the places where people can start. The first start is the one for new people. Change the file at
will: the land does not depend on it.
