# Native Raven entity records and player starts

The rebuilt converter now indexes source entity records and exports native
player-start markers from model-zero `collision`/`scene` operations. This extends
[native map export](q3-converter-native-map.md) under JKX-R06 in
[the roadmap](roadmap.md). It does not enable campaign entities or scripts.

## Source retention and output

`entityView_t` is an immutable record index over the caller-owned BSP entity
lump. Native `idList` stores record/string spans; strings remain in the original
buffer. The decoder preserves entity order, every key/value pair, duplicate keys,
literal backslashes and original source byte offsets. Lookup uses the first
case-insensitive key match, matching Raven's `G_SpawnString`; the original pairs
remain available for later field-specific interpretation. This is not a claim
that all Raven spawn-field duplicate-key policies are identical.

The original decoder follows the Raven entity-lump grammar observed in
`code/qcommon/q_shared.cpp` and `code/game/g_spawn.cpp` from the pinned local
OpenJK revision `260c59c2907187af555a676fe0cc798893bf7757`. No upstream parser
implementation was imported. Quoted strings have literal backslashes rather
than C escape processing. Whitespace, line/block comments and unquoted words are
supported. Unclosed strings/comments, incomplete pairs, nested records, empty
keys and hidden data after NUL termination fail explicitly. Unlike the original
fixed token buffer, oversized fields fail rather than silently truncating.

Each map operation adds `maps/q3convert/<stem>.entities.json` to its owned output
set. Version 1 records stable entity indices, source offsets/lengths and ordered
pair arrays. JSON strings encode each original byte as U+0000 through U+00FF;
non-ASCII/control bytes are escaped. Consumers recover bytes using that declared
encoding, without assuming UTF-8. Duplicate keys remain separate pairs. The engine
command binds the report to the complete BSP's SHA-256 using native `idCrypto`.
The library can also produce explicitly unbound reports with a null identity;
it rejects malformed supplied digest strings.

The default limits are 16 MiB entity text, 65,536 entities, 1,048,576 pairs,
1,024 pairs per entity and 65,536 bytes per token. A validation/counting pass
precedes allocation, followed by a filling pass. Both charge work and check
cancellation. Memory accounting includes the retained BSP and native metadata
under the 512 MiB operation budget. The command reserves entity/start storage
before geometry export and shares its remaining work allowance between map,
provenance and model writers. Failed opens expose no partial records; errors
identify an entity and byte offset. Reports and assets remain local and ignored.

## Start conversion and deferred behavior

For model zero, `info_player_start` and `info_player_deathmatch` become native
`info_player_start` markers named `q3_start_<source ID>`. Authored origin and full
pitch/yaw/roll are translated using native `idAngles::ToMat3`; the map stores an
explicit rotation matrix and source identity. Missing pose fields retain zero
defaults; malformed or nonfinite fields fail without truncation or guessing.
Submodel-only exports do not add whole-map player starts.

These are diagnostic spawn markers. Spawn conditions, campaign start selection,
target routing, scripts and cinematic consequences are not yet implemented.
Original target names, model references and script/spawn-condition fields survive
in provenance, not as active native campaign logic. All other source entity
classes remain deferred. No unsupported operation is counted as working behavior.

## Evidence

The expanded production native fixtures pass for record/pair order, duplicate
lookup, backslashes, byte-preserving JSON, vectors/scalars, native start identity
and matrix serialization, unchanged input, malformed records/numbers, invalid
indices, cancellation, early diagnostic reset, limits and failed provenance
writes. Windows Clang 22.1.3 Release client/dedicated builds and fresh selected
clangd diagnostics pass.

The explicit-identity retail audit passed all 45 JK2 and 57 JK3 installed maps:
87,330 entities, 377,393 ordered pairs and 449 valid start poses. Kejim Post has
1,849 entities/7,545 pairs; Kejim Base has 1,747/8,226. Together they retain the
expected 3,596 source entities. Maximum reported reader/entity working storage was
20,651,352 bytes including its source BSP, not process RSS. All BSP hashes matched
the inventory and retail archive size/mtime metadata remained unchanged.

The hidden synthetic room now compiles without appending a test-only start to the
generated map. Its source start at `(0,0,48)` with angles `(10,90,5)` produces a
finite orthonormal native axis, including expected pitch/roll components. Native
dmap floods and seals its interior and emits collision data. The provenance BSP
identity matches an independent Python SHA-256 check, and a source speaker/script
record survives in JSON without being activated in the map. The fixed baseline
runtime, quiet CFG and converter-export profile were reused. No gameplay test or
vanilla Q4 map was run.

Source entity behavior, material dependencies, native portals, patch collision,
retail scene compilation and the complete Kejim campaign remain unqualified.
