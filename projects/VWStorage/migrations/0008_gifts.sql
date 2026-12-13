-- Things on the way from one person to another. See docs/Database.md.

-- `receiver` has to say yes or no. `is_moved`: the giver does not have it any more.
-- `is_back`: it was not wanted, and waits until its giver is here.
CREATE TABLE gifts (
    gift     bigint PRIMARY KEY,
    giver    bigint NOT NULL REFERENCES people ON DELETE CASCADE,
    receiver bigint NOT NULL REFERENCES people ON DELETE CASCADE,
    is_moved boolean NOT NULL,
    is_back  boolean NOT NULL,
    given_at timestamptz NOT NULL DEFAULT now()
);
CREATE INDEX ON gifts (giver);
CREATE INDEX ON gifts (receiver);

-- As in inventory_entries, but `entry` counts from 1 in each gift and the outermost lie in 0.
CREATE TABLE gift_entries (
    gift        bigint NOT NULL REFERENCES gifts ON DELETE CASCADE,
    entry       bigint NOT NULL CHECK (entry > 0),
    folder      bigint NOT NULL CHECK (folder >= 0 AND folder < entry),
    kind        smallint NOT NULL,
    name        text NOT NULL,
    made_at     bigint NOT NULL,
    changed_at  bigint NOT NULL,
    maker       bigint NOT NULL,
    allowed     smallint NOT NULL CHECK (allowed BETWEEN 0 AND 7),
    next_owner  smallint NOT NULL CHECK (next_owner & ~allowed = 0),
    content     bytea REFERENCES contents,
    thrown_from bigint,
    PRIMARY KEY (gift, entry)
);
CREATE INDEX ON gift_entries (content);
