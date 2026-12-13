-- What vw_database suspend and allow ask of the running server, which holds everyone in
-- memory. It reads them every few seconds and deletes them once they are done.
CREATE TABLE suspension_orders (
    id           bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    person       bigint NOT NULL REFERENCES people ON DELETE CASCADE,
    is_suspended boolean NOT NULL,
    -- Seconds since 1970. NULL for good.
    until        bigint,
    CHECK (is_suspended OR until IS NULL)
);
