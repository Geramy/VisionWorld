-- The files that people import. Their bytes lie beside the database. See docs/Imports.md.

-- `model` is the SHA-256 of its file. Whoever removes their account is no longer named here.
CREATE TABLE imported_models (
    model         bytea PRIMARY KEY CHECK (length(model) = 32),
    bytes         integer NOT NULL CHECK (bytes > 0),
    -- 0 for a thing. Other numbers are for what else people will make from files.
    kind          smallint NOT NULL DEFAULT 0,
    triangles     integer NOT NULL CHECK (triangles > 0 OR kind <> 0),
    materials     integer NOT NULL,
    size_x        integer NOT NULL,
    size_y        integer NOT NULL,
    size_z        integer NOT NULL,
    -- Of those files that were not there yet when it came.
    new_bytes     bigint NOT NULL,
    weight        bigint NOT NULL,
    importer      bigint REFERENCES people ON DELETE SET NULL,
    imported_at   bigint NOT NULL,
    -- Nobody sees it and nobody can import it again.
    is_taken_away boolean NOT NULL
);
CREATE INDEX ON imported_models (importer);

-- The files with the pictures of a model. Several models may use the same.
CREATE TABLE model_pages (
    model bytea REFERENCES imported_models ON DELETE CASCADE,
    place smallint,
    file  bytea NOT NULL CHECK (length(file) = 32),
    bytes integer NOT NULL CHECK (bytes > 0),
    PRIMARY KEY (model, place)
);

-- What a thing looks like instead of its shape.
ALTER TABLE things ADD COLUMN model bytea REFERENCES imported_models;
ALTER TABLE things_at_home ADD COLUMN model bytea;
CREATE INDEX ON things (model) WHERE model IS NOT NULL;
CREATE INDEX ON things_at_home (model) WHERE model IS NOT NULL;

-- `vw_database take-model` asks the running server for this.
ALTER TABLE thing_orders ADD COLUMN model bytea REFERENCES imported_models ON DELETE CASCADE;
ALTER TABLE thing_orders DROP CONSTRAINT thing_orders_check1;
ALTER TABLE thing_orders ADD CHECK (num_nonnulls(person, thing, model) = 1);
