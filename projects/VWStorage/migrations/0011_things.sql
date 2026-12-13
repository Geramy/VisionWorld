-- What people put on land. See docs/Database.md.

-- x, y and z are steps of 1/65536 m in the flat frame of the city, from its corner and the
-- level of the sea. Sizes are millimetres. The turn is a quaternion whose length is 32767.
CREATE TABLE things (
    thing     bigint PRIMARY KEY,
    city      bigint NOT NULL REFERENCES cities ON DELETE CASCADE,
    owner     bigint NOT NULL REFERENCES people ON DELETE CASCADE,
    placed_at bigint NOT NULL,
    shape     smallint NOT NULL,
    material  smallint NOT NULL,
    color     integer NOT NULL,
    hold      smallint NOT NULL,
    size_x    integer NOT NULL CHECK (size_x > 0),
    size_y    integer NOT NULL CHECK (size_y > 0),
    size_z    integer NOT NULL CHECK (size_z > 0),
    x         integer NOT NULL,
    y         integer NOT NULL,
    z         integer NOT NULL,
    turn_x    smallint NOT NULL,
    turn_y    smallint NOT NULL,
    turn_z    smallint NOT NULL,
    turn_w    smallint NOT NULL
);
CREATE INDEX ON things (city);
CREATE INDEX ON things (owner);

-- Things that had to leave the land of someone else, as they stood there, until their owners
-- can have them back. Always the same columns as `things`, in the same order. The city may be
-- no more.
CREATE TABLE things_at_home (
    LIKE things INCLUDING CONSTRAINTS,
    PRIMARY KEY (thing),
    FOREIGN KEY (owner) REFERENCES people ON DELETE CASCADE
);
CREATE INDEX ON things_at_home (owner);
