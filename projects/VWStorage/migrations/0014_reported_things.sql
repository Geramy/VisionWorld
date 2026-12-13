-- What a report about a thing needs, so that it can be hidden or taken away.

-- Nothing for a report about what somebody wrote or did. The thing may be gone by now.
ALTER TABLE reports ADD COLUMN thing bigint;
-- The SHA-256 of the file that the thing looked like, and who brought that first.
ALTER TABLE reports ADD COLUMN model bytea CHECK (length(model) = 32);
ALTER TABLE reports ADD COLUMN importer bigint;
ALTER TABLE reports ADD COLUMN importer_name text;
