-- Messages to friends and groups until they were read, at most 30 days. UNLOGGED leaves
-- them out of PostgreSQL's journal, and so out of backups, which would keep private
-- messages for weeks longer. The price: all that wait are lost when PostgreSQL crashes.
-- It is the people's own choice of words, so nothing here may ever go into a log.
CREATE UNLOGGED TABLE mail (
    reader      bigint NOT NULL,
    id          bigint NOT NULL,
    -- For a friend 1, for a group 2, and 3 tells the reader that this message of theirs to
    -- the friend in `about` was never read.
    kind        smallint NOT NULL CHECK (kind BETWEEN 1 AND 3),
    -- The friend or group.
    about       bigint NOT NULL,
    writer      bigint NOT NULL,
    writer_name text NOT NULL,
    -- Milliseconds since 1970.
    sent_at     bigint NOT NULL,
    waits_since bigint NOT NULL,
    body        text NOT NULL,
    PRIMARY KEY (reader, id)
);
CREATE INDEX ON mail (waits_since);
