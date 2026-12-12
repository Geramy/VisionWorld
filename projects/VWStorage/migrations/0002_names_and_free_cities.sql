-- What people call themselves, so that others can read who owns land.
ALTER TABLE people ADD name text NOT NULL DEFAULT '';

-- Free cities are limited for each headset and for each hour, not only for each person.
ALTER TABLE cities ADD founded_on bytea CHECK (length(founded_on) = 32);
ALTER TABLE cities ADD founded_at bigint NOT NULL DEFAULT 0;
