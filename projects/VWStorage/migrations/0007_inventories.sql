-- What people have: folders and items. See docs/Database.md.

-- Who wrote last left a random number. Whoever writes next has to know it, and can tell by
-- it whether a change was kept whose answer got lost.
CREATE TABLE inventories (
    person  bigint PRIMARY KEY REFERENCES people ON DELETE CASCADE,
    version bigint NOT NULL,
    mark    bigint NOT NULL,
    last_id bigint NOT NULL
);

-- What is in items, once for everyone who has the same. Empty `bytes`: the content is too
-- large for here, and lies elsewhere under its hash.
CREATE TABLE contents (
    hash  bytea PRIMARY KEY CHECK (length(hash) = 32),
    bytes bytea CHECK (length(bytes) <= 4096)
);

-- `folder` has no row for the top, 0, and for the folders that everyone has, below 100.
-- `maker` may be no more. `allowed` and `next_owner` are bits: 1 copy, 2 change, 4 give away.
CREATE TABLE inventory_entries (
    person      bigint NOT NULL REFERENCES inventories ON DELETE CASCADE,
    entry       bigint NOT NULL CHECK (entry >= 100),
    folder      bigint NOT NULL CHECK (folder >= 0),
    kind        smallint NOT NULL,
    name        text NOT NULL,
    made_at     bigint NOT NULL,
    changed_at  bigint NOT NULL,
    maker       bigint NOT NULL,
    allowed     smallint NOT NULL CHECK (allowed BETWEEN 0 AND 7),
    next_owner  smallint NOT NULL CHECK (next_owner & ~allowed = 0),
    content     bytea REFERENCES contents,
    thrown_from bigint,
    PRIMARY KEY (person, entry)
);
CREATE INDEX ON inventory_entries (content);
