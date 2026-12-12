-- The shape that the natural ground had when a city was claimed, so that a later change to
-- the world cannot move land that has an owner.
ALTER TABLE cities ADD ground integer NOT NULL DEFAULT 1;
