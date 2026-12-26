# JKX map conversion rules

Edit [the source rules](../../content/jkx/maprules) and stage them with
`jkx-stage`. The client reads `jkx/maprules/<title>/<stem>.rules` next to
the executable before mounting generated packs. Release archives carry
the same files. Keep them outside generated PK4s. The source BSP basename
selects the rules even when a survey writes a prefixed filename.

A normal campaign map needs no rule file. Pit and Yavin1b use that path.
Kejim Post, Kejim Base, Yavin1 and Academy1 retain lighting edits. Pit2
derives from Pit and owns the custom player loadout, duel triggers and
five-light layout. Rebuilding Pit alone keeps the ordinary Kyle loadout.

Refresh a loose Academy map and its scene script together. The native
linker assigns spawn functions to the BSP actors and shares translated
programs across repeated callbacks. Generate the scene before exporting
its movies, dialogue and captions. Aggregate media jobs select playable
SP scenes with linked scripts. An explicit scene can also select a
registered development map.

Music needs no map rule. Single-player scene conversion reads worldspawn
`music` and resolves an explicit track or dynamic label. With no track,
it looks up the level in the title's `ext_data/dms.dat`, including
`uses` and `useboss`. Levels without a playable set stay silent.
To regenerate only an implicit level score in a clean writable profile,
run `jkxQ3Convert --title jk3 level-score yavin1b "<retail base directory>"`.
Use the matching title and BSP basename. This exports the declarations
and any missing samples without recompiling geometry or lighting.

For automated exports, pass `+set r_hiddenWindow 1` to the staged client
and use an isolated writable profile. A hidden shell or a window position
alone still allows SDL to show and focus the renderer window.

Keep the map traversal functions responsible for source order and shared
limits. Extract the decision that reads a source actor or emits a gameplay
field before binding it to the [gameplay register](jkx-mission-source-inventory.md#converter-decision-boundaries).
Do not bind whole map readers or writers to individual gameplay outcomes.

Use the console to check syntax and print the dependency digest without
converting or replacing any maps.

```text
jkxQ3Convert check-map-rules jk2/pit jk2/pit2 jk2/kejim_post jk2/kejim_base
jkxQ3Convert check-map-rules jk3/yavin1 jk3/yavin1b jk3/academy1
```

This checks declarations. Selector counts, source attachments and final
geometry require an actual conversion.

## Syntax

```text
version 1
map "jk2/pit2" extends "jk2/pit" {
    rule "remove_light_4" final {
        match entity { name "q3_light_4" }
        require { classname "light" q3_source_entity "4" }
        remove
    }
}
```

The example shows one operation from the complete Pit2 file. A derived
scene consumes the parent's converted map once. Its parent must agree with
the catalog. Use `include "shared/example"` to read
`maprules/shared/example.rules` containing `version 1 fragment { … }`.
The reader rejects repeated dependencies, cycles, unsafe path segments,
unknown operations and duplicate rule names. Limits are 12 nested levels,
64 files, 4 MiB per file, 8 MiB total and 8,192 rules per scene.

An optional `crc32 "89af7370"` inside the source map block records the
reviewed revision. Use the eight hexadecimal digits of the BSP entry in
the winning PK3. The converter checks the uncompressed BSP bytes once per
scene before submap expansion. Loose BSPs use the same check. A different
CRC produces a warning. Selectors and guards must still pass on every
revision. For example, removing a light requires its source index, class,
target and a successfully converted replacement fixture. Derived maps
and fragments cannot specify a CRC. SHA-256 remains in provenance,
installation integrity checks and rule receipts.

Use quoted values, including numbers. The converter interprets fields with
native types. Rules cannot run console commands or game scripts.

### Binding

Use `bind` for source decisions needed before the map exists. The native
consumer resolves each operation when it has its inputs. Keep the ICARUS
translator, asset conversion, lighting calculations and hull maths in C++.

| Operation | Purpose |
| --- | --- |
| scene | Lighting fit and sun shaft material |
| cast | Optional explicit actor overrides after automatic discovery |
| lighting, removeLight | Supplemental fixtures and guarded retained-light edits |

See [Kejim Post](../../content/jkx/maprules/jk2/kejim_post.rules) and
[Academy1](../../content/jkx/maprules/jk3/academy1.rules) for complete examples.
A new kind needs a native validator and a consumer. Match counts and
`require` on source actors check the retail entities before runner emission.
The scene exporter still enforces the supported script and equipment contracts.

Keep script names and individual animation names out of map rules. The
Academy cast and student jobs discover BSP callbacks recursively and
validate cinematic clips against the selected bank. The companion jobs
identify the gameplay NPC separately from its cinematic doubles. The
Outcast armed Jan bundle scans the effective script archives for Jan's
requests and retains inherited clips. No separate booth export is needed.

To inspect dependencies without writing models, use
`jkxQ3Convert --title jk2 script-clips kejim_post "<retail base directory>" jan`
or `jkxQ3Convert --title jk3 script-clips yavin1b "<retail base directory>" NPC_Rosh_Penin`.
Omitting the actor lists the map's literal requests. A star in place of
the map scans the title's scripts for a named actor.

Actor behavior names come from the BSP. The shared
[slot binder](../../src/tools/q3converter/Q3ActorBehaviors.inl) handles both
SP titles. Keep ordinary script assignments out of rule files. Resolve supported Academy roles from NPC class and flags before
adding cast overrides. Kejim discovers ordinary receiver links and
triggered squads from BSP fields and literal IBI references. Use the
original BSP basename when exporting to a different staging stem.

ICARUS callbacks retain their authored receiver, queue mode and task
lifetime. Do not patch translated script text or inject actor orders
through map rules. See [SP callback ownership](jkx-mission-source-inventory.md#sp-callback-ownership).
Special cinematic poses, particular movers, effects and equipment still have
native constraints. See [encounter evidence](jkx-mission-source-inventory.md#authored-encounter-activation).
Do not infer that a validated receiver proves its script ran in game.

Regenerate the map and its script together after a binder change. Generated
function names may differ even when the source program is identical.

### Final map operations

Final rules run in declaration order against Version 3 map text. A rule
applies to a stable selection. Later rules see the result. The default is
`expect 1`. Set an explicit positive count for multiple matches. `optional`
also permits zero matches. A guard mismatch still fails. Use `override`
only for a deliberate second write to the same property.

- `match entity` compares spawnargs. Use `require { target "<absent>" }`
  to reject an existing target. Use `set`, `remove`, a match-only assertion
  or a standalone `create { classname "…" name "…" }`. Worldspawn is protected.
- `match brush` and `match face` accept owner, classname, sourceBrush,
  faces, local bounds, material and plane. A face can also specify a zero-based
  index. Bounds use six coordinates. Plane equations use four coefficients
  and a unit normal. Set an explicit absolute tolerance in each numeric
  selector or guard that needs one. The default is exact.
- Set a material on one face or a whole brush, replace a face plane, or
  remove a face or brush. Changed hulls must retain a finite enclosed volume.
  Preserve authored source guards before changing an indexed face.

## Updating generated data

The rule receipt in `maps/<title>/<stem>.rules.sha256` records file hashes
in traversal order, including parent and fragment dependencies. Installation
compatibility includes the applicable scene digests. The installer verifies
the existing packs and publishes a replacement title map bank transactionally.

A scene may reuse its pre-merge outputs from the previous verified bank when
the source archives, handler versions, recipe and rules agree. Every member
must still exist with the expected digest. A missing or transformed member
requires regeneration. Shared prerequisites and campaign linking still run.
Compilation uses a separate digest over the scene and shared map inputs.
A rule-only change can leave compiled geometry valid.

Loose publication uses a generated SHA-256 receipt or the existing campaign
manifest. A changed or unverified working map is preserved. Compare the
sibling `.regenerated.map` with the working copy before adopting changes.
Normal Pit2 baking continues to use the current editor file. Rule files do
not repair leaks automatically. Keep pointfiles until the underlying defect
is understood and a fresh flood check verifies the correction.

### Sun shaft recovery

A scene binding can name a candidate material with `shaftMaterial`.
The [sun recovery checks](q3-converter-retained-lights.md) still require
matching shaft slopes and grid samples before replacing any surfaces.
Without a candidate, ordinary grid sun recovery remains available.

## Outcast weapon dependencies

The player Bryar export requires the first-person view assets and produces
the world model and primary fire shader alongside the alternate fire sounds.
The Imperial officer exports its own blaster pistol. Exporting an officer
is no longer a prerequisite for converting the player weapon. When refreshing
older loose exports, replace the two definitions and player sound bank together
and retire the generated `sound/default_imperial.sndshd` to avoid duplicate
primary shot declarations.
