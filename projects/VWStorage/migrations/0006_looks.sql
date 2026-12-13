-- How someone has chosen to look, as in schemas/looks/Look.fbs. NULL until they choose.
ALTER TABLE people ADD look bytea CHECK (octet_length(look) < 4096);
