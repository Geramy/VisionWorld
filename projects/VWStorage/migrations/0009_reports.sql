-- What people reported, until someone has dealt with it, at most 90 days. The server has
-- proven that each message was sent to the reporter just like this.
CREATE TABLE reports (
    id       bigint PRIMARY KEY,
    -- Milliseconds since 1970.
    made_at  bigint NOT NULL,
    reporter bigint NOT NULL,
    reported bigint NOT NULL,
    -- 1 insults, 2 threats, 3 sexual, 4 a child in danger, 5 advertising, 6 other,
    -- 7 their name, 8 how they behave
    reason   smallint NOT NULL CHECK (reason BETWEEN 1 AND 8),
    -- What the reported person was called then.
    name     text NOT NULL
);
CREATE INDEX ON reports (made_at);

CREATE TABLE reported_messages (
    report      bigint NOT NULL REFERENCES reports ON DELETE CASCADE,
    number      smallint NOT NULL,
    -- 0 nearby, 1 to the reporter, 2 to a group
    kind        smallint NOT NULL CHECK (kind BETWEEN 0 AND 2),
    writer_name text NOT NULL,
    sent_at     bigint NOT NULL,
    body        text NOT NULL,
    PRIMARY KEY (report, number)
);
