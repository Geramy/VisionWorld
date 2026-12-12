-- Land, people and their rights. See docs/Database.md.

-- One row for each world server. The server that started last under a number holds
-- its epoch; an older one can store nothing any more.
CREATE TABLE servers (
    server      integer PRIMARY KEY CHECK (server BETWEEN 0 AND 65535),
    epoch       bigint NOT NULL DEFAULT 1,
    last_change bigint NOT NULL DEFAULT 0,
    last_id     bigint NOT NULL DEFAULT 0
);

-- `version` counts up with every change to the row and to what belongs to it. Who
-- writes with an older number has missed something and changes nothing.

CREATE TABLE people (
    person          bigint PRIMARY KEY,
    is_suspended    boolean NOT NULL,
    suspended_until bigint,
    version         bigint NOT NULL DEFAULT 1,
    CHECK (is_suspended OR suspended_until IS NULL)
);

-- The key by which a person is known again, on any headset.
CREATE TABLE identities (
    proof  bytea PRIMARY KEY CHECK (length(proof) = 32),
    person bigint NOT NULL UNIQUE REFERENCES people ON DELETE CASCADE
);

-- A headset gives no rights.
CREATE TABLE devices (
    device    bytea PRIMARY KEY CHECK (length(device) = 32),
    person    bigint NOT NULL REFERENCES people ON DELETE CASCADE,
    last_seen bigint NOT NULL
);
CREATE INDEX ON devices (person);

-- A person cannot go while a friendship or group still names them. That stops one
-- server from removing someone whom another is just adding to a group.

-- Two people can end a friendship and begin another. A number that is never used
-- twice tells the two apart.
CREATE SEQUENCE friendship_versions;

CREATE TABLE friendships (
    low         bigint NOT NULL REFERENCES people,
    high        bigint NOT NULL REFERENCES people,
    asked_by    bigint NOT NULL,
    is_accepted boolean NOT NULL,
    version     bigint NOT NULL DEFAULT nextval('friendship_versions'),
    PRIMARY KEY (low, high),
    CHECK (low <> high AND asked_by IN (low, high))
);
CREATE INDEX ON friendships (high);

CREATE TABLE groups (
    group_id    bigint PRIMARY KEY,
    name        text NOT NULL,
    next_role   bigint NOT NULL,
    next_joined bigint NOT NULL,
    version     bigint NOT NULL DEFAULT 1
);

CREATE TABLE group_roles (
    group_id        bigint NOT NULL REFERENCES groups ON DELETE CASCADE,
    role            bigint NOT NULL,
    name            text NOT NULL,
    on_group_land   smallint NOT NULL,
    manages_members boolean NOT NULL,
    PRIMARY KEY (group_id, role)
);

CREATE TABLE group_members (
    group_id bigint NOT NULL REFERENCES groups ON DELETE CASCADE,
    person   bigint NOT NULL REFERENCES people,
    role     bigint NOT NULL,
    joined   bigint NOT NULL,
    PRIMARY KEY (group_id, person),
    FOREIGN KEY (group_id, role) REFERENCES group_roles
);
CREATE INDEX ON group_members (person);

CREATE TABLE group_invitations (
    group_id bigint NOT NULL REFERENCES groups ON DELETE CASCADE,
    person   bigint NOT NULL REFERENCES people,
    PRIMARY KEY (group_id, person)
);
CREATE INDEX ON group_invitations (person);

-- Founders and owners may be people who are no more, so they refer to nobody.
CREATE TABLE cities (
    city           bigint PRIMARY KEY,
    x              integer NOT NULL,
    z              integer NOT NULL,
    name           text NOT NULL,
    founder        bigint NOT NULL,
    lowest_ground  real NOT NULL,
    highest_ground real NOT NULL,
    highest_build  real NOT NULL,
    version        bigint NOT NULL DEFAULT 1,
    UNIQUE (x, z)
);
CREATE INDEX ON cities (founder);

CREATE TABLE areas (
    area          bigint PRIMARY KEY,
    city          bigint NOT NULL REFERENCES cities ON DELETE CASCADE,
    owner_person  bigint,
    owner_group   bigint,
    tiles         bytea NOT NULL CHECK (length(tiles) = 512),
    is_road       boolean NOT NULL,
    offer_credits bigint CHECK (offer_credits > 0),
    offer_person  bigint,
    offer_group   bigint,
    CHECK (num_nonnulls(owner_person, owner_group) <= 1),
    CHECK (num_nonnulls(offer_person, offer_group) <= 1),
    CHECK (offer_credits IS NOT NULL OR num_nonnulls(offer_person, offer_group) = 0)
);
CREATE INDEX ON areas (city);
CREATE INDEX ON areas (owner_person);
CREATE INDEX ON areas (owner_group);

-- An area without a row here is open to visitors. With a row and no grants it is
-- private.
CREATE TABLE access_lists (
    area bigint PRIMARY KEY REFERENCES areas ON DELETE CASCADE
);

-- Kinds of subject: 0 person, 1 group, 2 friends of the owner, 3 landowners of a
-- city, state or country, 4 everyone. `subject` is 0 when the kind says it all, and
-- `role` is -1 for the whole group.
CREATE TABLE grants (
    area         bigint NOT NULL REFERENCES access_lists ON DELETE CASCADE,
    subject_kind smallint NOT NULL CHECK (subject_kind BETWEEN 0 AND 4),
    subject      bigint NOT NULL,
    role         bigint NOT NULL,
    actions      smallint NOT NULL,
    until        bigint,
    PRIMARY KEY (area, subject_kind, subject, role)
);

CREATE TABLE bans (
    area   bigint NOT NULL REFERENCES access_lists ON DELETE CASCADE,
    person bigint NOT NULL,
    until  bigint,
    PRIMARY KEY (area, person)
);

-- Kinds: 0 state, 1 country.
CREATE TABLE regions (
    region  bigint PRIMARY KEY,
    kind    smallint NOT NULL CHECK (kind BETWEEN 0 AND 1),
    name    text NOT NULL,
    version bigint NOT NULL DEFAULT 1
);

-- Nobody is in two regions. The lowest place leads.
CREATE TABLE region_members (
    member bigint PRIMARY KEY,
    region bigint NOT NULL REFERENCES regions ON DELETE CASCADE,
    place  integer NOT NULL,
    UNIQUE (region, place)
);

CREATE TABLE region_invitations (
    region bigint NOT NULL REFERENCES regions ON DELETE CASCADE,
    member bigint NOT NULL,
    place  integer NOT NULL,
    PRIMARY KEY (region, member)
);

CREATE TABLE land_log (
    line   bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    server integer NOT NULL,
    change bigint NOT NULL,
    at     bigint NOT NULL,
    by     bigint NOT NULL,
    deed   smallint NOT NULL,
    about  bigint NOT NULL
);
CREATE INDEX ON land_log (about);

CREATE FUNCTION refuse_change() RETURNS trigger LANGUAGE plpgsql AS $$
BEGIN
    RAISE EXCEPTION '% only takes new lines', TG_TABLE_NAME;
END
$$;
CREATE TRIGGER land_log_only_grows BEFORE UPDATE OR DELETE OR TRUNCATE ON land_log
    FOR EACH STATEMENT EXECUTE FUNCTION refuse_change();
