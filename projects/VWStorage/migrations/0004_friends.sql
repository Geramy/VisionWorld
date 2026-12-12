-- What friends may see of someone: 0 nothing, 1 the city they are in, 2 may also come to
-- them. NULL in a friendship means as for all friends.
ALTER TABLE people ADD openness smallint NOT NULL DEFAULT 0 CHECK (openness BETWEEN 0 AND 2);
ALTER TABLE friendships ADD low_shows smallint CHECK (low_shows BETWEEN 0 AND 2);
ALTER TABLE friendships ADD high_shows smallint CHECK (high_shows BETWEEN 0 AND 2);

-- `name` is what `person` knew the other as.
CREATE TABLE blocks (
    person  bigint NOT NULL REFERENCES people ON DELETE CASCADE,
    blocked bigint NOT NULL REFERENCES people ON DELETE CASCADE,
    name    text NOT NULL,
    PRIMARY KEY (person, blocked),
    CHECK (person <> blocked)
);
CREATE INDEX ON blocks (blocked);
