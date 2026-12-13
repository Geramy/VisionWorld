-- Cities lie anywhere on the planet: squares of 1024 m. See docs/Database.md.

-- middle_x, middle_y and middle_z are steps of 1/65536 m from the centre of the planet, at
-- the level of the sea. y points to the north pole and z to where longitude 0 meets the
-- equator. ahead_x, ahead_y and ahead_z are the direction of the city's -z, 2^30 long.
ALTER TABLE cities
    ADD middle_x bigint,
    ADD middle_y bigint,
    ADD middle_z bigint,
    ADD ahead_x  integer,
    ADD ahead_y  integer,
    ADD ahead_z  integer;

-- The cities of the flat world keep their neighbours. Their old origin lies at 27.0539 degrees
-- north and 40.103 degrees west, where everybody starts, and -z still points north.
WITH start AS (
    SELECT cosd(27.0539) * sind(-40.103) AS up_x, sind(27.0539) AS up_y, cosd(27.0539) * cosd(-40.103) AS up_z,
           cosd(-40.103) AS east_x, 0.0::double precision AS east_y, -sind(-40.103) AS east_z,
           -sind(27.0539) * sind(-40.103) AS north_x, cosd(27.0539) AS north_y,
           -sind(27.0539) * cosd(-40.103) AS north_z
), way AS (
    SELECT city, x * 1024.0::double precision AS east, z * -1024.0::double precision AS north,
           sqrt(x::double precision ^ 2 + z::double precision ^ 2) * 1024.0 AS metres
    FROM cities
), turn AS (
    SELECT city, cos(metres / 1440000.0) AS up_share,
           CASE WHEN metres = 0 THEN 0 ELSE sin(metres / 1440000.0) * east / metres END AS east_share,
           CASE WHEN metres = 0 THEN 0 ELSE sin(metres / 1440000.0) * north / metres END AS north_share
    FROM way
), place AS (
    SELECT city, north_share / (1 + up_share) AS bend, start.*,
           up_share * up_x + east_share * east_x + north_share * north_x AS x,
           up_share * up_y + east_share * east_y + north_share * north_y AS y,
           up_share * up_z + east_share * east_z + north_share * north_z AS z
    FROM turn CROSS JOIN start
)
UPDATE cities
SET middle_x = round(place.x * 1440000.0 * 65536), middle_y = round(place.y * 1440000.0 * 65536),
    middle_z = round(place.z * 1440000.0 * 65536),
    ahead_x = round((north_x - bend * (up_x + place.x)) * 1073741824),
    ahead_y = round((north_y - bend * (up_y + place.y)) * 1073741824),
    ahead_z = round((north_z - bend * (up_z + place.z)) * 1073741824)
FROM place
WHERE place.city = cities.city;

ALTER TABLE cities
    ALTER middle_x SET NOT NULL,
    ALTER middle_y SET NOT NULL,
    ALTER middle_z SET NOT NULL,
    ALTER ahead_x SET NOT NULL,
    ALTER ahead_y SET NOT NULL,
    ALTER ahead_z SET NOT NULL,
    DROP x,
    DROP z;
CREATE INDEX ON cities (middle_x);
