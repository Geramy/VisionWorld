-- What those who run the world do about things that people put on land. See docs/Things.md.

-- Nobody sees what they put there, and they can put nothing more.
ALTER TABLE people ADD COLUMN has_hidden_things boolean NOT NULL DEFAULT false;

-- What vw_database hide-things, show-things and take-thing ask of the running server, like
-- suspension_orders. An order is about a person, to hide or to show their things, or about one
-- thing, to take it away.
CREATE TABLE thing_orders (
    id        bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    person    bigint REFERENCES people ON DELETE CASCADE,
    is_hidden boolean,
    thing     bigint REFERENCES things ON DELETE CASCADE,
    CHECK ((person IS NULL) = (is_hidden IS NULL)),
    CHECK ((person IS NULL) <> (thing IS NULL))
);
