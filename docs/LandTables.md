# Tables for land

What PostgreSQL has to keep once it implements `ILandStore` (`projects/VWLand`). One
`LandChanges` is one transaction. Nothing here exists yet.

Ids are 64-bit: the number of the server that gave it out, then a 48-bit count. They
are never used again. Store them as `bigint`. Times are whole seconds in UTC, and an
empty end means for good.

| Table | Columns | Key |
|---|---|---|
| `server_ids` | `server`, `last_id` | `server` |
| `people` | `person`, `is_suspended`, `suspended_until` | `person` |
| `friendships` | `low`, `high`, `asked_by`, `is_accepted` | `low, high` |
| `groups` | `group_id`, `name`, `next_role`, `next_joined` | `group_id` |
| `group_roles` | `group_id`, `role`, `name`, `on_group_land`, `manages_members` | `group_id, role` |
| `group_members` | `group_id`, `person`, `role`, `joined` | `group_id, person` |
| `group_invitations` | `group_id`, `person` | `group_id, person` |
| `cities` | `city`, `x`, `z`, `name`, `founder`, `lowest_ground`, `highest_ground`, `highest_build` | `city` |
| `areas` | `area`, `city`, `owner_person`, `owner_group`, `tiles`, `is_road`, `offer_credits`, `offer_person`, `offer_group` | `area` |
| `access_lists` | `area` | `area` |
| `grants` | `area`, `subject_kind`, `subject`, `role`, `actions`, `until` | `area, subject_kind, subject, role` |
| `bans` | `area`, `person`, `until` | `area, person` |
| `regions` | `region`, `kind`, `name` | `region` |
| `region_members` | `region`, `member`, `place` | `member` |
| `region_invitations` | `region`, `member` | `region, member` |
| `land_log` | `line`, `at`, `by`, `deed`, `about` | `line` |

What the database must refuse as well, in case two servers ever work on one city:

- `cities (x, z)` is unique, so a place is claimed once.
- An area has at most one owner: never both `owner_person` and `owner_group`. It has
  neither when the last owner is no more.
- `offer_credits` is above 0 when there is an offer.
- `region_members (region, place)` is unique. The lowest place leads.
- `friendships` has `low < high`.
- `land_log` only takes new lines.

Notes:

- `tiles` is 512 bytes: 64 rows along z of 64 bits along x, as `TileSet::rows()`.
- `actions` and `on_group_land` are `ActionSet::bits()`. The numbers of `Action`,
  `Deed` and the kinds of subject are stored, so never renumber them.
- An area without a row in `access_lists` is open to visitors. With a row and no
  grants it is private.
- Owners, founders and subjects are not foreign keys to `people`: land outlives its
  owner, and the log outlives everyone.
- Index `areas (city)`, `areas (owner_person)`, `areas (owner_group)` and
  `cities (founder)`.
