-- Server-side Luau scripts attached to placed things, surviving server restarts.

CREATE TABLE thing_scripts (
    thing bigint PRIMARY KEY REFERENCES things(thing) ON DELETE CASCADE,
    source text NOT NULL CHECK (octet_length(source) <= 32768),
    is_enabled boolean NOT NULL DEFAULT TRUE,
    updated_at timestamptz NOT NULL DEFAULT now()
);
