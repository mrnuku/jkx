# JKX sourcemap campaign qualification

## Schema 6 qualification

DB10 compared schema 5 [ced1f7a2](https://github.com/mrnuku/jkx-sourcemap/tree/ced1f7a2c0f39caa621674a9a8826173b23078f5)
with schema 6 [cdc5e12b](https://github.com/mrnuku/jkx-sourcemap-db/tree/cdc5e12b520e8837d4a6f43cab8f77b6964d6cd3).
The converter checked full records including review history. With identical
analysis inputs, both stores produced the same live projection, dashboard
and physical versus observed ownership report for 1,383 responsibilities,
3,305 block mappings and 6,597 placements. Twelve high-fanout reverse lookups
matched. All 647 Git evidence revisions resolved on the legacy path and the
new service. The original pin remains available for rollback.

| Comparison at cutover | SHA-256 |
|---|---|
| Ordered live register | `68f8b40e3e33ee80e079890b620fb4a7416a8198c27785ef0c9ac2506bac1f24` |
| Compact dashboard before checkout instructions changed | `50a50ce9665da7551be2f90bf97ab4d0d9cce3665a162d7afe25d147e827b536` |
| Published dashboard after the local switch | `faad86f584c1c2eb5238533e38dd2ee459a4e05de3b50c9b3ead5a9ce4016336` |
| Ownership Markdown encoded as a JSON string | `ce6752a8350c886d463f313475fd58b89f6e607c942a2151a379d7eb0840d766` |

The previous checked-in dashboard predates later register reviews. Both
backends showed 171 pending sharing targets instead of 182. Presentation
accounted for seven and weapons for four. Implementation scores stayed
unchanged. The comparison used the same saved block and candidate analysis
and validated reverse discovery against the JKX sources at `e07935edb`,
the previous dashboard revision. The normal live checks still enforce
current source digests. Fourteen later changes required the
[focused reconciliation](#focused-reconciliation) below.
Historical Outcast compiler compatibility and full incremental analysis
benchmarks remain resolverator work, independent of storage equivalence.

The default workspace passed the link audit and the empty checkpoint
returned zero with a clean submodule. The Python suite passed 115 checks,
with two opt-in live tests skipped. A separate live inline run found 67
unchanged or relocated targets out of 70. Its strict assertion failed.
The same stored descriptors were present before migration. These were the
original findings before the focused review.

| Target | Owner and next check |
|---|---|
| `npc.hazard-throw.sp.inline`, `npc.troop-flank.sp.inline` | NPC team. Compare the additional boolean argument of `StartReaction` from `206c6d803` at both callers. Only the dependency signature changed. |
| `jedi.scepter-contact.sp.inline` | Converter and Jedi teams. Verify the `BossEffect` sound binding through `BindCampaignSound` against the pre-Q6 effect export. The function body and dependencies changed. |

The snapshot has 139 SQL files with a maximum size of 8,403,048 bytes.
The public clone loaded in 138 seconds. Two trial label edits appended
899 and 853 bytes in separate checkpoints, nine lines each, plus manifest
updates. Neither edit was published.

To repeat DB10, keep a separate clean legacy checkout at
`tools/jkx/sourcemap` on the original pin. Use a schema 6 trial checkout
at `cdc5e12b` because subsequent reviews intentionally differ. With the service ready,
the inventory refreshed and the matching local `blocks.json` and
`candidates.json` under `.tmp/sourcemap/`, run
`python tools/jkx/sourcemap_trial.py --compare`. This reads both stores.
It writes the matched report to `.tmp/sourcemap/db10.md` only after all
comparisons pass. This historical report is separate from live `--write`.
For a separate SQL trial set `JKX_SOURCEMAP_TRIAL` to an absolute directory
and `JKX_SOURCEMAP_INSTANCE` to its own service. Only enable
`JKX_SOURCEMAP_EDIT=1` for intentional trial edits. Clear these variables
to resume the pinned checkout.

To roll back, checkpoint and preserve any pending work, stop the service
and select the pre-switch JKX revision `901b4ee70`. Run
`git submodule update --init -- tools/jkx/sourcemap` and verify the pin
with `git submodule status` before using the schema 5 tools. Never replay a
schema 6 journal into a different checkout.

### Manual playtest refresh

Use this procedure only when requested. A playtest handoff already records
the fix, map, variant and check. Leave the database idle between requests.

1. **Scope once.** Record the last reviewed source commit, current tip,
   database pin, live revision and start time. Use one Git log and one
   zero-context diff with rename detection. Include every intervening fix.
   Separate gameplay decisions from supporting diagnostics, tooling and
   renderer evidence. Account for deletions, moved definitions, inline
   bodies, changed guards and shared headers.
2. **Reuse work.** Load the last matching focused result and the live rows
   once. Check mapping IDs and target fingerprints before reuse. Join the
   diff to the reverse index. Reindex changed files only. Save a resumable
   queue under `.tmp/sourcemap/` keyed by the source tip, compile context,
   database revision and input digests. Invalidate only affected entries.
   Keep the last successful group and revision after each write.
3. **Resolve once per distinct request.** Batch by translation unit on the
   warm service. Reuse definition and caller results across mappings and
   reverse anchors. Keep each block, variant and evidence decision independent.
   Use targeted Git history for changed anchors. Group diagnostic-only edits
   after checking their side effects. Put ambiguous or missing bindings in
   a separate queue. Avoid repeatedly walking large converter bodies when
   a specific branch or definition anchor answers the question.
4. **Bound memory before writing.** Validate links, replacements, variant
   sets and review evidence before the first edit. Use the smallest supported
   workspace operation. For whole-row edits start with one responsibility,
   measure serialized size including history, and group up to eight rows
   or 16 MiB per request, whichever comes first. Send an oversized row alone
   only after checking memory headroom. Never accumulate all prior histories
   in one request. Preserve history and the expected revision. After any
   timeout read the server revision and affected rows before retrying.
5. **Finish once.** Verify changed bindings and reverse digests, retain
   unaffected baseline results and regenerate the dashboard once. Checkpoint
   once, inspect the SQL and manifest diff, publish the database and pin
   that commit with the reports. Record the reviewed source tip, elapsed
   time by phase, fresh and reused counts, and unresolved items. A missing
   baseline calls for an explicit scope decision before any comprehensive scan.

Measure scope, resolution, review, write and checkpoint separately. At two
minutes in a phase, report counts and the slowest operation. If progress
stalls, inspect the active request and memory before submitting another.
Resume from the saved queue. Preserve separate campaign and release gates.

### Focused reconciliation

Register `61a1232` updates 14 reverse anchors. The previous metadata is
available at revision 0. Review evidence covers [saber cues](jkx-saber-source-inventory.md#q6-reverse-decision-review),
[Force loops](jkx-force-source-inventory.md#q6-reverse-decision-review),
[Jedi attacks](jkx-jedi-source-inventory.md#q6-reverse-decision-review),
[baton audio](jkx-weapon-source-inventory.md#q6-reverse-decision-review) and
[selector and shock presentation](jkx-presentation-source-inventory.md#q6-reverse-decision-review).
All 14 ranges matched clangd and the Git revisions of their last edits.
Neither actor eligibility nor gameplay scores were changed by this review.

Register `fedca0a` records 16 changed bindings of the three
[troop](jkx-npc-source-inventory.md#db10-inline-reconciliation) and
[boss](jkx-combat-source-inventory.md#db10-inline-reconciliation) functions.
Reviewing the two additional `StartReaction` edges retained all 18
participant sets. The focused run resolved 67 targets in 17 mappings.
The default workspace reloaded revision 2 and a no-op checkpoint wrote zero files.
The live inline fixture passed all 70 targets. Of 120 JKX tests, 119 passed.
The opt-in full-scan rejection test was skipped. The link audit checked
3,305 mappings and the commit audit resolved 646 distinct current revisions.
Multiple reviewed targets now point to the same Q6 changes. Original anchors
remain available through the metadata history.

To repeat the refresh, use `python tools/jkx/sourcemap.py --write --refresh-blocks ID ...`
with the IDs below and the saved full analysis in `.tmp/sourcemap/blocks.json`.
The command refreshes these mappings through clangd. It also checks exact
repeats with the same symbol, USR, kind and fingerprint when the previous
resolution was healthy. Each target keeps its own descriptor and review.
This prevents a moved line from being counted at both its old and new
location. Unselected findings stay pending. Include all mappings affected
by path changes since the last full scan. Other results come from the
saved analysis. The command writes `.tmp/sourcemap/blocks-focused.json`
and leaves the full scan cache intact. Run the normal
`--write` and `--check` without a selection for full qualification.
For a single full resolver pass use `--write-check`. This renders the
compact report again, checks both published files and fails on unresolved
impacts. It rejects focused selections. Standalone `--check` still obtains
an independent live scan.

Use resolverator `e638523` or later for a moved and edited definition with
nested mappings. Its current indexed line joins the candidate search.
The resolver still requires identity evidence. Whole-function and branch
queries can include thousands of symbol requests in a single batch.

```text
npc.hazard-throw.sp.inline npc.boba-knockdown.sp.n16sp
npc.troop-flank.sp.inline npc.troop-flank.sp.n11b
npc.troop-engage.sp.candidate npc.troop-engage.sp.n11b
npc.troop-kneel.sp.candidate npc.troop-kneel.sp.n11b
npc.troop-smack.sp.candidate npc.troop-smack.sp.n11b
npc.troop-spacing.sp.candidate npc.troop-spacing.sp.n11b
npc.troop-target.sp.candidate npc.troop-target.sp.n11b
jedi.scepter-contact.sp.inline jedi.scepter-slam.sp.candidate npc.galak-dying.sp.n17b
```

Group related changes into batches that share fixtures. A campaign can span
several batches that use the same maps or multiplayer sessions. Agree on the
boundaries and affected variants before assigning work. Keep scheduling in
the [roadmap](roadmap/jkx.md).

### L5 placement checks

The [Howler controller](jkx-npc-source-inventory.md#l5-howler-ownership)
selects one campaign policy. The [player dispatcher](jkx-mission-source-inventory.md#l5-script-playback)
retains the actor and mode guards around campaign orders and Academy arena
playback. Explicit saber and multiplayer player declarations expose the
existing weapon type, paired pose, spectator, playback and event calls to
the inline resolver. Neither the function bodies nor the runtime guards changed.

The [brush owner](jkx-world-source-inventory.md#l5-brush-dispatch) keeps
native client fragments and event transport in one compilation unit.
The [lifetime review](jkx-presentation-source-inventory.md#l5-fragment-lifetime)
separates construction and presentation. BrushChunk imports arena gravity
for MP flight. The remaining narrower imports belong to the Howler, NPC
and player dispatchers. Five disjoint and two narrower edges retired.
Thirteen narrower imports entered review, leaving 602 pairs across 1,441
files and 2,940 imports.

Schema 6 revision 12 (`7b853b9`) rebinds 109 targets across 49 mappings
in 32 responsibilities. Repeat the L4 selection plus the moved Howler,
brush, player dispatch and script playback mappings. Ten reverse anchors
retained their body digests. The 18 player dependency reviews and three
fragment participation corrections retain the previous sharing evidence.
All 1,383 current responsibilities were checked for old symbol addresses.

Meson compiled the relocated translation units and linked the Release
module. All 17 fresh header and translation unit diagnostics returned zero
errors. The native combat policy fixture and 35 ownership, sharing and
storage tests passed. L7 still needs live Howler fallback, paired locks,
arena playback and breakable effects checks. Placement earns no gameplay
credit.

#### L5 dependency review

Schema 6 revision 13 (`2d7cabf`) adds the review of 28 responsibilities.
Repeat the focused check with the 49 relocation mappings plus all affected
actor field, property event, throw and playback rate mappings. All 3,305
mapping links and 1,383 responsibility links validated. A fresh check of
Entity.cpp brought the diagnostics sample to 18 files with zero errors.

The combined check exposed missing NPC declarations in three fragments.
The parent files already included NPC.h. Explicit includes restored the
inline resolver's view of the same calls. All 58 affected endpoints in
40 mappings retain their body fingerprints, guards and participant sets.

- Campaign push and pull (`4faa6e11b`) check saber permission and the
  NPC receiver. ForceThrowable now parses the CanThrowActorSP call with
  its rank argument. This changed the AST structure digest. Velocity
  application and fake-push resistance still follow target acceptance.
- Actor properties (`1dfd70673`, `7310df4b6`) read NPC gait, aim and
  avoidance and dispatch through the receiver. Academy arena saber
  orders retain their MP guard. Relocation resets the player pose or NPC
  route and the angle setter uses the actor path. The model frame event
  schedules its own successor (`d93458822`).
- GetTimeScaleMod resolves CampaignAnimationRate (`4446b0530`). MP
  and cinematics exit before compensation. Outcast retains its boss
  exception and Academy excludes long leaps.

#### L5 repeated targets

Revision 14 (`349cc7b`) passed the focused refresh of 155 mappings and
552 repeated targets. The dashboard reports 124 unresolved targets,
down from 127. The full L7 scan must recheck the remainder.

The 155-mapping refresh also reached five older bindings outside the
relocated code. The placement changes did not edit these functions.

- Player Think routes ReviewCameraMP to IntermissionInputMP (`62124372b`).
  Campaign seat commands still reach vehicleController.SetInput. Preserve
  the two SP participants for the emplacement decision.
- Academy MP Siege radar computes asteroid size and clamps range after
  the visibility check (`d7e02fbd5`). Both the view and radar reviews
  keep the JK3MP gate.
- Native ExportMaterial takes the compiled surface material when the
  plan has no value and WriteMaterialDeclaration emits the generated
  profile (`bb52635ca`). Hoth sky cube handling and reflection alpha
  (`c76c6a070`) also changed both function fingerprints. Neither change
  couples entityModeFrames to entityShaderClock. Explicit frame selection
  still uses parm7 and the timed sequence independently checks parm8.
  Keep the existing campaign model playback assessment.

### L4 placement checks

The [movement identity](jkx-player-source-inventory.md#l4-arena-jump-identity),
[Force timing and impulses](jkx-force-source-inventory.md#l4-arena-force-ownership),
[saber guard](jkx-saber-source-inventory.md#l4-arena-facing),
[campaign ammunition](jkx-weapon-source-inventory.md#l4-campaign-ammunition) and
[pickup gates](jkx-world-source-inventory.md#l4-campaign-pickup-eligibility)
retain their caller-specific rules. The two narrower imports are the campaign
pickup planner at the arsenal entity and NPC inventory dispatch. Five disjoint
imports and seven narrower imports retired. The audit covers 1,436 files,
2,925 imports and 596 reviewed pairs.

Schema 6 revision 9 (`43f1a11`) updates 11 responsibilities, nine moved
bindings and six reverse anchors. Repeat the L3 refresh plus the mappings
for CanGiveItemSP, CanTakeHoldableNPCSP, TargetGiveNPCSP, InReboundMP,
PlanArsenalPickup, AmmoAfterPickupSP and AmmoPickupDeltaSP and the
inventory calls below. The native inventory lists 2,734 files without issues.
The combined refresh covered 74 mappings and 275 repeated targets. The
campaign planner adds one aligned file. JumpMove.h adds one candidate
because InReboundMP is its only mapped decision and belongs to Academy.
Both arenas consume the enum and height table, so keep the shared header
and preserve the narrower predicate review. The 127 unresolved targets
remain outside this focused check.

Direct declarations in Inventory.inl expose existing calls at ten endpoints.
FindSecurityKey and SecurityKeyGive use five named slots and the first free
entry. AddBatteries caps the transfer. SelectHoldableSP follows inventory
order. InventoryCountSP distinguishes supply keys and named keys.
PickupHolocronSP checks loose items before learning and PickupActorSP
delegates health, walker and class checks. All seven body fingerprints and
guards match. Retain the narrow Outcast key mapping alongside the shared
campaign review (`873b85e16`, `c0adaf10e`, `ec83a2c11`).

All 19 extracted definitions match the previous source ignoring whitespace.
Fresh LLVM 23.1.7 diagnostics returned zero errors for six translation units
and eight headers. The Academy Jedi power fragment resolves ThrowSpeed
and ElectrifyTime through block dependencies. The Release game module,
combat policy and BSP fixtures built. Both fixtures and 35 ownership,
sharing and storage checks passed. At L7 check campaign grant and denial,
arena jump replay, lightning renewal, block facing and knockdown in both
titles. No live verification credited here.

### L3 placement checks

Schema 6 revision 7 (`2b609ca`) updates 23 HUD bindings across 19 mappings in ten
responsibilities. Resolverator `522051a` supports editing existing dictionary
values for the selector timing consolidation entry. Four reverse anchors
retained their body digests. All 68 endpoints resolved (37 relocated and
31 unchanged) with no sharing invalidations. Repeat the L2 selection plus
all mappings referencing `jk2/hud/ClassicHudJK2.cpp`.

The combined refresh covered 60 mappings and 163 repeated targets. The
relocated file has 13 Outcast cross-mode reviews, nine campaign reviews
and one inactive target. It remains mixed. The focused range count rose
from 6,469 to 6,470 with 12,087 reviews and 127 unresolved targets.
Recompute all ranges at L7 before drawing conclusions about sharing.

The Release module linked and the combat policy fixture passed. Fresh
diagnostics found no errors in either HUD translation unit or the footstep
header. Parsing Strip.inl alone lacks the parent class declaration. The
included fragment resolved as DrawStripJK2SP in the parent context. Five
former narrower imports now overlap SP or MP and the campaign strip adds
one narrower import. The 35 ownership, sharing and storage tests passed.
At L7 compare Outcast SP pickup order and MP followed-player meters and
selector timing, then verify Academy dispatch and both titles' step sounds.

### L2 placement checks

Schema 6 revision 4 (`79023de`) moves 46 bindings in 24 mappings and four
reverse anchors. Include the 17 earlier mappings and every block referencing
`jk3/weapon/SaberEquipment.h` or `jk3/vehicle/Fighter.h` when repeating the
focused check against the pre-migration cache. All 107 endpoints of the 24
L2 mappings resolved. The combined refresh checked 117 additional repeated
targets. Matching repeated ranges removes five duplicate locations from
the L0 count. The 12,087 reviews and 127 unresolved targets are unchanged.
Aligned files rose from 535 to 537. The remaining 116 candidates still
require independent review.

The nine changed C++ translation units returned zero errors in fresh
LLVM 23.1.7 diagnostics. The Release game module and native combat policy
fixture built and the fixture passed. The include audit adds nine narrower
and five overlapping imports, covering the existing AI, camera, movement,
weapon, mount and snapshot consumers. There are no new disjoint edges.
The [saber](jkx-saber-source-inventory.md#l2-academy-ownership) and
[vehicle](jkx-vehicle-source-inventory.md#l2-academy-ownership) reviews
record the runtime boundaries and L7 checks. No new gameplay verification.

### Placement baseline

L0 used JKX `8bef00b4c`, schema 6 `fedca0a` revision 2 and the refreshed
17,643-definition inventory. The [dashboard](jkx-sourcemap.md#physical-ownership)
checks each matrix column by name against the sharing totals, including
inactive and pending reviews. The placement and sharing tables order JK3
differently. Neither table awards gameplay credit.

Of 12,087 reviews, 11,960 resolve to 6,474 ranges. There are 2,815 ranges
with multiple reviews, representing 5,486 extra references. Among resolved
ranges, 428 have mixed participation and 266 have one irregular set.
The 127 unresolved targets are separate from the 171 pending sharing reviews.
The migration excludes 3,022 external targets. Of 1,061 mapped JKX files,
118 are uniform placement candidates.

The full resolver pass started against the pre-merge inventory and was stopped
when the SDK anchor check detected drift. The refreshed dashboard uses the
[17-mapping focused check](#focused-reconciliation) and prior evidence elsewhere.
The tag changed no files under `src/game/jkx/`. SDK ranges outside the focused
set need a fresh check before relying on them. Each extraction owner must
resolve its endpoints, record diagnostics and trace the actual consumers
before a move. L7 owns the final full comparison.

## Compare physical and observed ownership

Install clangd-resolverator at `f100616` or later into the inventory Python
environment, for example with `python -m pip install -e <resolver-checkout>`.
The `clangd_rslvr.sourcemap` package owns register storage, block lookup,
reverse indexing, invalidation, sharing groups and placement reports.
JKX supplies its historical partitions, retail bindings, four variants,
scoring and campaign policy. Offline commands import the same package
without requiring a running service. Game builds are unaffected.

Live checks use the named `jkx` service by default. To distribute queries,
set `JKX_SOURCEMAP_WORKERS` to space-separated names of additional services
already started for this workspace with LLVM 23.1.7 and the same
`builddir/compile_commands.json`. Check available memory before adding a
service. Each has its own clangd process and index state. The tool starts
none automatically. Unset the variable to restore serial lookup.

For [L0–L7](roadmap/jkx.md#ownership-migration), use the matching register,
current gameplay inventory, its Tree-sitter environment and the warm `jkx`
resolver. Run from the repository root.

```text
python tools/jkx/sourcemap.py --ownership
```

The command resolves live blocks and applies the same sharing invalidation as
the dashboard. It writes local `.tmp/sourcemap/ownership.md` and
`.tmp/sourcemap/ownership.json`. The usual dashboard `--write` also emits
the report from the same resolver pass. Compare the matrix column totals by name
with the [dashboard](jkx-sourcemap.md#implementation-sharing) at the same
revision. Each mapping target counts once. The file queue groups exact
resolved ranges, so duplicated targets need only one location inspection.
Use the JSON block ID and one-based target number to recover each review.

Physical scope is the first scope directory below `src/game/jkx/`, with
legacy unprefixed subsystems counted as common. External paths include SDK
and converter targets. They contribute to totals only. A candidate has one
reviewed active participant set with a different conventional folder.
Aligned files already match. Inactive decisions have no destination.
Mixed files or ranges have multiple active sets. Irregular ones have a
single set outside the nine scopes. Pending or unresolved targets make
the file incomplete, even if other ranges suggest a move. Unresolved
targets retain their registered path and count separately from resolved
ranges. Resolver unavailability fails the command.

Review unmapped code, guards, dispatcher responsibilities and include
dependencies before extracting a policy. Keep the report local. Running
it changes neither register evidence nor gameplay scores.

For quick exploration between live scans, run
`python tools/jkx/sourcemap.py --ownership-snapshot`. This reads the last
local `sharing.json` and writes separate `ownership-snapshot.md` and
`ownership-snapshot.json` files with the input digest. It does not inspect
the current checkout. Use the live report for migration decisions.

### Direct include dependencies

Run `python tools/jkx/ownership_includes.py --check` at each L-stage boundary.
Without flags it prints JSON with repository-relative files, source lines,
directives, resolved providers, scope relations and strongly connected
components. It scans all conditional branches. It does not infer executed
paths from includes or trace cycles through external SDK headers.

The nine scopes follow these dependency rules.

| Consumer | Compatible providers |
|---|---|
| common (including unprefixed subsystems) | common |
| sp or mp | own mode and common |
| jk2 or jk3 | own title and common |
| jk2sp, jk2mp, jk3sp or jk3mp | own variant, own mode, own title and common |

Use `--list-review` to compare exact source/provider pairs against
`tools/jkx/ownership_imports.txt`. A dispatcher may need a narrower provider.
Partial overlap (for example SP and JK3) and disjoint participants require
explicit review too. Trace callers, guards and the definitions in Git and
clangd before recording a new pair. Document why the runtime owner needs it.
Remove retired pairs in the same commit. The check rejects changed pairs,
unresolved local includes and file cycles.

At L1, 1,430 files had 2,916 JKX include directives, of which 1,281 crossed
scopes. Of all directives, 2,325 were compatible, 564 narrower and 27 disjoint.
All resolved. No file cycle appeared. The seven populated scopes form one
strongly connected component because different files import in opposite
directions. The two cross-mode title folders were empty.

| Boundary reviewed at `8bef00b4c` | Evidence and follow-up |
|---|---|
| MP player → both Force regeneration headers | `451de65e2` and `93cd67ad2` select the respective regeneration rules at the player. Preserve this dispatcher. |
| Academy Howler → Outcast Howler | `c4116d703` keeps a fallback in the mixed state owner. Preserve the title guard when reviewing the sibling include in L5. |
| Academy MP wall movement → Outcast MP movement | `c3337431b` uses `jumpMove_t`. The type is shared. Check the movement owner before moving a rule in L4. |
| Academy MP throw → SP Force throw | `60f881dea` reuses `ThrowSpeedSP` and `ThrowHoldSP`. L4 must isolate shared calculations while keeping gravity and knockdown rules at their caller. |
| MP saber defense → Outcast MP throw | `ee8a8fe35` selects Academy thresholds inside `SaberBlockFacing`. Review placement in L4 with the MP player and NPC consumers. |
| SP script animation → Academy MP animation | `fe7618950` hosts server-side arena playback in the campaign header. Trace actor and script ownership in L5 before splitting the two policies. |

## XC11 qualification

### Include review

The L6 baseline lacked 30 direct imports (26 narrower, three disjoint, one overlapping). Review of the consumers and provider definitions found the following boundaries. These pairs identify paths to recheck if either endpoint moves. They do not confer gameplay credit.

- Twelve controls imports compose campaign storage with arena rules, proposals, About and voting. The shared controls snapshot captures multiplayer state. Pause filters popup actions by mode before dispatch.
- Nine Academy creation imports combine the two Force menus, setup layout, input and preview, shared creation data and hilt labels. XL1 d47f9dfee added the arena draft. c7c8a55e5 reused it for Jaden. Campaign entry checks JK3SP and character eligibility. Only the campaign branch commits a player model and advances to saber creation. Arena confirmation writes userinfo. The two Force menu imports of campaign Character are disjoint by folder, while Academy saber art overlaps. The draft, preview and hilt data merit joint JK3 ownership review.
- Two HUD imports from 5af20502f expose shared helpers under narrow paths. The Academy turret reuses the pickup time scale without invoking pickup logic. Both arenas create the portable shield that Classic targeting tests. Check the scale in common HUD and the shield in shared MP before moving either.
- Six specialized dispatches include two Academy campaign held-power requests (591ed9656), rocket trooper spotlight (e0f11c13f), client asteroid events (16595d307), arena hyperspace (f1da85812) and the campaign saber preview (d396814cb). Recheck actor variant, class and mode gates alongside the selected helper.
- The other disjoint edge is the script affect handler from 7a0bb8647. It tests the spawner type for the actor use function. Only an Academy arena server creates that actor. Campaign scripts share the receiver without acquiring arena spawn behavior.

### Grouped checks

Qualification is in progress. These checks cover current builds only. Save and network revisions may change without migration during XC. Use matching clients and servers, and create saves with the build under test.

- [Academy vehicle transfer](jkx-vehicle-source-inventory.md#xc11-restored-swoop-transfer) passed on the staged Vulkan course. A save taken during left boarding resumed the paired throw and yielded one terminal pilot pose.
- [Delayed arena peers](jkx-systems-source-inventory.md#xc11-late-arena-settings) passed on FFA Raven and FFA2 with the same module. The Academy arena script fixture also produced BOUND, REUSED, DELAYED, USE and CHILD in order via the server runner. This checks callback execution independently of remote playback.
- On the same build, the Pit X-wing probe retained one attachment across five samples, accelerated from 120 to 800, banked and spent one shot (999 to 998) before exiting once. On Yavin1b, the scripted feint and cancellation produced zero horizontal displacement. Push and Pull moved the player by +22.386 and −46.933 units along X with distinct caster attribution.

### Full register gate

The complete resolver pass started on revision 621 before the restored gait fix. Of 13,871 targets, 6,012 were unchanged, 7,599 relocated, 241 modified, 14 extracted and five missing. Of the 260 direct exceptions, 220 changed dependency lists alone. Review the direct edges before evaluating propagated findings. These counts describe mapping drift, not gameplay regressions. The run also held the old IK inventory at line 567. The refreshed inventory resolves the function at line 629. The focused revision 631 report includes the gait changes but cannot certify the full register. Recheck the affected mappings and repeat the final gate on a stable tree.

### XC11 binding review

The revision 621 scan above was retained as the comparison input. A fresh inventory found 2,827 files and zero issues. The warm LLVM 23.1.7 service revisited all 488 targets in the changed gameplay files and 22 in SiegeMenu.inl. Resolving the missing Siege types also exposed previously invisible dependencies. The resulting review covered 274 direct entries across 214 blocks, including 233 dependency-only changes. We checked 339 sharing endpoints including direct callees. Prior descriptors, prior sharing decisions and direct impacts remain in the register. Per-block counts describe the 308,132 propagated caller paths in the pre-review graph. They are neither distinct defects nor additional implementation credit.

- **Conversion.** In e0f11c13f the SP sound branch recognizes both null samples outside task bodies. The earlier Academy inserted-goal fallback still precedes named wait lookup. The new wait-facing parameter in a9360ca98 does not change the throw predicate. The scepter event in be01319ce reads the scene and role for its upper animation and equipment. In 8cbedc03b the arena callback loop selects pain through the painscript slot and actor_pain_function. In 7a0bb8647 linked behavior programs can activate Academy arena scripts alongside runners. The first world entity still owns fog and radar settings. The Outcast Bryar world mesh and primary sound now export independently of the Imperial profile (50c625a9d). Existing skeletal callers keep separateSlots false, joint lookups keep surfaceBolt false and typed waits start at operand zero.
- **Actors and scripts.** Player-first acquisition remains opt-in (d396814cb). Ordinary patrol, follower, Jedi and Howler searches keep their prior preference. Academy safe removal and jetpack predicates cannot consume undying or fall flags (383491925). Scripted animations assign only accepted channels. The Academy replacement check precedes task ownership. Campaign weapon grants recognize seats before ordinary inventory. Freeze resolves the live same-instance target before its alias. Prop ROFF starts without pushing. Arena cycle offsets reset per channel and use matching read and write gates (7b9bf8ea7).
- **Arena and shared services.** Ordinary bursts retain emplaced=false, patrol and grenadier danger checks retain callForCover=false and ship attribution retains crew=false. Academy Mark death and pod damage still test the pose deadline and damaged surface. Fighter timing uses the drop decision from 9364b1e53. The packed vote retains capture=false. The shared damage, door, melee, prediction and saber queries still use their original actor or variant guards. The optional longest-blade output leaves existing no-argument light alerts intact.
- **Presentation.** Raven model particles initialize their trail from the presentation clock, and scheduled births stay queued until due (4bf5ed77c). Vehicle impact range culling remains SP-only. The ordinary disintegration draw passes the burn origin separately from glow. Movie decoding, custom model previews and settings recovery still run through their owners despite missing standalone dependency edges. PauseHit is defined in Pause.inl and declared in Setup.inl. Join input and painting stay paired (13c9c7b58). See [Siege and list ownership](jkx-presentation-source-inventory.md#xc11-siege-and-list-ownership).

Standalone inline fragments can report incomplete types or omit calls from the enclosing translation unit. Review the actual definitions for the runner wedge, ship debris, player heads, predicted saber trace and retained UI. A changed resolver identity alone proves neither a changed signature nor deleted behavior. This review preserves the variant decisions separately from those observations. Final full validation and live qualification remain required.

### XC11 stopping point

The campaign stopped at the user's request. Sixteen grouped deterministic and static checks passed before the final diagnostic change. The final Release build matched the staged DLL hash `b41344953b4e2b26a3b698fd4bd73eba004be9486b29813d91cebf2bdc6f48d8`. The two muted 720p Vulkan clients on the Academy Pit overlay reproduced [a negative boot gap](jkx-npc-source-inventory.md#xc11-replica-contact-diagnostics). The lock check timed out before authority entered a lock. No further live runs were requested.

The repeat full scan was cancelled. The final incremental review refreshed five AI network targets, including the diagnostic edge, against the previously reconciled register. It used the earlier complete scan plus focused updates. The combined register has 13,878 resolved targets. A second independent full pass did not finish. Additional conditional world, hardware, scene and retained menu checks remain unverified. No release sign-off.

### XC11 grouped gameplay probes

Release 928b7a3cc used the staged game module matching the linked SHA-256 `b719ed68aeed7cd08f6d640ae0b519de52c380006f059b495a85b31694895ad3`. All gameplay sessions used isolated profiles, muted 720p Vulkan and the existing JKX stage. Observations apply to this revision.

- Both campaigns exercised [scripted equipment](jkx-mission-source-inventory.md#xc11-scripted-equipment-and-seats) and [runner playback](jkx-world-source-inventory.md#xc11-effect-runner-playback). The fixture used a converted Kejim gun in Pit and an Academy hilt pair on Yavin1b. Environmental playback ran on Kejim Post and Yavin1b.
- Both multiplayer titles exercised [predicted jumps and snapshot events](jkx-presentation-source-inventory.md#xc11-arena-jump-voices) under network impairment. Academy also exercised [remote clip choice after late entry](jkx-npc-source-inventory.md#xc11-arena-gait-after-late-entry) with two clients.

### XC11 arena presentation

The [Siege header build](jkx-presentation-source-inventory.md#xc11-siege-and-list-ownership) passed `tools/tests/jkx_match_presentation.py --title both --x 3840 --unbaked --player-setup --force-presets` with a dedicated server and three isolated, muted Vulkan clients at 1280×720. The linked and staged game module hashes matched. Local evidence is under `.tmp/h26mp/h26_{jk2,jk3}_1798470584974026500`.

FFA Raven and FFA2 each matched 17 HUD samples. Both boards showed three players and highlighted the local row. Closing the board restored the HUD. Slot 2 viewed itself, followed slot 0 as spectator, returned to itself and rejoined as slot 2. Both titles exercised HUD scale, Stock and Classic, four Force draft states and name field focus. The captures show high loopback ping readings (217 and 254). These runs establish presentation and ownership, not latency, lighting, Siege play or full visual parity.

### Earlier grouped evidence

- The Release build at gameplay revision b78f44398 matched the staged game DLL (`cd150eb197977b75a93c2dcd8bee44668c7cab55877bb5ad98edcbae271b5bc1`). Native combat, saber sweep, RBSP, Raven text, BSE particle math and ordering, UI scene, blocker, finding and XL fixtures passed. Rechecked ownership and SDL binding checks after fixture corrections. The retained UI gate reported 2,488 checks and SDL coalescing rejected all nine mutants. This gives no controller hardware credit.
- Vulkan with isolated profiles exercised [campaign settings](jkx-systems-source-inventory.md#xc11-campaign-settings) across Kejim Post, Yavin1b, Pit, save/load and restart. Pit and Yavin1b delivered the bound, reused, delayed, use and child callbacks around reload. Three samples per player run showed 250 units/s for single, dual and staff with their corresponding leg clips. Outcast walk measured 126 and the tested Outcast and Academy attacks measured 212.
- At 9001f0be2 the staged game DLL matched `builddir/content/jkx/game_x64.dll` (`0edbd2f9b05a56dba7a8b56142f2cd9a1e540acbf8bbac60a571c864f3b65f12`). Native combat policy passed with the additional crouch cases. The conditional corridor fixture compiled both base maps with six brushes, and medium, hard and team variants with seven. Collision and AAS cluster assertions passed.
- The [Kejim contact probe](jkx-npc-source-inventory.md#xc11-scripted-crouch) initially failed boot clearance. After sole projection, all four cases passed on the matching staged and linked DLL `46a411e7383b373913e4aded390fa48c9c146d6050bdd60cda48f9b9f240fe45`. The stronger per-frame assertion passed on replay. A subsequent [restored gait run](jkx-npc-source-inventory.md#xc11-gait-transitions-after-restore) covered approach, stance changes, stop and idle on both campaigns’ rigs. Each case removed the actor and reloaded before starting movement. Mid-stride reload remains separate. Grouped multiplayer, hardware input, remaining scene checks and final full register validation are outstanding. No release sign-off.

## XC10 dependency and ownership audit

From XC0 through b78f44398 the four-way review rechecked 175 held outcomes against their callers, data and recorded checks. The review retained 58 blockers and 117 inactive paths. Revision 621 has zero pending reviews, open findings or unassigned actionable outcomes. Warm clangd refreshed eight affected mappings. Reconciliation reused the XC9 baseline elsewhere and resolved all 13,871 targets across 3,346 mappings.

| Variant | Blocked | Inactive |
|---|---:|---:|
| JK2SP | 5 | 27 |
| JK2MP | 7 | 18 |
| JK3SP | 16 | 36 |
| JK3MP | 30 | 36 |

The review covered 48 presentation outcomes, 64 other arena outcomes and 63 other campaign outcomes. For example, the SP adhesive weapon callers already select ET_GENERAL before sticking. The mover teleport calls remain disabled. Academy weather and turret paths still lack the referenced haze image and turret rig. Compiled submaps do not activate random terrain generation.

[Academy cinematic fire](jkx-npc-source-inventory.md#xc10-cinematic-fire) was partially actionable. The original lower event bank exists. Its importer and campaign receiver now deliver a visual cue independently of NPC attack logic. A live test still needs the scene cast, armed attachment and script. The dispatch changes do not activate attack hold or flee voice. No held outcome gained implementation credit.

### Placement review

Run `python tools/jkx/sourcemap.py --discover-xl`. In `.tmp/sourcemap/xl.json` each file conflict identifies the responsibility owner, block, target number, actual participants and narrowest containing scope. Scope is a potential host for that decision. Preserve narrower guards, especially when three variants need a common host. Count by decision owner here. The XL file summary groups by dominant area instead.

| Decision owner | Targets | Check before moving |
|---|---:|---|
| Mission | 211 | Replay SP actor, property and variable events with Academy arena script callers |
| Bots | 96 | Check both arena command paths through route and combat decisions |
| Presentation | 70 | Compare arena drawing, campaign preview, font and effect gates |
| World | 59 | Check doors, activation, scripted occupancy and effect dispatch by mode |
| Modes | 22 | Retain team, duel and disconnect guards |
| Weapon | 19 | Check shield, seeker, pickup and concussion users |
| NPC | 18 | Trace waypoint, combat point, seeker and walker consumers |
| Player | 6 | Check Force jump and flip pose dispatch |
| Saber | 4 | Check equipped hilt and arena contact dispatch |
| Force | 2 | Check bot jump charging and movement reserve |
| Systems | 2 | Recheck object trajectory sampling across modes |

These 509 references span 47 files. Ten files changed during the campaign, including the SP script handlers, Academy equipment and ragdoll helpers, arena effect dispatch, player drawing and text. Their shared callers still require independent runtime gates. Neither physical placement nor a proposed move changes an outcome.

### Qualification boundary

Release build and staging passed. The linked and staged JKX game DLL matched SHA-256 `cd150eb197977b75a93c2dcd8bee44668c7cab55877bb5ad98edcbae271b5bc1`. Combat policy, native RBSP and Raven text fixtures passed, including effect selection, offset conversion and synchronized channel holds. Seven XL planning tests passed. XC11 owns full validation and live Vulkan regressions.

## XC9 menu execution

[Actions, owner draw, script state, cues and transitions](jkx-presentation-source-inventory.md#xc9-menu-execution) cover 24 findings in 20 variant outcomes. Source review includes existing Join dispatch, saber motion, Outcast footer timing, rank-return sound and datapad timing. Those checks did not require a replacement implementation.

- LLVM Release build and staging passed. The linked and staged module SHA-256 matched (`eb92dc26e98124ea756a3c723fcfcf2a7e7fce96cd4bab859dda23bc3ebe8af3`). Fresh resolver diagnostics covered the session, menu, SDL platform, converter and native fixtures. The directly queried SDL include remained provisional and was excluded from accepted block fingerprints.
- The retained gate passed 2,488 session checks plus the server cards, prompt and loading checks. The native scene test passed 188 checks on nine JKX documents, including secondary browser events. The combat policy and Raven text fixtures passed. The generator checked 32 documents. Staged Classic controls, popup rows, bindings and language tables passed.
- Native Outcast arena-text conversion used the isolated demp2-release profile. Only the new score declaration differed. The staged check resolved its looping music-class binding to the existing converted Cairn Bay WAV.
- XC11 must verify actual audio on title changes and loading, physical joystick and mapped controller input including focus loss, rank selection, browser activation, Join and Power Duel commands, localized bot text placement and interrupted saber transitions. The session checks drive mocked audio and commands. No new map-play evidence is claimed.

## XC8 retained menu inventory

[Menu inventory and interaction decisions](jkx-presentation-source-inventory.md#xc8-retained-menu-inventory) cover 33 remaining findings across 28 partial and two missing outcomes. XC2 had already supplied the Academy hacking interval. Five dependency reviews were rechecked after edits to menu, crosshair and import paths. No save or snapshot change was needed.

LLVM Release staging passed. The linked and staged JKX module SHA-256 matched (`ca170123ead4a5180ee3700b43ea471bfe37f74b708faf53f6a2a3e09a6373d5`). Warm diagnostics reported no errors in ten affected translation units. The combat policy and Raven text fixtures passed. Nine retained documents passed 184 scene checks. The session gate passed 2,450 checks plus the server card, prompt and loading fixtures. The document generator checked 32 outputs. Isolated native exports refreshed eleven changed files under the existing runtime. The staged controls check covered 72 arena popup rows and 228 bindings.

XC11 still needs in-game checks for the load list and preview, highlights, Escape and Back, Join mode changes, watched hacking timing and Siege objective art after reopening or switching teams. Keep the 16 unassigned retail paths and three source brace warnings visible in the XC9 audit. No map playback was scored here.

## XC7 conditional worlds and operators

[World selection and effects](jkx-world-source-inventory.md#xc7-conditional-worlds-and-operators), [arena gun control](jkx-npc-source-inventory.md#xc7-conditional-worlds-and-operators) and [vehicle scope](jkx-vehicle-source-inventory.md#xc7-conditional-worlds-and-operators) cover twelve findings in eleven variant outcomes. The unarmed AT-ST and absent campaign droid producer were source scope decisions.

Release staging and the combat policy, RBSP and Raven text fixtures passed. Linked and staged JKX module SHA-256 matched (`17159c6abcbe1f0c88dc59dc247011cb0e0efecfd1e2ea3679d98178f1085cda`). Focused Vulkan runs used the isolated charge-light profile.

- `jkx_submaps.py` converted two synthetic Academy corridors. Easy and FFA yielded six brushes, no child runner and one usable cluster. Medium, hard and Team DM yielded seven brushes, the scoped runner, distinct collision and two usable clusters. Native dmap produced each sibling's proc, cm and aas32. No campaign map rebuild.
- `jkx_storm_media.py` with both retail bases, first SP then `--arena`, checked graph output including listed and unlisted sprites, nested choices, missing children and cycles. This checks generated media, not audiovisual playback.
- `jkx_xwing.py` loaded fresh Pit, resolved the same craft throughout, sampled a 24.45 degree bank and a 999 to 998 ammo debit with a shot deadline. Speed rose from 70 to 270, then 440, and settled at 800 for two samples before successful exit.

At XC11 check skill and match changes, server and late-join wall sweeps, routing and child alias activation. Recheck repeated runner pulses and audio origin. Exercise scripted gun use, forced fire, saber-pair suppression, pain, dismount, remote barrel and trigger lock changes. Check idle and pursuit on the unarmed walker. Restore during a pilot throw and verify both occupants leave before blast damage.

## XC6 script and death handoffs

[Script registration and actor orders](jkx-mission-source-inventory.md#xc6-script-and-death-handoffs) and [death handoffs](jkx-presentation-source-inventory.md#xc6-script-and-death-handoffs) require matching engine and game module builds (API 74). Academy MP peers must also agree on the two added corpse identity longs. No migration. Keep the same mounted IBI dependencies for restore.

The Release combat policy, Raven text and RBSP fixtures passed. Linked and staged JKX game DLL SHA-256 matched (`ec7981b8f5b4b77110ec667098a3d1c04734e73ec88692445c744353edcf8c52`). Run `python tools/tests/jkx_late_behavior.py <q4-root> <variant>` separately for jk2sp, jk3sp and jk3mp. Muted Vulkan sessions on Pit and Yavin1b restored dynamically linked scripts after save/load. The Academy listen server used the contact arena. Each rejected the missing program, reused the normalized binding and fired the NPC delay, use callback and RUN child once in order. JK2MP has no comparable script path.

At XC11 check locked legs during turns, mounted ammunition and saber replacements on both actor types. Compare clear, contacting and later unsupported bodies, interruption and held poses in Academy SP. Test corpse and player arrival in either order across respawn and reconnect, and hidden rider weapons on remote Academy clients. Check both campaigns' empty, piloted and autonomous walkers with death targets that change occupancy. Restore the missing Academy droid explosion graph through native conversion before checking its visible bursts.

## XC5 gait and events

[Grounding and missing samples](jkx-npc-source-inventory.md#xc5-gait-and-events) and [crossed cues and accepted launches](jkx-presentation-source-inventory.md#xc5-gait-and-events) cover 13 findings. Ten outcomes have source implementations. The Academy SP animation-event outcome remains blocked on the t1_sour Chewie cast and fire receiver. No live verification credit.

Release staging and the combat policy, Raven text and RBSP fixtures passed. The staged and linked JKX game DLL SHA-256 matched (`69de18cff9e54799b25cab925c30c35ffa95feae44d052881f65544f53769b3e`). Both MP titles require matching builds for the two takeoff records (four longs before delta compression). Academy NPCs also transmit one signed offset per cycling torso or leg channel. No migration or save change.

XC11 should run `jkx_npc_stride.py --contacts` on Kejim, comparing the Luke rigs and staff crouch on the same lane. Check both boot gaps and 64 ms contact travel. Use the Jedi overlay in `jkx_npc_replication.py` to compare JKX_NPC_CONTACT server and replica phase with floor support after late entry. Check direct crouched commands separately. Test denied and delayed jumps, duplicate snapshots, loss and rejoin on FFA Raven and FFA2 with d_predictionLog. Compare JKX_JUMP_ACCEPT and JKX_JUMP_VOICE against life, command and mute state. Recheck bank diagnostics on conversion.

## XC4 effects

The [mover review](jkx-presentation-source-inventory.md#xc4-continuous-effects) covers eight decisions. [Graph delivery](jkx-presentation-source-inventory.md#xc4-effect-delivery) covers thirteen across delayed calls, Academy MP sky ownership, emission and sound. The four variants share native execution. The release build and native policy fixture passed, including equal deadlines, both view orders, stopped calls, trajectory changes and bounded catch-up. The isolated Vulkan converter fixture `tools/tests/jkx_storm_media.py` exercised both retail bases with synthetic graph overrides, ordered samples, a child trail and rejected recursive input. The staged and linked game DLL SHA-256 matched (`e744c34ffd17ab65994f63e39f08a543b6c8fec2401b007bc211c7b2a63d3a9f`).

XC11 still needs gameplay evidence. Reconvert affected graphs before comparing. Run the four registered map scenarios for light removal and loop replacement, delayed births across a snapshot and teardown, a bouncing emitter at a wall and overlapping sounds across listener areas. Check a sky runner with an ordinary runner in Academy MP. The hidden conversion test supplies no live match or visual credit.

## XC3 settings and client state

[Settings and registration](jkx-systems-source-inventory.md#xc3-settings-and-client-state) and [client media](jkx-presentation-source-inventory.md#xc3-settings-and-client-state) account for 21 decisions. Fourteen were resolved in code or by tracing the native consumer. Seven are held across three outcomes. Both Academy video pages depend on the independent authored glow pass. Five Academy MP notices depend on server collision geometry, a shared duel clock and terrain registration. Changes to their recorded dependencies trigger fresh review. The raw campaign skill reset remains the native menu default.

Release staging and the native policy fixture passed. The linked and staged JKX module hashes matched (`ac4f91da62ee67adf0a1a141dad7540a14b9b5e8b282454be1545d53847fc629`). No live verification credit. XC11 includes the extended `tools/tests/jkx_campaign_settings.py` run, arena reconnect and published rule changes, two deferred clients with opposite team skins, media rebinding through PVS loss and the four retained video flows. Verify the driver page, cancellation and a single restart on Apply.

## XC2 shared prerequisites

The XC1 index grouped 72 decisions. Three groups needed changes before their consumers could proceed. The native [runner importer](jkx-world-source-inventory.md#xc2-shared-prerequisites) now admits unlisted simple graphs, both campaigns recognize [seat grants](jkx-mission-source-inventory.md#xc2-shared-prerequisites), and [Academy snapshots](jkx-network-source-inventory.md#xc2-shared-prerequisites) carry accepted script state and private hacking clocks. Use matching Academy builds. No migration or save edits. Three decisions closed, including both halves of one Academy MP visibility outcome. Drawing the reticle remains separate.

| Next owner | Dependency and remaining check |
|---|---|
| XC3 | Round-trip retained video state and glow through the existing settings adapter before wiring menus. |
| XC4 | Check complex children, portal timing, emission and delayed sound on the new importer. XC7 retains world runner verification. |
| XC5 | Sample crossed frames and stance contacts from the animator before cue arbitration. |
| XC6 | Check late IBI registration against the compiled dependency list and exercise both mounted grants with locked and unlocked operators. |
| XC7 | Recheck NPC emplacement eligibility separately from player ownership. Resolve mode and skill filters before exposing submap hulls. |
| XC8–XC9 | Retain Join and save feeder coordinates and focus in JKX RmlUi before dispatching actions or sounds. Draw hack progress from the viewed player. |

Release build and native policy fixture passed. The staged Vulkan storm fixture used isolated profiles with both retail archive sets. Matched listed and unlisted sprite declarations, materials and image data, duplicate references and unsupported input handling. The earlier smoke fixture assumed particles per second. XL430 and XL432 already use burst counts, paired bounce limits and Academy sampling flags. The staged game DLL matched the linked output (SHA-256 `e024f4d4173906b84f91392d3a83942f2877c8c1d5e0ea418dd8d2cc654083ca`). XC11 retains live mounted, overlap, spectator, packet capacity, reconnect and instance-transfer checks.

## XC1 decision register

Run `python tools/jkx/sourcemap.py --check-findings` against the pinned service. The generated `.tmp/sourcemap/findings.json` indexes each decision by `responsibility/variant/outcome/slug`. The ID survives reordering and evidence updates. Use the existing block ID to resolve the mapped target and the variant-specific retail source. A missing consumer with no positive binding must name the entry point to inspect instead. Never attach an unrelated block to make a review pass.

The initial register contains 31 JK2SP, 26 JK2MP, 37 JK3SP and 46 JK3MP decisions. The optional `prerequisite` key indexes 72 decisions across nine shared dependencies. These groups identify consumers, not implementation credit.

Each variant stores a `findings` dictionary keyed by outcome. Each item records a stable slug, milestone, primary owner, source symbol, target block, gap, dependency, deterministic test and live scenario. Several variants may exercise the same implementation. Keep the affected paths independently addressable. Some findings request qualification or scope review of existing code. Confirm the discrepancy before changing behavior.

Use the schema 6 adapter and preserve existing slugs. Close one item by adding a `resolution` with `revision`, `result` and `evidence`. If work becomes blocked, record the dependency review before retiring its actionable finding. Keep the actual implementation and gameplay verification fields independent. Resolve the last open item and reconcile the outcome in the same edit. The completion check rejects both uncovered actionable outcomes and outstanding findings on completed or held outcomes.

## XC0 review

At `78f506869`, rechecked the four variants including groups with no active XL work. The intake of 67 blocked and 117 inactive outcomes yielded eight partial paths and two missing consumers. The [held checks](#held-outcome-checks) preserve each remaining reason, owner, input and replay condition in the register. A partial path still needs its consumer verified.

| Follow-up | Evidence and remaining check |
|---|---|
| XC2 → XC6 | Both SP script grant paths select ordinary weapons. Test mounted-only IDs before entry, during use and on release. Academy MP solidity retry works server-side. Check replicated visibility and hull state on late join and instance transfer. Late IBI registration remains dependent on stable saved function order. |
| XC2 → XC7 | Outcast `fly_xwing` now reaches `XWingCommandJK2SP` through native FlyMove (`3e46ae743`). Compare takeoff, slide and thrust with PM_FlyVehicleMove. Academy campaign fighters exist but passenger and droid ejection need a saved multi-seat case. |
| XC7 | Academy MP steering and failed edges consume `UnlockedDoorJK3MP` (`5e2a185fd`). Check inactive masters, door slaves and secondary triggers. Raven disables NPC AT-ST dispatch, OpenJK enables it without a gun grant. JKX `WalkerOrderJK3MP` (`cce8b05c9`) covers unarmed orders. Separate combat eligibility from locomotion. Infantry respects duels but the mounted gun still requires a player. Check an NPC operator and release. |
| XC8 | Academy MP `usetime` reaches the authoritative trigger (`6b086825b`). View, use and bounds cancel the request. The client lacks the deadline and duration consumed by CG_DrawHaqrBar. Test release, pause, restart and remote expiry before crediting the bar. Siege already imports state-specific images, but the general star-prefixed cvar lookup and literal fallback still need a retained consumer. |

No new gameplay execution or verification credit follows from these changes. Absent models remain title-local. In particular, OpenJK enabling Mark and Galak Mech dispatch does not supply Academy rigs. The fixed Outcast campaign has no authored character-selection page for the optional shared menu adapter.

## Held outcome checks

Run `python tools/jkx/sourcemap.py --discover-blockers` for the reverse index and pending queue in `.tmp/sourcemap/blockers.json`. Set `JK2_BASE` and `JK3_BASE` to the retail base directories, or supply a local `.tmp/sourcemap/retail.json` object mapping `jk2` and `jk3` to those directories. An unavailable archive bank cannot confirm absence. The effective member identity includes the winning PK3, CRC and size. No retail data goes into the register.

Use the live JKX schema 6 adapter. Opening a session, editing through the adapter or checkpointing refreshes the queue. The held ID cache is keyed by the schema manifest and service revision. Direct external edits are picked up on the next adapter connection. Use `--check-blockers` for an independent rebuild including held-only groups. This and the XL and dashboard completion checks fail on pending dependencies. No background file watcher is required.

After repeating the consumer check, call `sourcemap_blockers.review` on the specific row, variant and outcome in an editable snapshot and save through the service. Supply the owner, check, evidence, reviewed revision and dependencies. Use `source:path`, `dispatch:path#literal|alternative`, `capability:path` or `jk3:logical/path` (likewise `jk2`). Selectors track matching lines including additions and removals. Use whole files if the decision can change outside those lines. The adapter checks source bindings independently. Reopening requires an explicit status and reconciliation edit. Previous evidence stays in the revision journal. Checkpoint explicitly.

## Discover completion batches

Use the [XL inventory](roadmap/jkx.md#xl-implementation-and-ownership) and
the matching schema 6 workspace. From the JKX root run

```text
python tools/jkx/sourcemap.py --discover-xl
python tools/jkx/sourcemap.py --write-xl
python tools/jkx/sourcemap.py --check-xl
```

All three commands read the current register through the service. They use
the stored paths, descriptors and reviews without a new compiler pass.
They regenerate `.tmp/sourcemap/xl.json` and `xl.md`. Write replaces only
the XL section. Check compares the generated section and its scheduling
digest, including equal-count substitutions. X0–X12 stays frozen.

[U and XC](roadmap/jkx.md#ui-separation-campaign) set delivery order. Keep
the generated groups for finding dependencies and checking placement.
During XC, record finding closures independently of scored outcomes and
follow the [blocker review contract](roadmap/jkx.md#automatic-blocker-invalidation).
Until XC0 implements automatic invalidation, compare changed prerequisites
with the held and inactive inventories manually at grouped handoff.

[Rules](../../tools/jkx/sourcemap_xl.txt) list a stable group key, an
observable check, earlier keys (or `-`) and responsibility suffixes by area.
Add an edge when the consumer needs the earlier group's state or test
fixture. Record the reason in the roadmap. Reject cycles even in dormant
groups. The planner joins prerequisites only where the two groups have
actionable work in the same variant. See `requires` for direct overlaps,
`downstream` for transitive consumers and `related` for possible calls.
Verify the actual decision at intake. A descriptor dependency alone does
not establish order.

Among groups whose prerequisites have been scheduled, choose the fewest
held outcomes in the group and its distinct ancestors, then the most
downstream groups, broadest variant participation, largest actionable
count and stable key. These are scheduling preferences. A predecessor
must pass its relevant check before dependent work proceeds. Continue
independent variants if another cannot proceed.

The local queue retains `work` and `held` with stable IDs, notes, owners
and evidence references. Review `blockedOnly` even if a group has no
actionable work. Review `inactive` separately. Resolve new assignments or
pending sharing before publishing. Retain prior evidence and never award
implementation credit on the basis of readiness.

Each active JKX file outside exact alignment has one initial review.
Compare actual participants with the physical directory at every target,
including decisions inside mixed files. Exclude external SDK owners and
inactive targets. Use `alsoTouches` to check previously assigned files.
Residual files are grouped by their primary conflict area, with the most
conflicts first. Count conflicts by block and target. A file can contain
several areas, so the primary area is a scheduling label. Check residual
`review` files for conflicts and uniform candidates. Keep `controls` as
mixed or irregular regression references. Validate changed bindings with
the focused source workflow before checkpointing.

## Validate source anchors

Run `python tools/jkx/gameplay_inventory.py --write` after source changes,
then `python tools/jkx/sourcemap.py --check-links` to validate registered
function anchors and ranges. Native engine files cited outside the gameplay
inventory contribute to link resolution only. The dashboard check, write and
audit commands also validate links before querying clangd. A successful link
check leaves live fingerprint reconciliation and qualification outstanding.

## Register checkout and publication

The public [schema 6 register](https://github.com/mrnuku/jkx-sourcemap-db)
is pinned at `tools/jkx/sourcemap-db/`. Builds do not require this checkout.
Use clangd-resolverator `108dae3` or later. This includes the metadata
history API required after the first reverse review. From the JKX root run

```sh
git submodule update --init -- tools/jkx/sourcemap-db
git submodule status -- tools/jkx/sourcemap-db
clangd-rslvr --instance jkx start --database builddir/compile_commands.json --clangd "$CLANGD_PATH" --sourcemap tools/jkx/sourcemap-db
clangd-rslvr --instance jkx sourcemap '{"operation":"status"}'
```

Wait for `ready`. Stop an older instance before starting with a new path.
Use one writer per checkout. Checkpoint before changing pins, stop the
instance and restart after checkout so SQLite loads the new manifest.

Repeat after switching JKX revisions. A leading space in the status output
means the checkout matches the recorded commit. A leading `-` means the
submodule is uninitialized and `+` means it points elsewhere. Preserve any
local edits and give detached commits a branch before updating. Avoid
`--remote` for qualification because it can select a different data revision.

### Existing clones after the history rewrite

The register starts with a fresh snapshot. The JKX `main` history was
rewritten to remove the old inline register. The maintainer's local
`main-legacy` branch preserves the original history for review. Keep that
archive local. Historical hashes in older evidence can refer to that tree.

For a clone that predates the rewrite, keep the old checkout intact and
clone the rewritten JKX `main` into a new directory. Initialize the
submodule there with the commands above. Check `git status` in the old
checkout, including untracked files. Preserve any work on a local branch
or in a backup before transferring it. Apply only the intended changes to
the new checkout, using selected patches or cherry-picks for source edits.
Reapply register edits by responsibility ID through the store. Merging
the old branch or pulling across the rewrite can bring back the removed
history. Verify both checkouts before retiring the old one.

### Updating the register

For changed reverse anchors, inspect the caller, variants, range and Git
history first. Use `python tools/jkx/sourcemap.py --review-reverse FILE
--notes "review rationale"` with a local JSON object keyed by exact
target symbol. Each value carries the reviewed `before` and `after`
SHA-256 digests, full `commit` from the last edit to that range, and
`evidence` pointing to a crosswalk heading. The command checks the old
digest, current source, Git provenance and live clangd range. It journals
only those anchors. Read earlier metadata with the service's `metadata`
operation and `atRevision`. Review scope changes separately.

Use the [JKX adapter](../../tools/jkx/sourcemap_store.py) for reads and
review commands. Use `load(project=live_row)` for reports and
`load(review=True)` with `write(ROOT, register, reason=...)` for block
reviews. Fetch individual histories through the service. Changes are
journaled locally. Run `python tools/jkx/sourcemap.py --checkpoint` to
export them. Inspect the SQL tail and manifest together. Reserve
`compact-preview` and `compact` for separate maintenance checkpoints.
Never edit generated SQL directly.

1. Create a work branch inside the submodule from the pinned commit.
   Review the data diff and run the [reproduction checks](jkx-sourcemap.md#reproduction)
   appropriate to the qualification stage. Keep retail sources, converted
   assets and local reports out of the public register.
2. Commit the reviewed data in the submodule and publish it to the public
   repository first. If contributors use a fork, wait for the data change
   to land upstream and check out the resulting public commit.
3. In JKX, stage the pointer with `git add -- tools/jkx/sourcemap-db`.
   Review `git diff --cached --submodule=log -- tools/jkx/sourcemap-db`.
   Include the pointer in the JKX commit with its corresponding code,
   crosswalk and refreshed dashboard. Publish JKX only when a clean clone
   can fetch the exact data commit. Record both revisions for qualification.

## Reusable implementation agents

Reuse the same agents across batches while their context is available.
Activate only the roles needed for the current batch.

| Agent | Implementation scope |
|---|---|
| Shared | Common mechanics, structural extraction and shared execution |
| Single-player | JK2SP and JK3SP specializations and campaign behavior |
| Multiplayer | JK2MP and JK3MP specializations, prediction and authority |

The coordinator assigns each agent stable block IDs, variants, exclusive
file ownership and expected outcomes. Hand off a shared file explicitly
before another agent edits it. Agents return changes, retail evidence,
fixture names, runtime scenarios and unresolved dependencies. The coordinator
reviews architecture and integration, maintains the sourcemap and crosswalks,
and owns the build directory, staging, commits and qualification runs.

## Qualification queue

Keep pending checks beside the finding in the owning subsystem crosswalk.
Link that heading from the register. Use one row per independently verifiable
case and split variants when their expected results or evidence differ.

| Block ID and variants | Change or revision | Fixed inputs and expected result | Compilation | Fixture and result | Runtime scenario and result | Evidence or blocker |
|---|---|---|---|---|---|---|

Start deferred checks as pending. Record the tested revision and evidence
as each check runs. Preserve prior evidence when a later change invalidates
it and reopen the affected checks. Carry outstanding rows across handoffs
and pauses. This queue records qualification separately from the
[sourcemap review axes](jkx-sourcemap.md#source-reconciliation).

## When to run checks

1. **Each implementation commit.** Compare retail and JKX decisions, inspect
   callers and diagnostics with warm clangd-resolverator, review staged
   formatting and whitespace, and update the affected mappings and evidence.
   Keep extraction and behavioral corrections separate. Write each regression
   fixture with its correction. Compile incrementally in Release and record
   the result. Defer fixture execution, staging and game launches.
2. **End of each batch.** Run the focused deterministic fixtures together.
   Check unchanged paths against the baseline and verify the first intended
   divergence and observable result for corrections. Isolate failures by
   block and variant before relying on the batch in dependent work.
3. **End of the campaign.** Run all affected fixtures against the integrated
   build. Refresh the dashboard and run full sourcemap validation. Stage
   the matching build in the existing `.install/` runtime and compare the
   staged game DLL hash with the linked module under `builddir/content/jkx/`.
   Exercise all affected variants, including relevant SP save/load and map
   transitions and MP loopback prediction and authority checks.

Group live cases by map and session using isolated writable profiles and
existing diagnostic commands. Reset actor, inventory, timer and world state
between cases. Reload when a clean starting state requires it. Record the
build identity, conditions and observed outcome for each case. Report
compiled changes, fixture results, live results and outstanding checks
independently. A successful build alone earns no gameplay verification.

Run a deferred check early only for a suspected crash, serialization
incompatibility, fundamental architectural uncertainty, blocking dependency
or explicit user request. Run the smallest check that resolves the question
and retain the affected case for integrated qualification.

## N1 fingerprint review

The full scan overlapped N0 and N1. A second pass on the N1 tree resolved all 279 invalid line anchors and rechecked the 55 modified targets against the updated inventory. The N1 NPC decisions were already rebound. Session changes in 335025a95 and 21fd5add5 gate map preparation and start or end enhancement work around a successful handoff. A failed preparation stops before the next map. These hooks do not serialize campaign state into arena snapshots. The graphics budget in 10fcffe02 is independent of weapon auto-switch. Other unchanged bodies bind the current defaulted saber, Force, knockdown and radius damage helpers, plus constructor and template dependencies. Prior reviews remain in block history. This targeted repair adds no gameplay credit. Full validation remains a campaign gate.

## N3 target review

The N19 scan reopened 5,183 sharing reviews after 75 target changes. By game revision `f5a434097` the report masked 5,537 of 7,536 saved reviews. The previous caller rule reached 5,186 unchanged dependent targets and 243 unchanged siblings, in addition to the 108 direct findings. The stored reviews survived.

The scoped LLVM 23.1.7 pass checked the 93 affected mappings. Of the original 108 endpoints, 32 relocated, 69 changed and seven required explicit type rebinding. All 21 previously missing endpoints resolved. A second lookup agreed on every one of the 48 distinct functions and on CrashLand. The two apparent extractions were three DroidPatrolNoiseJK3MP bindings and four SaberTransitionJK3 bindings. The original source declarations, file, function, syntax and body agree. Clangd now resolves the NPC reference and saber move enum instead of an integer. Retain the prior descriptors and per-decision variant sets.

The same scan found one additional landing dependency. Direct edge review covered 63 targets on 34 further symbols, including two additional LoadMap dependency changes. For each changed edge, check the following boundaries alongside the function notes below.

- Map initialization and teardown still own type selection, cache setup, scripting and inhibition. The new server hook does not enable campaign code in MP. Native gravity updates preserve local campaign NPC and thrown-model ownership. Bound teleports still enter the same view and KillBox paths.
- The Horde exception does not replace ordinary trigger cooldown or activate a new JKX mode. Tether handling bypasses ordinary follow requests. Campaign direct routing remains outside arena movement. Patrol chatter and erosion still run through Academy server NPC orders.
- Retained player, demo, browser and vote operations keep their existing consumers. Quick chat and PVS exceptions use the native team predicate. Saber tracing, throw permission and deflection retain their explicit campaign, arena and equipment gates. No changed registration, title or mode was found for these mapped decisions.

A preliminary token check flagged 818 cached ranges. Exact function bodies accounted for 755. A second clangd pass on the remaining 63 found 55 unchanged or relocated selections and eight differences from the cache. Comparing all results with the versioned descriptors reduced those eight to one new finding. The seven Jedi mappings already covered the change. The final check preserved line endings inside literal strings and matched all 7,536 body fingerprints against the source files.

- Seven mappings of `jkxJedi::ThinkNPC` include the paired Drain return from `1b67ab06e`. Academy updates Force and blade state before returning. Ambush and linked specialist decisions occur earlier. Gloating, ordinary dueling, kata and queued kick selection occur later. The predicate does not admit Outcast to the Academy path or remove either title from ordinary combat. Check both participants during Drain and the first queued attack after release.
- The save loop from `c54fdfc3e` still registers script threads in index order. Clangd now resolves the list count and subscript dependencies. Check campaign thread restoration without changing the save format.

These are source checks. The gameplay scenarios below are regression checks to run, without new runtime credit. Unrelated targets retain their previous resolver evidence.

### Arena and retained interface

- `rvBotManager::Init` — `01f09ddd5` resets serverRunId to -1 in Init. OnMapStart now also calls Init and clears navigation when the server run changes or a client retains server state. Both MP rosters share this reset. Check same-run map travel retains bots and a restarted server releases old slots.
- `rvBot::OnSpawn` — `783a427c6` clears highGroundHoldSince in OnSpawn. OnPlayerRespawned and restart paths reset the ledge descent budget for both MP rosters. Check a respawn on high ground cannot inherit the prior life's elapsed hold.
- `rvBot::FillUserInfo` — `783a427c6` adds a Horde branch in rvBotManager::FillUserInfo's per-bot call. It assigns Marines and clears pending assignment before normal team balancing. Both MP rosters still autojoin and play, with only Academy appending its loadout. Check FFA and team userinfo separately from Horde.
- `jkxNPC::JediPatrolJK3MP` — `7094f3f71` changed JediErosionJK3MP to take an amount. Academy server JediBehaviorJK3MP still reaches patrol without a valid enemy and passes the default -1 only when no candidate survives. Victory uses -3 separately. Check a candidate behind cover suppresses erosion while an empty patrol permits it.
- `DroidPatrolNoiseJK3MP` — `597ea628f` generalized patrol chatter to R5, R2 and Gonk. The stale descriptor treated the jkxNPC reference as int. The body is unchanged since that edit. Academy ThinkJK3MP requires a live goal and Patrol order. Check four, three and two samples respectively after timer expiry, excluding protocol and Run.
- `FindPlayerSetting` — `be42c6447` merged browser, demo, map view and renderer settings into FindPlayerSetting. ValidOperation and DispatchApplicationActions still share the same auto-switch validation across all four variants. Check ui_autoSwitch accepts 0, 1 and 2 and rejects 3 independently of pickup behavior.
- `idGameLocal::InitFromNewMap` — `186d7fb1a` adds botManager.OnMapStart after map-host setup in InitFromNewMap. ExecuteMapChange still enters the common reset in all four variants. Only MP mode runs the new hook. Check stale slots clear on a new server run and campaign startup skips this call.
- `idMultiplayerGame::HandleRetainedMenuCommand` — `9bae16b98` adds covered-menu queueMap and queueClear plus summaryPick under HandleGuiCommands. Both MP titles retain the existing command parser, appearance and crosshair validation. Check out-of-range map or vote indices are rejected and ordinary card actions still dispatch.
- `idSessionLocal::HandleRetainedDemosRequest` — `24c8fa608` adds demosSearch and demosSearchClear through HandleRetainedSessionRequest. Both MP titles republish from page zero after trimming the 31-character search or clearing it, carrying the selected path when available. Check filter, clear and playback selection.
- `idMultiplayerGame::PublishRetainedMenu` — `9bae16b98` extends PublishRetainedMenu with live server next-map prediction, client metadata and cycle and queue state. SetRetainedMenuCover and HandleMainMenuCommands retain the shared MP card path. Check host and remote cards with and without an advanced rotation and after queue removal.
- `idPlayer::UpdateQuickChat` — `783a427c6` uses PlayersShareSide for opening channel and zoom toggling. Think and prediction still require the local player and retained quick-chat eligibility. Horde gains allied chat. Academy FFA and team behavior remains unchanged and Outcast uses the same native handler. Check zoom switches channels only on a shared side.
- `idGameLocal::ClientProcessReliableMessage` — `783a427c6` uses PlayersShareSide when labeling reliable TCHAT. Live server messages and demo playback still dispatch through ClientProcessReliableMessage for both MP titles with unchanged IDs and payloads. Check only team chat receives allied formatting in team modes or Horde.
- `idSessionLocal::HandleRetainedJoinGameRequest` — `3f8385d02` extends HandleRetainedSessionRequest's join handler with address copying, Favorites and sort reset. Both MP titles rescan favorite addresses directly and rebuild them only for a new list. Check refresh versus new list and that connect or spectate still requires an address.
- `idSessionLocal::PublishRetainedJoinGame` — `3f8385d02` extends PublishRetainedJoinGame with occupancy, modifier badges, source, filters and view-dependent map images. OpenRetainedJoinGame and subsequent updates still publish both MP browsers. Check focused address survives a rescan and only media or tile views request row images.
- `idSessionLocal::PublishRetainedJoinDetail` — `3f8385d02` changes PublishRetainedJoinDetail to prefer a locked filtered selection over the hovered row. PublishRetainedJoinGame and UpdateRetainedJoinGame share this behavior in both MP titles. Check an offscreen selection retains its details and clearing it restores hover plus scroll offset.
- `idGameLocal::SnapshotExemptFromPVS` — `783a427c6` extends both snapshot team selection and the live-player exemption to Horde via PlayersShareSide. WriteSnapshot still checks exemptions after PVS or Academy distance rejection. Both MP speaker broadcasts and Academy networked switch exemptions precede player handling. Check out-of-view broadcasts and allied versus opposing players separately.

### Actors and world

- `jkxJedi::JediForceJK3` — jkxJedi::JediForceJK3 remains in jk3sp/ai/Force.inl:50. `1b67ab06e` added Drain command gating outside the unchanged `7094f3f71` body. Jedi.cpp:4731 still gates on AcademyForce. Check that committed attacks bar fresh Drain while existing holds continue, and distant injured Tavion spends the sword opportunity first.
- `jkxJedi::PursuitSpeech` — jkxJedi::PursuitSpeech remains in ai/Jedi.cpp:6936. `04bad412e` shifted it with wrist socket edits. The `4fd6ec9d7` visibility split still tests actors with TargetVisibleSP and others with CanSee. Both campaigns enter through footwork and hunting. Check chase versus lost cues and the 3000 ms actor and team gates.
- `jkxJedi::RageJK3` — jkxJedi::RageJK3 remains in jk3sp/ai/Force.inl:10. `1b67ab06e` inserted a Drain helper above the unchanged `0f408afd7` Rage entry. Both Academy SP ranged selection and combat escalation alter aggression and timers before requesting Rage. J6RageTest covers the delta. Check refused activation still changes intent.
- `jkxJedi::RageStopJK3` — jkxJedi::RageStopJK3 remains in jk3sp/ai/Force.inl:17. `1b67ab06e` shifted the `0f408afd7` stop method without changing it. ForcePowerStopJK3 still sets recovery and calls this only for an active Jedi Rage. Check expiry and defense replacement reset roamTime and apply one aggression delta of -5 to 0.
- `JediPoseReplacedJK3` — JediPoseReplacedJK3 remains in jk3sp/ai/JediRecovery.h:14. `1b67ab06e` added a Drain predicate above it. InSpecialMoveJK3 still uses the `66904d502` pose test for Academy SP. J9RecoveryTest checks same clip, early replacement, natural expiry and script takeover in the extra 200 ms.
- `idTrigger_Multi::Event_Touch` — `186d7fb1a` adds an instant teleporter wait exception for living server Horde pursuers. Merge `be42c6447` keeps a pending brush EV_TriggerAction ahead of that exception. The EV_Touch callback still shares cooldown and delayed activation across all four JKX variants. Check repeated touches before delay expiry and during wait.
- `BindRigAnimations` — `b70a160bb` exposes WriteAsset in q3converter instead of the anonymous namespace. Only the dependency USR changes. BindRigAnimations still serves Outcast ExportGalakMech and ExportLegacyWalker and the Academy Q3Vehicles.inl call. Compare emitted forward and reverse alias frame commands and same-frame cue precedence in both campaigns.
- `idAnim::CallFrameCommands` — `fc947817e` adds a joint effect fallback only for fx_grenade_flash on a broken Awakening Valkaryne launcher. idAnimBlend::CallFrameCommands and jkxMultiplayerPlayer::RecoverFootstep still reach the same native command dispatcher. JKX campaign cues and four-way stride ownership are unchanged. Check one sound per crossed frame including recovered MP steps.
- `idAI::GetMovePos` — `250ff2d0e` sends MOVE_TO_TETHER without an area and with the tether as goal straight to its destination, stopping inside the tether radius. AnimMove, SlideMove, FlyMove and Event_RestoreMove retain GetMovePos. Both SP and JK3MP follow and waypoint commands bypass that case. Check an obstructed follow goal and route resumption after restore.
- `MonsterJointJK3` — MonsterJointJK3 remains in ai/Capture.inl:49. `60f881dea` exposed the capturing monster above the unchanged `b60db7846` socket transform. Both Academy modes resolve hand offsets against the live bone for beast contact. Check both hands, missing sockets and SP mouth. The MP Rancor bite separately uses actor origin.
- `idAI::Spawn` — `186d7fb1a` changes initial AI gravity to gravityDir times g_mp_gravity in MP. Native class registration still calls idAI::Spawn and clients return through SpawnNetworkReplica first. JK3MP server AI now uses arena gravity. Both campaign spawn paths still use g_gravity. Check distinct SP and MP gravity values at first spawn.
- `idPlayer::Teleport` — `2be7d650b` fixes bound-player world destinations. Merge `be42c6447` converts the target and SP floor snap through GetLocalCoordinates, preserving unoffset map transfers and ordinary epsilon and spectator offsets. jkxTeleporter::TeleportPlayer and idActor::Event_Teleport retain the four-way entry. Check bound and unbound arrivals, fall reset and Academy angle retention.
- `idPlayer::UpdateFocus` — `783a427c6` includes Horde in friendly player focus via PlayersShareSide. `250ff2d0e` permits close interaction through marked Awakening prison grids. Think and LocalClientPredictionThink retain UpdateFocus. Check Academy SP player_use_brush clip ties and both MP floor_station exclusions so only TryUse dispenses.
- `idSound::Event_Timer` — `250ff2d0e` stops evacuated or briefly defers occupied prison ambience only in Awakening SP with oq4_prisonAmbience. The EV_Speaker_Timer callback still runs DoSound and reposts at wait plus signed random jitter in all four JKX variants. Check randomized repeat and switch-off cancellation.
- `idGameLocal::SpawnMapEntities` — The earlier missing result was transient. Fresh resolution finds idGameLocal::SpawnMapEntities at Game_local.cpp:8564 from rvInstance::Populate and Restart. `250ff2d0e` adds an Awakening-only post-spawn callback after CacheRegisteredItems. Max is pre-existing spawn profiling from `a54056865`. Both MP media paths remain live. Check inhibited weapons, saber-only supplies and Siege items after restart.
- `idGameLocal::UpdateGravity` — `186d7fb1a` adds live AI gravityDir scaling when the mode gravity cvar changes. Merge `be42c6447` explicitly excludes campaign jkxNPC actors from that branch, retaining their target_gravity and previous-gravity guards. RunFrame still calls UpdateGravity. Check JK3MP AI updates and both SP local gravity overrides after a global change.
- `idPlayer::CrashLand` — `3dd5df49d` keeps landing control under the native player. The additional finding concerns two Max template references in the gravity mapping. The refreshed body, gravity gates and player consumers are unchanged. Check arena zero-gravity landing separately from campaign pad recovery.
- `idGameLocal::LoadMap` — `805632012` passes both AAS batch buffers through idList::Ptr. The two gravity mappings now resolve the same template dependencies as the travel mapping. Neither changes gravity selection. Check batch names and geometry CRC on a subsequent load.

### Saber execution

- `SaberCommandJK3` — `4055ed2ab` and `1e341be67` keep the configuration command behind the Academy campaign dispatcher. Refreshing a hilt invalidates the held pose before further contacts. Check color, activation and cycle separately after replacing a hilt.
- `PredictAttackBounce` — `1692aa07c` added the arenaContacts argument to TraceSaberDamage. The player predictor still uses the default false in both multiplayer variants. The authoritative held sweep enables it for Academy MP. Check a predicted bounce against the confirmed contact and avoid a second hit.
- `jkxWeaponSaber::SelectSpecial` — `62a302064` routes special selection from the attack controller. The fresh descriptor retains Square and matches the original body. Both modes select moves, with separate Academy equipment gates. Check the flip and strong leap requests separately from execution.
- `jkxWeaponSaber::StartSpecial` — `62a302064` keeps StartSpecial downstream of move selection. The fresh descriptor retains Max and matches the original body. Shared clip execution does not expand the Academy-only requests to Outcast. Check rejected clips and the timing of the resource debit.
- `SpecialAttackJK3` — `62a302064` checks the grounded target after the kata, inverted and input gates. The resolved origin subtraction supplies planar range and height for the Academy campaign stab. Check a rising target, the 164-unit distance and the 20-unit height boundary.
- `WallKickJK2` — `b60db7846` exposes ContactThrowSP to other campaign contacts. The Force jump wall kick still originates in Outcast SP. Check kick direction and vertical velocity on a valid victim.
- `KickTraceSP` — `b60db7846` changes linkage of ContactThrowSP. The Academy campaign contact branch still calls KickTraceSP while the arena branch takes KickTraceMP. Check grounded contact and throw strength independently of the MP push.
- `AimKickJK3SP` — `8441dbd94` widens the radius helper from player to actor. AimKickJK3SP still accepts a player in Academy SP. Check target tracking within the active animation window.
- `jkxMultiplayerPlayer::ToggleSaberMP` — `1692aa07c` widens DeflectHiltJK3MP to actor. The player toggle still runs in both MP titles with an Academy-only deflection request. Check a hilt in flight before applying hand and weapon deadlines.
- `SaberImpulseFlagsMP` — SaberImpulseFlagsMP remains in weapon/SaberImpact.inl:51. `60f881dea` changed splash throwing and includes, leaving `a9bc9adc4` impulse selection intact. Academy MP SaberTrace and ThrownContact use the primary scale gate before choosing the hilt and group bit. Check zero primary with positive secondary and merged bits in SaberImpactTest.
- `SaberCanSeverJK3` — SaberCanSeverJK3 remains in weapon/SaberImpact.inl:35. `60f881dea` moved the `a9bc9adc4` body by two include lines. Campaign lethal detach and arena sample merging retain separate gates. Check conflicting noDismemberment flags on group two, which uses the primary flag in MP and secondary flag in SP.
- `SaberTransitionJK3` — SaberTransitionJK3 remains in weapon/SaberImpact.inl:19. `60f881dea` changed splash handling only downstream of this `a9bc9adc4` gate. Both Academy actors require a transition and the appropriate profile bit. Check a weak committed SP transition and MP arc and rate selection on each blade group.
- `SaberIncomingJK3` — SaberIncomingJK3 remains in weapon/SaberImpact.inl:41. `60f881dea` shifted the `a9bc9adc4` helper without changing its call at SaberMoveController.cpp:1921. Only JK3SP applies the group damage scale here before nonnegative ceiling. Check fractional totals and verify MP rays receive no second scale.
- `saberImpact_t::ScaleSP` — saberImpact_t::ScaleSP remains in weapon/SaberImpact.inl:69. `60f881dea` added two includes above the `a9bc9adc4` implementation. sp/Knockback.inl:132 still requests it for Academy saber damage only. Check mismatched attacker or target returns zero and nonpositive Sith sword scale yields one.
- `CanThrowSaber` — `01e4f2672` isolates ThrowableProfileJK3SP after masking unavailable blades. LaunchSaber excludes MP and Academy special selection also consumes the result. Check the second hilt and the single-blade throw exception.
- `ImpactGroup2JK3` — ImpactGroup2JK3 remains in weapon/SaberImpact.inl:15. `60f881dea` shifted the `a9bc9adc4` predicate, retaining shared Academy SP and MP transition, profile, guard and media consumers. Check bladeStyle2Start zero and the boundary on each hilt using the local index modulo eight.

## H26 fingerprint review

The full clangd 23.1.7 scan completed its 5,214 resolver requests before dashboard rendering stopped at a stale inventory anchor. The only source edit during the scan was `69ce2c687`. The refreshed index covered both changed includes. Only Q3TeamMenu.inl contained a directly mapped target. After rebuilding the index, the focused scan queried all 246 flagged targets. The `SiegeScreenJK3MP` body simply moved to line 112 when `69ce2c687` added radar path quoting to the preceding helper. The other 245 targets span 217 mappings. Counts refer to selections, so one function may occur several times.

| Review | Targets | Findings |
|---|---:|---|
| Binding | 6 | `931536c9d` added an optional shader output to SaberCatalog. Cinematic planning still passes four arguments. The shared Academy catalog export writes named sound declarations for MP. The blade, parse and sound selections now resolve to that definition in both modes. |
| Binding | 8 | The recorded type for the mount parameter was int. The native include context resolves jkxMount. The body hashes and actual declarations agree with `6523526a2` for Academy animal formation, `67e96e97b` for both campaigns' walker opponents and visibility, and `8713fb606` for Academy MP ground hulls and rider contact. |
| Body and calls | 9 | Review the seven distinct functions below. Preserve original dispatch, save and wire boundaries. |
| Dependencies only | 222 | Compare callee identity, defaults and returned values even when the caller's tokens match. The individual mapping histories record each decision and its caller impacts. |

### Changed bodies

- `219847be2` added a skinned speed afterimage declaration to WriteMaterialDeclaration. Verify a diffuse actor with and without tint, then check manual frame selection on the base material.
- `74b21678f` defers the default pose copy in CreateFrame. Check a full animation blend and partial joint coverage in both campaigns and arenas.
- `8ef201529` adds a startup video option to FindPlayerSetting. Auto-switch lookup retains its existing setting. `924915825` removes the music wait in StartMenu and stops the logo on ExitMenu. Check startup cancellation and return from a paused campaign separately.
- `04f3efec8` expands localized references for the local Classic arena recipient in PrintMessage. Compare the remote print with the transmitted text. The same change scales DrawGenericTimerBar borders per axis. Compare Academy supply use at two resolutions and interrupt it by falling.

### Dependency review

- `6e2366025` projects campaign difficulty onto the three retail ranks. Master reads as 2 for gameplay. Recheck first-contact timing and aim, Jedi distance and attack choices, staff hits, seeker acceleration and NPC melee. NPC melee starts at 5 instead of 7 before its roll and heavy multiplier. The player base stays 3. Arena skill and Academy arena NPC difficulty remain independent.
- Retain the distinct callers of the shared helpers. The campaign rider pose uses the default primary argument after `bfec06e90`. Academy MP fires through the arena player. `456ece435` also routes predicted vehicle presentation through the mount shield overlay. Check shield expiry and pilot correction independently.
- `b760f1d60` distinguishes ordinary Outcast saves from travel when copying the campaign summary. Compare a save reload with a map transition. The summary decision does not apply to Academy.
- Converter call sites keep the defaults for campaign profile fields, frame scale, rotation keys, flyby sounds and impact particle flags. Check actor ranks, MD3 frames, Force stars and effects in their consuming titles. A new helper signature does not establish a new variant caller.

### Reconciliation results

The register retains the previous descriptors and 204,395 caller paths from the 217 changed mappings. These paths can overlap. They do not represent that many independent decisions. The sharing review covered 235 changed selections and 61 direct neighbors, including the separately scoped SP and MP guard decisions. All 296 kept their previous variant sets. Earlier inactive decisions remain inactive.

The combined scan resolved 4,952 unchanged and 5,006 relocated selections. No unresolved targets or invalidated review axes remain. Relocation means that the same block still resolves at a different source position. The compact dashboard groups identical ranges at their current positions, so its counts of distinct ranges can change even when variant assignments stay fixed.

This is source evidence. No implementation scores or gameplay verification records changed. The checks above remain gameplay qualification work.

## X0 item feedback

X0.1 covers 37 outcomes across 14 responsibilities. Compared Outcast 85f5846 and Academy d71d53e8 with OpenJK 260c59c2. Traced H16–H18 (873b85e16, d3528dcae, b760f1d60), dispenser 7cc99575c, death c0adaf10e and retained controls fce16a706. Native contacts, animation, command transport and UI dispatch stay with Q4. Campaign death and arena pickup policies stay separate. The common HUD enters the existing title-specific strips. Rebound four nested inventory decisions and checked the direct sharing edges. See the combat, presentation, weapon and world inventories for conditions and remaining dependencies.

Release combat policy and saber sweep fixtures passed. The linked and staged JKX module SHA-256 was `FAC1E2268178D2F9FEBFB6E0EBF72D8B6EBC39D3FD7BF803EDB57BCC0A9B0186`. Runtime checks remain separate from source status.

### X0.1 qualification at 2ecc29637

28 of the 37 previously partial outcomes reached implemented at source level. JK2SP gained 4, JK2MP 10, JK3SP 4 and JK3MP 10. The five remaining responsibility IDs and their checks stay in the roadmap. This comparison uses unweighted outcomes.

- Warm LLVM 23.1.7 diagnostics covered the changed translation units with no errors. The store checked its partition round trip, the dashboard rendered and checked against the updated register, and batch discovery reproduced the generated table.
- Muted Vulkan 1280×720 on the secondary monitor with isolated profiles and mouse input disabled. Pit and Yavin1b completed invnext, invprev and invuse command sequences. These are smoke checks. They do not prove an item was available, consumed or audible.
- Initial arena runs remained spectators. The pickup probes now enter play explicitly and confirm the Force menu so it releases attack and zoom. Team DM keeps its assigned side to avoid losing the grant on a second spawn. The maintained jkx_mp_prediction.py --academy-pickup run showed one server projectile and the same frame 829, cost 2 and 198 remaining on both peers. The --binoculars pickup run matched all five server and owner results, with first scope input on frame 1155 on both sides.
- Native Academy presentation export published the MP pickup key. Outcast Mark export produced 155 assets including all three ammo models and the Mark definitions. Outcast jk2-objectives declined to overwrite sound/jk2/09kyk015.wav. The installed declaration retains its previous pickup prefix. Check a clean generated objective bundle before claiming the Outcast MP-specific string in game.
- No live claim for dropped hilts, Mark kills, damaged walkers, audible cues, remote feedback or a deliberately rejected predicted pickup.

## X1 effect checks

The [X1.1 source review](jkx-presentation-source-inventory.md#x1-effect-scheduling) covers 34 outcomes. The Release client, dedicated server and unified module built with LLVM 23.1.7. The linked and staged game DLLs had SHA-256 `AF81CCDC5FC8DC99E5A03B5D311BEC3E63BFD50DF9B53A5DA99D882DA254D914`.

- The native particle math, Q3 BSP and combat policy fixtures passed. These cover curve sampling, brush conversion and finite pulse scheduling.
- The Vulkan storm fixture exported Outcast dust and fire and Academy impact stages into the isolated profile. The staged Academy declaration checks passed for the fire wall, waterfall mist, flamethrower and jet tail.
- Muted 720p Vulkan Yavin1b reached the end marker with refreshed environment effects. This confirms loading. No campaign geometry or light grids were rebuilt. Existing converted brushes need reconversion to receive new metadata.
- Pending live checks include both games’ moving brush audio, Academy Siege light shutdown on a late client, failed arena effect registration, and interrupted Howler and Tavion saves. Compare residual pulse count and damage independently.

## X1 geometry checks

X1.2 covered the `rule` outcome in [six presentation responsibilities](jkx-presentation-source-inventory.md#x1-particle-geometry) across JK2SP, JK2MP, JK3SP and JK3MP. The four active Bézier paths and Academy MP shock contact reached source implementation. Nineteen outcomes remain partial. The build or map load alone gives no gameplay credit.

- LLVM 23.1.7 Release client, dedicated server and unified module compiled. The staged and linked module hashes were both `4EFBD10546C01460206BCE3D07E371834EAB660DF246A1EF5BD602BAD70CA807`. Fresh warm diagnostics reported no errors on the affected translation units. Staged formatting and whitespace checks passed.
- Native combat policy, particle math and BSP fixtures passed, including rear-plane rejection, terminal pass selection, ring profiles, echo thresholds, bolt tip spacing and light declarations. The Vulkan storm fixture exported both campaign bolt steps and the existing dust, fire and impact stages. Academy environmental declaration checks passed.
- The installed disruptor definition had also lacked the smoke client entity. Native impact refresh added only that entity and the three ring profiles to the definition, plus a separate concussion effect. The Yavin environment refresh preserved map, navigation and baked data.
- Muted 720p Vulkan Yavin1b in the isolated charge-light profile reached X12-END. The console resolved the contact class, campaign shock and drain at step 16 and Academy arena shock at step 20. This checked registration in a campaign session. Live arena combat remains unverified.
- At campaign close check all four variants with hit, miss, bounce and offscreen lights. Compare SP saves and the two arena replay paths through pause. Check Academy alternate concussion on sky, reduced flashing and the absence of a false concussion flash on repeater fire. Existing arena drain and campaign runner declarations require regeneration for the new bolt spacing.

## X1 trail and beam checks

X1.2b reviewed [six rules](jkx-presentation-source-inventory.md#x1-trail-and-beam-geometry) across 22 applicable outcomes. Source coverage gained four each for finite lines, blade trails and entity lasers, plus three polygon paths. The four oriented particle paths, Academy MP optional polygons and both campaign target beams remain partial. No baseline gameplay scores changed.

- LLVM 23.1.7 Release client, dedicated server and unified module compiled. Staged and linked game DLL SHA-256 matched at `7D8795E9492C657BB491AA21ADDE13F82566C0D60C311172389CB3AED6F09121`. Warm diagnostics on 11 affected translation units returned no errors. Staged formatting and whitespace checks passed.
- Native combat policy, BSP and BSE particle math passed. New assertions cover sample timing, glass motion and culling, seam indices, custom graph fallback and quad visibility. Both campaign storm media checks passed. Refreshed Academy environment declarations. The beam media changes require re-export before comparing burn marks.
- Muted 720p Vulkan, isolated charge-light profile, secondary monitor. Pit2 and Yavin1b reached the end marker. FFA Raven and FFA2 logged live local player movement and gait ticks. Closed those local servers after spawn. These are load and dispatch checks. The matches did not exercise remote hits.
- At grouped qualification compare the first swing after idle and disjoint swings, laser endpoints through visibility changes and restore, view-oblique deflections, charged world versus actor hits, delayed visible and hidden shards through pause and debris expiry. Recheck Academy splash normals and both arena observers. The crosswalk identifies the remaining owners and checks.
- The original package omitted both new Bryar files and a combined declaration did not resolve the JK2MP names. After splitting the files and listing them in Meson, all six changed effect files matched the staged jkx.pk4 byte for byte. Pit2 printEffects resolved both charge tiers with and without the JK2MP suffix, including ravenQuad, before the end marker.

## X1 aim and release checks

The [presentation review](jkx-presentation-source-inventory.md#x1-aim-charge-and-release) and [weapon review](jkx-weapon-source-inventory.md#x1-weapon-dispatch) cover 35 open outcomes in 13 responsibilities. Twenty advanced at source level. Nine more variant responsibilities are fully implemented across their registered outcomes (2 JK2SP, 2 JK2MP, 2 JK3SP, 3 JK3MP). Retain separate gameplay checks.

- LLVM 23.1.7 Release client, dedicated server and unified game module compiled. Staged and linked game DLL SHA-256 `7CB30D8656E2BA84972CB4C968B8B59E816ECC090961BE2F7B41758E4E7D0127`. Combat policy, BSP and BSE particle math binaries and the crosshair picker and CVar refresh contracts passed.
- Muted Vulkan on the secondary monitor with isolated charge-light writes. The six native Academy Jaden character exports include the hanging attack binding. Yavin1b reached the end marker. Check the complete Wampa capture, pain and escape sequence separately.
- The initial Pit run missed five fire cues. A spaced command probe recovered both rocket modes and the player's primary grenade. The NPC grenade failed in both modes. Native refresh of stormtrooper_af_model added exactly one BOTH_ATTACK10 alias with no change to earlier entries. The repeated test allows the launcher and throw to recover and separates weapon selection from DEMP2 and disruptor release.
- At grouped qualification compare remote charge cancellation, spectator changes and replay against both arena servers. Check Outcast shake and Academy kick, campaign and arena lock persistence through temporary occlusion, airborne camera ownership and Academy pilot release under correction. No fresh network or mounted gameplay credit.
- In the next run 46 of 48 fire cues appeared. The Pit trace showed BOTH_ATTACK10 starting at 4256 ms and TORSO_WEAPONIDLE3 replacing it at 4272 ms. After [guarding the active windup](jkx-npc-source-inventory.md#x1-delayed-thermal-ownership), both focused NPC throws fired. The final linked and staged DLLs match SHA-256 `1F35569037C8AF62C3FB209BD6F7990347963D2CCA8C9138F9F084ADBF3A7BF6`.
- Final Vulkan Pit repeat passed all 48 player and NPC cases, charge presentation, Bowcaster spread, thermal and DEMP2 checks, last-pack detonation and automatic Repeater animation callbacks. The Yavin smoke predates the final idle change. Verify Academy NPC release, cancellation and save continuation in grouped qualification.

## X1 projectile checks

X1.4 reviewed 22 outcomes in [presentation](jkx-presentation-source-inventory.md#x1-projectile-presentation), [weapons](jkx-weapon-source-inventory.md#x1-projectile-decisions) and [world](jkx-world-source-inventory.md#x1-point-weapon-repeats). Twelve advanced to implemented at source level, one unused Academy arena helper became inactive and nine remain partial. No gameplay credit follows from these changes alone.

- LLVM 23.1.7 Release client, dedicated server and module built. Linked and staged game DLL SHA-256 `F4D4C853AF1E7FDE1931BBE855B1B1BD5A5A73E0DC28AB129220A44581522A32`. Fresh resolver diagnostics and the combat policy, BSP conversion, particle math and saber sweep fixtures passed.
- Native Academy arsenal and concussion export refreshed the orb model and both ring declarations. No campaign geometry was rebuilt. Existing converted brushes need their model bank on reconversion.
- Muted Vulkan in isolated profiles, secondary screen at 1280 × 720. Yavin1b passed the point weapon fixture including the rejected profile, repeat and reactivation probes. FFA2 and FFA Raven listen servers logged the alternate Bryar cue. The long startup command sequence ended at the input probe, so these runs give no evidence for repeater rendering.
- The first charge runs had no releases. Retrying with explicit Force confirmation and team entry showed GAMEREVIEW and both clients spectating. Enable warmup during join in the fixture. The next run observed four previews and handoffs for five server launches. As confirmed in d36cd4c59, DEMP2 alternate traces immediately. Require one alternate launch without a flying model and keep primary flight mandatory in the arsenal test.
- Final JK2MP Vulkan loopback with `--clients 2 --charge --capture-bolts` passed. Release frames 1690, 1910 and 2125 agreed on Bryar, Bowcaster and DEMP2 costs and pellet counts. Both clients rendered all four travelling bolts including the 11-layer Bryar. This does not verify shell appearance. At grouped qualification check Academy observer NPC shock, animal dissolve and alternate endpoint rings, campaign armor, moving supports and vehicle repair using the owning crosswalk probes.

## X1 actor and debris checks

X1.4 follow-up covers nine source outcomes in [actor impacts and debris](jkx-presentation-source-inventory.md#x1-actor-impacts-and-debris) and [rifle defense](jkx-weapon-source-inventory.md#x1-arena-rifle-defense). No new gameplay verification credit.

- Release client, dedicated server and module built with LLVM 23.1.7. Linked and staged game DLL SHA-256 matched `1E317BD1C336BE79FB72A8F5D5C9848ADDD52C37D88144985ED0F9B7A6B49557`. JK2 combat policy, Q3 BSP, BSE particle math and saber sweep fixtures passed. The BSP fixture initially failed on the debris binding and passed after the cue comparison correction.
- Native Academy exports resolved 12 part emitters on five destructible profiles, 14 wing and nose models and two probe legs. The arena cast refresh yielded 186 directional aliases across 31 animation sets. The first export exposed a split in a hyphenated X-wing path. Preserve that path as one token when reading effect models.
- Vulkan dedicated loopback with one client and zero injected latency or loss passed `tools/tests/jkx_fighter_mp.py`. The client observed the pilot, speed and hull change from 1500 to 1496. The server released the pilot. This exercises the vehicle path without isolating individual destruction effects.
- Remaining live checks for the presentation owner include wing and nose loss, repair and repeat damage, NPC shell overlap and armor exhaustion across visibility changes, and fragment bounce and fade. The arena converter owner needs a custom Outcast breakable with explicit model and sound for remote and separate-instance checks. The Academy MP defense owner should trace the second lined-up victim after dodge and parry with active Seeing and mode 2 Speed.

## X2 equipment checks

X2.1 reviewed 15 outcomes across nine responsibilities. Fourteen advanced at source. See [camera, choices and damage](jkx-presentation-source-inventory.md#x2-saber-feedback), [hand transform](jkx-mission-source-inventory.md#x2-getdown), [mechanical and server NPCs](jkx-npc-source-inventory.md#x2-saber-control) and [deflection and hilt recovery](jkx-jedi-source-inventory.md#x2-deflection-and-recovery).

- LLVM 23.1.7 Release client, dedicated server and module compiled. Staged and linked game DLL SHA-256 matched `7F21FABA98A55FDF5B54AF4BABF5404F281F2271B0DA8AC7516B51E57C72268E`. Native JK2 combat policy, Q3 BSP and saber sweep fixtures passed. The staged character inventory checked 135 roles, 73 meshes and 1,450 compatible animations, including the eight Siege-only class bodies added in 30cbf08b5. All six Jaden families resolved 25 camera poses. The Academy roster fixture checked 53 Jedi profiles and 25 model and skin bindings.
- Refreshed six player definitions and Jaden through the native converter. Both hit-feedback sheets and their three images per title resolved. Full duelist staging detected a different Kyle Sight definition. The profile-only path refreshed voice jobs and declarations, leaving that asset intact. No campaign geometry or lighting changed.
- Muted Vulkan 720p on the secondary display with the isolated charge-light profile, `tools/tests/jkx_classic_runtime.py --q4 <Q4-root> --saber-menu --getdown yavin1b`. Single preview, cancel, dual application and staff reopen passed. Four samples 850 ms apart during BOTH_CIN_1 saw sab_dual_2_model move from (-1418.88, 4481.95, 675.58) to (-1293.57, 4482.26, 641.33). Each had the right-hand joint, visible unlit geometry and 0.0000 measured position and axis errors. Local log `classiccheck1798117129975131500.log`.
- Muted Vulkan 720p listen host and peer passed `tools/tests/jkx_mp_prediction.py --clients 1 --pause-feedback` for both jk2 and jk3. The first Outcast run still lost excess spawn health (107 to 106) during the pause check. Extending warmup from 12 to 27 seconds let the normal bonus expire. Both runs measured 100, 100, 100, 100, 75, 50 and two remote pain events with the same assertions.
- Live SP deflection, stealth and saber droid reactions, Academy MP dual hilt recovery, spectator packet loss and first-person flash appearance still need grouped qualification. These checks do not raise baseline verification scores.

## X3 Force checks

The [arena casting](jkx-force-source-inventory.md#x3-arena-casting-and-counters) and
[Force feedback](jkx-presentation-source-inventory.md#x3-force-feedback) batch covered ten responsibilities.
Outcast SP Speed trails returned to scope after checking the original client.
Twenty variant outcomes advanced. Galak's continuous shield remains partial.

LLVM 23.1.7 Release client, dedicated server and game module built. The linked
`builddir/content/jkx/jkx-game_x64.dll` and staged `.install/jkx/game_x64.dll` shared SHA-256
`C1C4BAD510D4C8F884A1B5E0A156B8D1E3B0876EB858190787DEB8D64F8F9763`.
Fresh resolver checks found no errors in nine translation units. Combat policy, BSP,
material, archive, saber sweep and bot roster checks passed. The six Jaden marker
exports matched byte for byte before refresh. Character validation covered 135 roles,
73 meshes and 1,450 compatible animations. The Classic fixture initially found
missing Academy strings. After supplying 41 entries in each of 11 languages and
rebuilding, all 15 languages resolved 648 Classic and objective keys without fallback.

Muted Vulkan runs used the staged runtime and isolated profiles on the secondary display.

- Initial two-client attempts missed casting during join or match review. After
  committing the loadout, joining free play and allowing warmup, both
  `jkx_mp_prediction.py --clients 2 --trick 2` cases passed with
  `--outcast-seeing` and `--academy-contact --seeing 2` respectively.
  The viewer lost and regained the target. Rank two Sight set a 20-second
  deadline at 80 energy and cancelled after roughly 2.6 seconds. The Classic
  strip had three active samples on Outcast and six on Academy before clearing.
  Maximum baseline usage was 3,086 and 3,173 bits respectively out of 4,096.
- `jkx_gait_cycles.py --x 3840` passed on Kejim Post and Yavin1b with Speed
  trails enabled. Walk cycles changed from 1,296 to 648 ms and 1,200 to 600 ms
  under controlled rank two Speed. These timings verify animation cadence only.

Still check the Galak antenna shield separately from impact ripples, environment
and turbulent UVs, per-vertex distortion and trail appearance, Speed reload,
mounted and immune targets, Jedi/Merc team joins and spectator packet loss.

## X3 Force orders and mastery

Seven responsibilities across eleven applicable variant outcomes. See
[Holocrons](jkx-world-source-inventory.md#x3-holocron-lifecycle),
[orders](jkx-mission-source-inventory.md#x3-scripted-force-orders),
[throw receivers](jkx-force-source-inventory.md#x3-throw-receivers)
and [presentation](jkx-presentation-source-inventory.md#x3-mastery-and-combat-cameras).
The 51 new targets include support for the separately registered Academy rank
setter. The existing D6 possession implementation earns no additional mode credit.

- LLVM 23.1.7 Release. Thirteen fresh resolver diagnostics returned no errors.
  Native combat policy, Raven text, BSP, archive material and saber sweep
  checks passed. The H22 fixture originally assumed an unrestricted Outcast
  allocation panel despite a partial mask. The revised assertions check both
  masked and unrestricted focus traversal. The Galak conversion emitted
  antenna_effect at SG_tag and the two-stage irid_shield material.
- Staged Vulkan tests used the linked and installed module with SHA-256
  `C3B5A3C715A3958CCCFE8955B0E349C9B9923FAF7D00CE49E5D2AC12F5A2C874`
  before a whitespace-only adjustment to Player.cpp. With an isolated muted
  720p profile on the secondary display, `jkx_script_throw.py` measured no
  displacement for Fake Push or cancellation, +22.39 for Push and -46.93 for
  Pull. Yavin1b `jkx_yavin_exit.py` passed both pull and puzzle, including
  the separate switch animation check.
- The first three-client attempt inherited a two-second inactivity timeout
  from an earlier stale-command test. Slot 1 joined at 38,544 ms and returned
  to spectator at 40,672 ms. Reset the isolated server timeout for H26.
  On the retry, `jkx_match_presentation.py --title both --force-presets`
  passed on FFA Raven and FFA2. Both rank-six editors selected light Defender
  and dark Blademaster and returned to the exact original Custom string.
  Each third client followed slot 0, returned to play and reconnected.
  The HUD fixture matched 14 Outcast and eight Academy samples. Changing
  mastery during an open menu and manual first-join prompts remain separate
  from these auto-join checks.
- A final staged-diff indentation change left the vehicle camera block
  fingerprint unchanged in the fresh resolver query. The rebuilt linked
  and staged DLLs matched at SHA-256
  `A4EBE356AE7F1248EBC97A617B19D54C534A1F5E2214FC611E5C8CE62AE1AF65`.
  Pit showed the curved shield during its initial build. Galak's combat
  scan still acquired Kyle after the passive command and reflected repeater
  shots altered health between probes. With Kyle untargetable the original
  and reloaded recharge both showed 999 then 999. Breaking the generator
  yielded 973 then 972. Keep the fixture's health and contact checks separate
  from the appearance check.
  The old grazing position missed with Galak stationary. Sweeps relative to
  SG found two adjacent antenna-only contacts. At (-96, -36, -25) the complete
  `saber_contact_runtime.py --galak-shield` rerun returned 957 then 956
  with only torso_antenna, and 937 then 936 for the separate mixed-contact
  case. The intact shield deflected the thrown saber at 1,000 health.
  Exposure allowed damage. No collision geometry or damage thresholds changed.

Remaining live coverage includes Holocron eviction and fall reset in an enabled
arena, vehicle subject handoff and removal, pending order reload, manual rank
offers and exact visual comparison against retail.

## X4 actor poses

The first X4 binding batch at 4446b0530 and register 90109e4 advanced 18 of 19 source outcomes. JK2SP gained four, JK2MP two, JK3SP four and JK3MP eight. Outcast deferred model loading remains partial pending a native budget signal. See the [presentation inventory](jkx-presentation-source-inventory.md#x4-actor-poses) for its owner and threshold check.

Release and staged game DLL SHA-256 both measured `C3408D535C3974E54A92B34A34E79B84D22872CF91FADC7EBA72E1FE37E61B44`. Fresh warm diagnostics passed for all six affected translation units. Combat policy, Raven text, BSP, saber sweep and archive materials fixtures passed. The register round trip, dashboard rendering and generated batch check passed.

Muted Vulkan checks used the isolated profiles and staged runtime on the secondary monitor.

- `jkx_gait_cycles.py` passed five Kejim Post and six Yavin1b cases. Outcast walk changed from 1296 to 648 ms with Speed. Academy walk changed from 1200 to 600 ms. The Academy mid-stride model replacement and dual and staff runs passed.
- `jkx_mp_prediction.py --outcast-models --appearance-swap` retained hand binding and BOTH_RUN1 start 46928 on the server and both clients. Both peers resolved Tavion and Morgan voices. Largest player baseline was 3094 of 4096 bits.
- `jkx_npc_replication.py --scenario droids` checked seven Academy profiles with an initial and late viewer. The Jedi scenario matched Luke and dual Alora on both clients and observed a shared clash. The successful run had no lock. The launcher now supplies the default Mind Trick argument. The checker accepts frame zero for a held face because Face.inl installs a zero-based frame blend.
- Still needs direct observation of Matrix overlap, mode-three pelvis correction, kick interruption, injury during pause, eye transforms and dome loss through save and re-entry. Replicated model and frame checks alone do not verify these effects.

## X4 mounted poses and holds

Source e73f17def and register 91630ac. Four implementation advances across eleven outcomes, one asset dependency and six partials. The register keeps the previous evidence. Checked generated batches and dashboard round trip. Fresh LLVM 23.1.7 diagnostics, Release build and staged DLL SHA-256 `3947367145314FF089D4051D65829416C67706B54A29F1B04E3FFD2EA1E7CF0F`. Combat policy, BSP materials, archive, Raven text and saber sweep fixtures passed.

- Native capture-bindings and deployable exports refreshed both sets of carried flags and the campaign poses. 55 staged definition files expose BOTH_HANG_IDLE. Isolated muted Vulkan Yavin1b reached Wampa hold attack on the rival (500 to 461 health) and sniff, drop and release against the player. Channel guards have fixture coverage. Check the exact release frame on each rig separately.
- Two-client Academy fighter loopback on Pit observed server boarding and release, both replicas moving and hull damage from 1500 to 1496. This does not qualify every mounted camera or tight overhead clearance.
- Two-client Academy CTF1 exercised respawn, capture scoring, suicide return and lift travel. The later fall assertion failed. The defender reached z -1535.75 alive after teleport to q3_trigger_198. No JKX_FALL event appeared. Trace trigger_hurt touch and StartFallingToDeath before accepting hazard coverage. Flag pixels and Holocron orbits remain unverified.
- Both stationary gun loopbacks at 100 ms latency fired 11 alternating shots with nine replica bind/release pairs each in a diagnostic run delaying the first post-impulse observation from 1800 to 26000 ms. No delay change was committed. The ordinary Outcast run recorded no server Use and its pitched run reported 0.6 degrees twice instead of 15 and a further downward input. Check client input inhibition, spawn angles and command delivery before accepting early mounting or pitch. The shared loopback launcher now tolerates callers without the optional Trick argument.

## X4 actor scale and arena receivers

Implementation e8c6aa3a2, register a7e8250. Reviewed 49 affected block mappings and 182 sharing decisions, added 29 targets. Four of six variant outcomes advanced at source. See [model scaling](jkx-presentation-source-inventory.md#x4-actor-scale-and-arena-receivers) and [grapple reception](jkx-player-source-inventory.md#x4-actor-scale-and-arena-receivers) for dependencies and open checks.

Release LLVM 23.1.7. Linked and staged DLL SHA-256 `B28873D8EFAC057E7AF0FFFC5AA725808A0C19EEA241C56D251B31A269A9C73B`. Fresh diagnostics, staged format, combat policy, saber sweep, Raven text, BSP, archive material fixtures and generated batch check passed. Native exports refreshed nine Outcast declarations, Academy campaign bindings, 40 of 49 arena rigs with victim poses and 18 held models per title. Nine rigs lack the required clips.

Isolated muted 720p Vulkan tests on the secondary monitor used the existing stage.

- `jkx_spawn_flags.py` on Yavin1b measured cranium-to-hand separation on the same Academy rig under both campaign identities. Vertical separation rose from 24.052063 to 36.078125 at 1.5 scale. Hull height remained 64 across six samples including reload. This checks joint positions and collision. It does not establish GPU normal equivalence under nonuniform scale.
- `jkx_npc_replication.py --scenario grapple` used ordinary melee controls on the Pit contact fixture. Both clients including a late joiner saw stormtrooper 40 enter BOTH_PLAYER_PA_1 at 49776 ms and the knockdown at 52720 ms. The server set the 1300 ms hold deadline to 54020 ms. The knee variant and interruption have decision fixtures only.
- `jkx_relic_mp.py` on both Pit overlays with two clients at 100 ms simulated latency passed three authority pickups, owner and observer submissions (held and submitted mask 16513 with suppression ID 1), death drops and cleanup. Pixel appearance of the loose pickup shell remains unverified.

## X4 event dispatch and animation cues

Implementation `6b086825b`, register `6ccec55`. The [presentation](jkx-presentation-source-inventory.md#x4-event-dispatch-and-animation-cues), [player](jkx-player-source-inventory.md#x4-event-dispatch-and-animation-cues) and [NPC](jkx-npc-source-inventory.md#x4-event-dispatch-and-animation-cues) reviews covered 87 affected block mappings, 213 sharing reviews and 51 added targets. Source outcomes advanced by five for JK2SP and four each for JK2MP, JK3SP and JK3MP. The six remaining rig and frame-cue outcomes require unavailable Outcast samples or additional Academy event banks and consumers. Both MP player-event outcomes still require speculative movement correction checks.

LLVM 23.1.7 Release. Linked and staged DLL SHA-256 `167145F281A7296F24E80819DD335A858748D34B3805EAB0227A2BE5089CA056`. Fresh resolver diagnostics, staged format, native combat policy, saber sweep, Raven text, BSP, archive materials, nine specialist job tests and generated batch validation passed. Character inventory checked 135 roles and 1,417 named clips. Native refresh included Kyle's movement voice, Academy animation banks, Jaden's button and console aliases, duelist profiles and 2,509 arena actor files.

Muted 720p Vulkan in isolated profiles on the secondary display, existing `.install` only.

- `jkx_campaign_roll.py` passed nine cases apiece on Pit and Yavin1b. Clear ground, glass, automatic door, nearby combat and landing each emitted one roll event per player. Solid, locked, manual and removed-opponent cases emitted none. Both channels reached the expected rolling or crouching pose and released. The Jaden trace resolved the male profile. These are cue submissions, without audible or female-profile verification.
- `jkx_npc_replication.py --scenario droids` on Academy FFA2 verified seven droids on two clients including late join. Protocol and Imperial protocol matched animation start and spawn generation. This does not verify each sound frame.
- Outcast `jkx_mp_prediction.py --clients 2 --lock taps` matched both clients' lock and releases. Largest baseline used 3,167 of 4,096 bits. Duplicate future-life contacts, zero-gravity contact and timed-use boundaries have fixture coverage only. Visual shadow clipping and cost, voice quality, blink recovery and live timed-use interruption remain unverified.

## X4 damage and corpse cleanup

X4.3 reviewed 25 outcomes across 12 responsibilities. Fifteen advanced at source. Ten remain partial across campaign droid media, Academy health bars and ragdolls, arena shield geometry and copied weapon identity. See [presentation](jkx-presentation-source-inventory.md#x4-damage-and-corpse-cleanup), [Jedi](jkx-jedi-source-inventory.md#x4-damage-and-corpse-cleanup), [NPCs](jkx-npc-source-inventory.md#x4-damage-and-corpse-cleanup) and [modes](jkx-modes-source-inventory.md#x4-damage-and-corpse-cleanup) for owners and checks.

Release game, client and dedicated builds passed. The staged game DLL matched `builddir/content/jkx/jkx-game_x64.dll` at SHA-256 `193DAFA734219CCD2785E3BEF721A009DDF2A537FC680A968176E3319BCE712A`. LLVM 23.1.7 resolver diagnostics reported no errors across 21 translation units. Native combat policy, saber sweep, archive materials, Raven text and RBSP fixtures passed, including burn face winding, lifetime boundaries, corpse clocks, pain classification, team markers and script keys.

Muted Vulkan 720p runs used isolated profiles on the secondary display with the staged JKX runtime.

- `jkx_campaign_damage.py` selected BOTH_DEATH17 on Pit and Yavin1b after lightning. Academy transferred the pose to AF. Both campaigns returned health/armor 94/6, 100/70, 99/9 and 88/6. Outcast MP absorbed 10 and then 11 of 22. Academy MP recorded one right arm injury at the threshold.
- `jkx_academy_movement.py --case speed --case leap_attack` observed the start, airborne and landing clips with rises of 131.3 and 131.5 units. Only the attack case inserted BOTH_FORCELONGLEAP_ATTACK.
- `jkx_npc_replication.py --scenario infantry` confirmed FFA2 stormtrooper, commander and officer poses on two clients and matched all three late-join identities.

Still pending direct live checks of burn contacts and clipping, friendly pain orders, captured retirement, scripted camera interruption, speeder landing, Siege wave suicide and the converted Siege icon override. These runs establish regression evidence only for the paths above.

## X5 dialogue and voice routing

X5.1 reviewed 20 outcomes across 11 responsibilities. Source coverage advanced by 18 (JK2SP 3, JK2MP 2, JK3SP 4, JK3MP 9). This includes existing decisions confirmed by caller review. Academy campaign Jawa flight still lacks the source sample. Academy arena probe patrol needs its actual actor and flight controller. See the [NPC checks](jkx-npc-source-inventory.md#x5-dialogue-and-voice-routing).

LLVM 23.1.7 Release and fresh resolver diagnostics passed. The staged game DLL matched the linked module at SHA-256 `B945F828851BF2CDF86C06117655DC26AB289BA8DC1711AE8683A242F4243239`. Native combat policy, saber sweep, archive materials, Raven text and BSP fixtures passed. Regenerated the Academy arena cast and Outcast voice banks. All nine specialist tests passed after reading model declarations through nested footstep blocks. MP sound declarations and staged Yavin captions passed.

Muted Vulkan at 1280×720 on the secondary display with isolated profiles:

- `jkx_npc_replication.py --scenario mission` ran the Academy arena script on the dedicated server only. Both clients received the literal single prefix, expanded embedded token, localized target and ready marker in order. Each received the positional voice once at (312, −1080, 232) despite moving the owner to x=400. Both entered FFA2 without replay. This checks delivery and localization in English. It does not establish audible mixing.
- Outcast Pit via `duelist_spawn_runtime.py` played Tavion's victory3 at 5264 ms for 2507 ms. Resistance initially sampled 82 energy after regeneration. Holding the fixture regeneration deadline beyond observation preserved the exact 80-energy assertion. Reborn selected gloat (3291 ms) and Tavion confuse (2742 ms) only after protection lifted. Both left owner and effect deadline at zero.

Pending grouped checks include Academy SP script playback, Outcast arena tracking, listen-server echo, off-PVS suppression, other client languages, scripted voice replacement and mid-victory restore. Both Academy arena peers need the updated game module.

## X5 script registration and ordered dispatch

X5.2 reviewed 30 outcomes under 12 responsibilities. Eight advanced on source evidence, two per SP title and four for Academy MP. Outcast MP has no corresponding ICARUS path. The [mission inventory](jkx-mission-source-inventory.md#x5-script-registration-and-ordered-dispatch) separates the remaining 22 partials from runtime checks. Reconciled 87 changed mappings and 234 sharing reviews and added 25 decision targets.

LLVM 23.1.7 Release passed. Fresh resolver diagnostics found no errors in seven translation units. The linked and staged game DLLs matched at SHA-256 `14744E398F0025465F3366512EC82C52E1C5F4303E321C09145D87DD4BA358D3`. Native combat policy, saber sweep, archive materials, Raven text and BSP fixtures passed. The converter checks include program isolation, repeated RUN with an extension alias, duplicate group ordering, navigation joins, timed loop entry, a 1200 count, paired GET and task-local RUN.

Muted 1280×720 Vulkan checks on the secondary display with isolated profiles:

- `jkx_npc_replication.py --scenario mission` initially allocated different slots while transient join entities retired. With a longer settling period both clients observed Luke and the Gonk reuse slot 47 with distinct generations. The removed actor's delayed command never ran. A numeric SET of −3 changed 4 to 1. An unknown text register produced the expected warning and execution continued through the signal, prints and FFA2 travel.
- `jkx_task_restore.py` passed on Pit and Yavin1b after renaming a conflicting fixture local and measuring the world callback from the same tick as spawn. Both preserved the one-shot world owner, nested INSERT and waits, detached workers, replacement cancellation and repeated runner ordering across reload.

The conversion fixtures exercise synthetic programs. Full scene conversion, a live multi-instance tournament restart and arbitrary dynamic callbacks remain unverified. JK2MP was excluded by source scope.

## X5 interrupt skip and resume scenes

X5.3 reviewed 20 outcomes under ten mission IDs. One entered implemented status, Academy SP `mission.camera-zoom.rule`. Keep 19 partials. The [crosswalk](jkx-mission-source-inventory.md#x5-interrupt-skip-and-resume-scenes) separates media, scripting and live-scene requirements. JK2MP has no ICARUS receiver.

LLVM 23.1.7 Release client, dedicated server and unified game build. Linked and staged JKX game DLL SHA-256 `9AB95EBB34F9C89E3C0057501FAD6DA3BBA48C6398B14D44F667093FC0DB04E9`. Fresh warm resolver checks on the ten edited or including translation units reported no errors. Native BSP, archive materials, Raven text, combat policy and saber sweep suites passed.

- The BSP test's `--camera-path FILE.rof` mode linked raw retail tracks through a controlled Academy PATH instruction. Korriban, T1 Sour and Vjun2 produced 450, 306 and 500 samples respectively. The malformed cue, reversed roll, cut, timed and accelerated cases use synthetic data.
- `jkx_task_restore.py` first exposed an Outcast failure after load. The replaced root ended but its joined branch and leaf resumed. Following explicit receiver joins fixed that regression. Unmodified assertions passed in Pit and Yavin1b, including active media, recalled deadlines, detached work and receiver removal.
- `jkx_camera_path.py` on Yavin1b registered 500 synthetic samples synchronously, observed the game-time cursor advance, replaced the track with a move and checked accelerated cue expiry. This checks event transport and lifecycle. Visual lens equivalence, mid-track reload and authored Academy2 skip remain unverified. Both SP runs used isolated profiles and the staged Vulkan client.
- `jkx_npc_replication.py --scenario mission` passed two-client Academy travel from `jk3/pit_mp_replication` to `jk3/ffa2`. World start, notice and exit ran on the server. Both clients received their targeted notices and rejoined play. Compound animation replacement still needs its own live receiver scenario.

## X6 load media and compose text

The first X6.1 pass at 25fdea1dc covered nine responsibilities and 31 active outcomes. [The source comparison](jkx-presentation-source-inventory.md#x6-load-media-and-compose-text) advanced 17 outcomes for dials, proportional labels, center messages, localized tokens and rectangle drawing. Loading, connection progress, scene graphics and audio retain 14 partial outcomes. Native transfer status, later campaign equipment rows, arena rule panels and cold media dependency checks remain open. The register revision is 8202e49.

- LLVM 23.1.7 Release client, dedicated server and unified module compiled. Fresh jkx diagnostics reported no errors. The linked and staged JKX module hashes were both `E8BF249451E5E1D12AAAA5767D567E773A15940561E3ABA8A8F822ABC6EF2718`. Combat policy including X6 center, dial and text fixtures, saber sweep, archive materials, Raven text and BSP tests passed. The three catalog recipes generated successfully. Batch discovery matched the dashboard backlog after regeneration.
- Muted Vulkan sessions used the existing isolated profiles and staged runtime. The Classic gauge test produced nine Pit2 and Yavin1b captures (classiccheck1798133353631388600). Three-client match presentation run 1798133417752440600 passed 17 FFA Raven and 12 FFA2 HUD samples including follow and return, scoreboard dismissal, scaling and Stock switching. This exercises the graphical paths without verifying every warning deadline, alternate language or loading rule.
- The initial Yavin1 capture exposed a physical newline in a quoted language value. After the converter-only escape correction, the rebuilt fixtures passed again. Regenerating Academy presentation and loading Yavin1 produced a centered two-line English message and completed blue bar in the native loading capture. The parser read 2,695 entries without the earlier missing-key or newline warnings and reached the in-game marker. The other map checks preceded this last exporter change.

## X6 overlays and menu data

Second X6.1 pass at 2aaae817e with register b6c31b9. [Source findings](jkx-presentation-source-inventory.md#x6-overlays-and-menu-data) advance ten of sixteen outcomes. The four overlay-order outcomes and both SP server-print outcomes remain partial. The first pass's fourteen partial outcomes remain in the same queue.

- LLVM 23.1.7 Release, fresh warm resolver diagnostics and the native JK2 combat policy, saber sweep, archive materials, BSP and Raven text suites passed. Layer fixtures exercise zero and future starts, exact alpha endpoints, score release, death, warmup and disabling Classic. The linked and staged JKX module have SHA-256 `CAFEB6D70FF2F2C52FA771F12C5EA30762C12BE0E044393B688979A536E321BB`.
- Regenerated both HUD declarations from retail archives through the native converter. The full asset audit exposed missing Outcast labels. Added the matching translated pickup names and prefix for eleven languages and the missing Ysalamiri name for French, Spanish and German. The final package and staged copy have SHA-256 `C7812E615B3EC5CA2FB3C47E7D14479BB0F8F6771D472C719FE01050599CB0AE`. The installed asset test passed all 664 Classic and objective keys in each of 15 languages, both arena font sets, 426 server references and HUD light declarations.
- Isolated Vulkan 720p runs used the existing staged runtime. Three-client run 1798134907943776500 passed FFA Raven (20 samples) and FFA2 (10), including following, scoreboard dismissal, return, scaling and Stock. Those FFA runs preceded the final package additions. They do not exercise flag or Siege lights. Run both flag boards with carried objectives and verify the Academy Siege first-person icon in an active round.
- The initial console probe incorrectly expected the reserved world slot in the ordinary entity range. The corrected prefix query in classiccheck1798135476627756700 reported the authored info_player_start on Pit2 and Yavin1b, both undead transitions and both declaration reloads, with nine captures. The last three language entries were packaged afterward. Check an explicit SET_SCROLLTEXT receiver for wrapping and expiry, simultaneous powers during zoom and follow, and campaign connection messages across restore and transition. Batch generation validation passed. Full campaign qualification remains pending.

## X6 media and session layers

Third load media and compose text pass, c6e8f5650 and 367889f16, register 0309abf. [Source findings](jkx-presentation-source-inventory.md#x6-media-and-session-layers) advance 20 outcome slots across six responsibilities. JK2SP advances four, JK2MP five, JK3SP six and JK3MP five. The generated queue falls from 825 to 805 active outcomes and retains 23 dependency blocks. The next menu batch inherits the X6.1 label.

- LLVM 23.1.7 Release, fresh resolver diagnostics, staged whitespace, five native suites (combat policy, saber sweep, archive materials, Raven text and BSP), Classic asset checks and batch regeneration passed. The staged game DLL matched the linked module at SHA-256 `CFB8EB1CD3594C0DEE222C21628B1E9A6B92AFE278FD5D527234F6E7B370019B`. The stage was built from the working tree at ca30ce36. Both renderer DLLs matched their relinked build outputs.
- Initial Vulkan Yavin1b run x28opening1798136347 hit a fatal unsupported color conversion at EndLevelLoad. The newly requested backtile is grayscale. A client-only rebuild repeated the error with the old renderer. After relinking the renderers, x28opening1798136610 decoded the backtile into the isolated cache, captured the campaign waterfall shot and bar and reached X28_OK. The direct load has no carried equipment. This confirms the crash fix on Vulkan, with no OpenGL gameplay claim.
- Muted 720p Vulkan classiccheck1798136664808785200 ran Pit2 and Yavin1b in the same staged installation. Nine captures showed HUD and scaling, Force, item or weapon selection, and Academy objective and subtitle layers. Check separate carry and restore, cancellation during a real package download, connected rename, and the vote and scope overlaps in the grouped campaign suite.

### Media follow-up

Three-client run 1798136821180759800 passed the original match assertions but logged late Classic materials. The new warning assertion rejected both archived client logs. At 06281858b the second run 1798137516565617000 passed FFA Raven and failed FFA2 on Academy digits. The menu layout and numbered image bank have separate declarations. Follow-up be34f4700 and register 07366ad cover these banks, the active pickup icons and Force symbols.

Final Release module SHA-256 `2CDE72F50AD8EF24EF677A726FA50C24405B461EE8323C9020A355E4732FDF73` matched the linked DLL. Fresh Game_local diagnostics, all five native suites and the regenerated batch check passed. Muted Vulkan 720p classiccheck1798137912892876400 produced nine Pit2 and Yavin1b captures. Three-client run 1798138091997292600 passed FFA Raven and FFA2 with 19 matched samples each. Both checked scoreboard release, scale, Stock switching, follow, return and reconnect. All six client logs contained zero late Classic or reticle material warnings. Other modes and the outstanding combination checks above remain campaign qualification work.

## X6 menu input and lifecycle

[Source findings](jkx-presentation-source-inventory.md#x6-menu-input-and-lifecycle). The eight registered responsibilities cover 32 partial variant outcomes. Reviewed 61 existing target bindings, added 33 and retained the open generic UI scope. The dashboard has no unresolved fingerprints after revision. No score increase is claimed.

- LLVM Release build and fresh resolver diagnostics on the affected translation units. Native combat policy including three new menu fixtures, saber sweep, archive materials, Raven text and BSP checks passed. The linked and staged JKX module SHA-256 is `8B3F03E2E79AE3738E30C4D6D31F65C6D9FE77C7DFD11606313D4FFB5AE92B38`.
- Native Academy selection import supplied all 15 tier actions, four weapon launch branches and 30 label endpoints. Asset checks covered 513 menu materials, 14 animated planets and 144 strings per retail language including SECRETAREAS_OF. The previous staging had only 143 strings. Verified 21 briefings per supported language.
- Vulkan on Arc B580, muted isolated 720p. The pointer fixture initially rejected the script redirect. After restoring the pending choice contract it reached Help dismissal, the unavailable t1_sour rejection, rank checks, loadout restoration on Yavin1b, objective carry, tier two pages 7/8/1 and SELECTION_DONE. This exercises the redirect fixture, not a later campaign map.
- Cold backtile retry x28opening1798138834. The 19:22 fatal log predates the 19:23 Vulkan relink. Moved just the isolated backtile cache entry aside. The staged renderer matched the link output and reproduced the original successful bimage hash, loaded Yavin1 and Yavin1b, printed X31_OK and exited. This check preceded the menu DLL rebuild.
- Pending grouped qualification covers Outcast and Academy datapad input, campaign keyboard and reward cancellation, arena Force submission versus Cancel, spectator rendering, communication shortcuts and interrupted hilt transitions. Keep these separate from the source findings.

## X6 menu capture and conditions

[Decision evidence](jkx-presentation-source-inventory.md#x6-menu-capture-and-conditions). The register now includes 32 additional bindings and 41 reviewed targets. Thirteen variant outcomes have more specific source evidence. None of the eight broad menu responsibilities meets all retail requirements yet.

- LLVM 23.1.7 Release. Fresh resolver checks, incremental client and dedicated builds, JKX pack, linked and staged module SHA-256 `CA2A561E4902A6E316B71701CDB16D613633615F974929001B45939D7F422A8C`. Combat policy including menu capture, visibility, tutorial stack and Siege controls, saber sweep, archive materials, Raven text and BSP fixtures passed.
- Retained input tests exercise held-key release, suppression of new presses, direct buttons, focus reset and fresh input after release. Updated the native driver harness for synchronous commands and the production menu key entry point. Its Windows and POSIX models passed 16,741 checks each and the pump/fatal checks passed 71. These are isolated driver models.
- Native conversion and asset checks passed for 45 completion conditions, 12 weapon story rows and three representative portrait assignments, both Siege icons, 86 Siege labels per original language, 670 Classic and objective keys in each of 15 languages, and 21 briefings per language. The Outcast strip carries the descriptions and existing holdable names. No double definition of either name.
- Muted Vulkan on Arc B580, windowed 720p in the isolated profile. Yavin1b campaign selection passed with pointer and keyboard. Both opened Force and Weapons Help twice and restored the correct parent. The pointer explicitly reopened Weapons Help, then reached tier two. Keyboard reached the tier completion summary. Both rejected missing maps, restored the redirected loadout and verified rank and objective carry.
- Still due at grouped qualification are Outcast owned-item cycling, Academy reward re-entry after save/load, arena focus changes during active combat, and live Siege class actions including refusal while queued. No stock map was run.

## X6 menu event scripts

Implementation af2fe4930 and register 22f106f. [Control and script evidence](jkx-presentation-source-inventory.md#x6-menu-event-scripts). The register review refreshed 41 existing target bindings and added 29. Fifteen variant outcomes gained block evidence. All 32 outcomes in this group remain partial. The batch generator still reports 399 responsibilities, 805 open, missing or partial outcomes in 42 batches and 23 dependency-blocked outcomes.

- LLVM 23.1.7 Release, fresh warm resolver diagnostics and staged whitespace checks passed. The linked and staged JKX module SHA-256 was `9c8ff50abc016a6197ce722107f960af90bfb705166622d271e140164c26c5ee`. The client and game were built from the staged sources before committing, with 4c48c716 as the version stamp.
- The combat policy fixture includes page cursor, availability, tier focus order, ammo validation, cue, notification and Siege hit tests. It passed alongside saber sweep, Q3 archive materials, Raven text and BSP fixtures. Native conversion and asset checks passed with 112 Academy HUD labels per retail language, nine additional strings in each of eleven supplemental languages, eleven weapon choices, ten distinct selection files, 15 mission responses and 21 briefings in each language.
- The isolated Vulkan pointer sequence on Yavin1b reached pages 8/1/5/6/2/3/2/3/4/3/4, rejected missing destinations and then used fixture redirection to verify a successful restore. The log recorded story 1, weapons 8718, Heal 1 and power cell 300. Rank changes, objective restoration and mission commit passed. This does not certify playback quality, every power rank, the absent interlude map or the unavailable Help cue.
- Keyboard input passed the same sequence, rejection and restore checks. Three-client Vulkan runs with `jkx_match_presentation.py --title both --force-presets` passed on jk2/ffa_raven and jk3/ffa2. Both recorded the rank-six custom, Defender, Blademaster and restored custom drafts in order. The observer went from local client 2 to following 0, back to 2 and through reconnect. The harness matched 20 Outcast and 14 Academy HUD samples and checked the scoreboard, scale and Stock captures. Evidence directories use stamp 1798142233399990300 under `.tmp/h26mp/`.
- These runs used the staged runtime, isolated profiles, muted 720p windows and Vulkan. Siege pointer geometry, the two SP cursor policies and allocation notice conditions have deterministic checks. Live Siege pointer behavior, both full SP datapad sessions, playback timing and the parent arena setup screen remain unverified. Dashboard render, register round trip, generated batch validation and roadmap contract passed.

## X6 menu layout and visibility

The [source comparison](jkx-presentation-source-inventory.md#x6-menu-layout-and-visibility) covers 24 variant outcomes. The register keeps 20 partial and four missing. No cinematic playback credit is assigned for animated materials or static portraits.

- Release build and staged game DLL matched SHA-256 `7075AC8CB0E49CD4FFF9F5E2DA1870E66351DCAF01E56122A7A0C0D0ED500E92`. The staged Vulkan renderer also matched its linked module. The earlier 19:22 grayscale conversion failure preceded the Vulkan relink.
- Native combat policy, saber sweep, Q3 archive, BSP and Raven text fixtures passed. The native imports found 44 Outcast and 45 Academy player controls, with 84 and 141 portrait choices respectively. The language and asset checks covered 15 languages, 513 campaign materials and 14 animated planets.
- Muted 720p Vulkan in the staged runtime passed Yavin1b pointer and keyboard checks. Both traversed pages 8, 1, 5, 6, 2, 3, 2, 3, 4, 3, 4 without another image conversion error. This exercised Academy campaign pages. Outcast SP received a source review only.
- FFA Raven and FFA2 runs `h26_jk2_1798143957837411300` and `h26_jk3_1798143957837411300` used three clients each. On the third client, Apply opened player configuration once with seven active controls and focus on setcolor. Clicking the displayed Force control closed setup once. Captures show the six-slot Outcast strip and eighteen-slot Academy grid with the selected portrait highlighted. These checks do not qualify name editing, custom body setup, drag scrolling or preview movies.
- Both multiplayer sessions passed Force preset restoration, scoreboard return, spectator follow, return to play and reconnect. The harness matched 20 Outcast and 13 Academy HUD samples.

## X6 character and control editing

The [decision comparison](jkx-presentation-source-inventory.md#x6-character-and-control-editing) covers the 30 outcomes selected before regrouping. Thirteen received additional decision evidence. The review retained partial or missing status for the broader outcomes. Thirty-one existing target reviews were updated and 28 targets added. The wider game CVar tables, settings options and preview contracts were checked separately from player controls.

- LLVM Release linked and installed the game DLL with SHA-256 `6BB4BD9702FEFB752D2CC3A162666F2C75288A317C3664BA8BEE6EB33D45ADA9` matching builddir/content/jkx. The native combat policy, saber sweep, Q3 archive, BSP and Raven text suites passed. Fresh resolver diagnostics passed on the compiled translation units. The SDL implementation fragment alone lacked Windows GL type declarations. Its actual Windows owner win_sdl3.cpp compiled and returned clean diagnostics.
- Native character refresh published twelve checked files for six families. The icon-qualified counts are 3/7/4 for Human male heads, torsos and legs, 8/6/4 for Twi'lek and 3/6/4 for each other family. Those yield 564 combinations before tint. The staged Vulkan Yavin1b run checked species resets, Twi'lek head_b4, torso_f1, lower_d1 and tint 62/155/255, rejection of out-of-range choices, explicit iconless options, switching through all six families and restoring the saved character.
- Five direct Force command mappings passed native checks. Live casting and interruption through physical bindings in both campaigns and arenas remain in the grouped input qualification. These menu tests submit the same game commands as Session and do not simulate OS keyboard layout, clipboard or IME input.
- Muted 720p Vulkan, three clients per dedicated server, runs `h26_jk2_1798145105608648100` and `h26_jk3_1798145105608648100`. Both player pages opened with eight controls and name focus. The arrow changed Outcast's first portrait from 5 to 6 with selection 10, and Academy's to 6 with selection 16. The edited capture showed H26_2Q and the console reported the same userinfo after commit. Both passed Force preset restore, scoreboard return, spectator follow and reconnect. Rechecking both traces with the stricter post-open scroll assertion passed. Academy's name help text crowds the lower action bar at 720p. Check its baseline and long localized descriptions under menu-text.

## X6 settings and text

The X6.4 selection covered 20 outcomes before regrouping. Seven advanced on source evidence, four native bounded slider outcomes and three OpenJK menu capture preferences. Native retained interaction, settings transaction and exact settings tests passed. Release combat policy, saber sweep, archive materials, Raven text and BSP fixtures passed. The staged game matched the linked DLL at SHA-256 `A7AE961DFEE606349A413A3C0857E09277335FA42871E4C66E6E93C1BCC63215`. These checks do not qualify complete menu pages or promote baseline runtime coverage.

Vulkan 1280×720, muted secondary display, isolated charge-light profile. Pit captured PNG, TGA and two JPEG files with menu preferences png, tga, jpg and JPEG respectively. Native screenshot format remained 0. Both Academy keyboard and pointer paths visited pages 8, 1, 5, 6, 2, 3, 2, 3, 4, 3 and 4. Briefing wheel, page, Home and End reached rows 1, 4, 0, 4, 3 and 0 with a maximum of 4. Classic assets and both native arena font exports passed.

The 19:22:05 fatal log on December 24 reproduced the earlier grayscale failure before the renderer relink. For a direct regression check, set aside the isolated backtile cache entry and replayed the same Classic Yavin1b loading capture with the staged Vulkan renderer (SHA-256 `36FBA90673F13A4F22DFF6D044CCECE69522303AB83F7CCB1B21DE3D44D47817`). Run x28x36cold1798146657 decoded backtile.jpg in 12 ms, regenerated identical bytes, loaded 1,007 images and reached X28_OK. Restored the prior isolated cache entry. No second decoder change required.

Three-client Vulkan loopback runs h26_jk2_1798146656623106000 on FFA Raven and h26_jk3_1798146656623106000 on FFA2 matched 21 and 10 HUD samples respectively. Both passed Force drafts, setup focus, scoreboard recovery, HUD scaling and Stock switching. Visual review of edited.png in each run confirmed name help clear of both actions at 720p. General font coverage and all localized layout permutations remain unverified. The server change policy was fixture-tested only.

## X6 campaign completion and libraries

Register e495bd9, implementation 88b9a93e7. Twelve of 16 outcomes advanced on source evidence. Four stay partial in the [campaign and browser comparison](jkx-presentation-source-inventory.md#x6-campaign-completion-and-libraries) and [mission comparison](jkx-mission-source-inventory.md#x6-campaign-completion-and-libraries). Regrouping leaves 391 responsibilities and 786 partial, missing or open outcomes, plus 23 dependency-blocked outcomes. No baseline runtime status changes.

Release game SHA-256 `97D7ED930D6D42F1D932DA9D00C983DD72BE8A3A71D1F2E9F07C47BB47133C23` matched the linked module. Fresh resolver diagnostics found no errors. Combat policy, saber sweep, archive materials, Raven text, BSP, demo playback contracts and retained UI gate passed. The retained harness now checks that an invalid mod selection clears the details and a stale load command does nothing. Native conversion exported the 171-frame, 30 Hz Outcast closing RoQ with 127 audio chunks. Re-export changed only its three declaration containers alongside the new movie. The opening media and maps stayed intact.

Staged Vulkan, isolated profiles, muted 720p. The accelerated credits fixture ran both full rolls. On Pit, credits-jk2-1798147991251118800 started outcast once and completed after 5702 ms with game time fixed at 281952 before map shutdown. On Yavin1b, credits-jk3-1798148091983106800 selected credits_light and disconnected with no movie request. These checks cover handoff, not audio quality, the dark ending or scripted finale skip. Yavin1b pointer selection passed story through weapons and Back, including briefing rows 1, 4, 0, 4, 3 and 0. No late projectile was injected during the debrief.

Three-client loopback h26_jk2_1798148233132754700 on FFA Raven matched 20 HUD samples and h26_jk3_1798148233132754700 on FFA2 matched 18. Both passed player setup, Force drafts, scoreboard recovery, HUD scaling and Stock switching. Scripted scaling and late-join replay, nested recording playback and consecutive interactive saves still require targeted live qualification. Use matching Academy MP builds for the new reliable event.

## X6 failure and scale

Reviewed presentation.campaign-result in both campaigns, mission.failure in JK3SP and mission.crystal-property in JK3MP. The resolver refreshed 36 changed targets and bound 15 new targets. The batch comparison had no unresolved target status. Fresh diagnostics for 16 translation-unit checks found no errors. LLVM 23.1.7 Release built both renderers, the client, dedicated server and unified module. The linked and staged JKX DLL SHA-256 was `86CA5A25A3F90F73F84C4C34A5DC9B27E9E1B6451039DB9BB24ACE0916777F06`. Combat policy, saber sweep, archive materials, Raven text and native BSP fixtures passed, as did the retained UI gate. X6ResultTest, X6FailureTest and X6PropTest cover the result layout and timing, inherited reason mapping and static scale policy respectively.

The first Yavin1b run selected the correct IDs but displayed missing strings. The first Pit fixture lacked the map script's event declaration. Added the fifteen language tables to jkx.pk4 and declared the fixture event. The corrected package matches the build output (SHA-256 `A8895F980FF2A7F60ABC0F4B23461110DE3510B624A55FEC6B8AE4360A0884CD`). The 165 new entries passed the language check. The Chinese and Japanese fonts include the new glyphs. Fourteen unrelated Korean glyph omissions remain outside this menu.

The first readable captures (failure_jk2_1798149856691199400 and failure_jk3_1798149875174406600) still showed white glyphs. After the [atlas correction](jkx-presentation-source-inventory.md#x6-glyph-color) the converter rebuilt with no resolver errors and the BSP suite passed. Publishing the native arena-text task from isolated profiles verified all 89 Outcast and 204 Academy receipt hashes. Classic assets checked all seven font stages and 769 Classic and objective keys in each of 15 languages. No map recompilation.

With the matching staged module, muted 1280×720 Vulkan on the secondary screen and the isolated charge-light profile, jkx_campaign_failure.py on Pit (failure_jk2_1798150359819105700) showed Jan's red failure cause and cyan restart instruction. Yavin1b (failure_jk3_1798150394450582200) selected Jan then Lando without forcing failure, replaced both with the Warden, wrapped focus to New Mission, ignored cancel and entered the second tier. The injected heal level went from two to one. The final image showed the red banner, gold actions and focused fourth row. This uses a controlled failure and tier number, not a played-through loss. The separate campaign selection pointer test exercised eleven page states and the briefing scroll limits.

The checkpoint, quickload and browser return still need a session with real saves. Also check a live static prop and mover secondary through late join and reset. The presenter and scale arithmetic fixtures do not demonstrate those network events.

Three-client Vulkan jkx_match_presentation.py runs with --title both --force-presets --player-setup passed before (1798149579724644200) and after (1798150442597263800) the atlas fix. The final runs matched 18 HUD samples on jk2/ffa_raven and 11 on jk3/ffa2, with spectator ownership, scoreboard return, HUD scaling, Stock switching, Force drafts and player-setup focus. The arena-text review refreshed one additional binding without changing the registered outcomes. Both batch checks and the roadmap contract passed. The generated queue has 782 outstanding outcomes across 388 responsibilities and 41 batches, with 23 additional blocked outcomes.

## X7 server and match setup

Implementation 577ffa895, register b75f2e2. The 24 variant outcomes in Join and configure a server include five new implementation results, 18 partial results and one terrain dependency. Review the [browser and host](jkx-presentation-source-inventory.md#x7-server-and-match-setup), [rotation and voting](jkx-modes-source-inventory.md#x7-server-and-match-setup) and [automatic trails](jkx-bots-source-inventory.md#x7-server-and-match-setup) separately. Forty prior bindings were reviewed and 34 added. Batch regeneration and --check-batches passed.

LLVM 23.1.7 Release, fresh warm resolver diagnostics including corrected Session_menu.cpp v12, staged and linked game DLL SHA-256 E3065BE0651FF4A3AC5C6C7F88E60B43C6E152486F41D1D9216AB9F858E14915. Passed jk2-combat-policy, jkx-saber-sweep, q3-archive --materials, q3-raven-text, q3-bsp and ui_retained_gate.py. The initial headless server_browser_contract.py check lacked a menu to publish the refresh timestamp. The corrected GUI-backed fixture passed. The native arena-text refresh installed 19 Outcast and 23 Academy previews. jkx_classic_assets.py passed.

Staged muted Vulkan 1280×720 on the secondary display with isolated prediction profiles. Three-client jkx_match_presentation.py --title both --force-presets --player-setup matched 18 samples on jk2/ffa_raven and 12 on jk3/ffa2, including HUD recovery after scoreboard, scale and Stock selection. Both checked Force drafts and player-setup focus. Local evidence under .tmp/h26mp/h26_jk2_1798152040544924100 and h26_jk3_1798152040544924100. No color-conversion fatal reproduced during these loads. This does not cover every image or establish a decoder correction.

Dedicated jkx_mp_bots.py --quick-bots --seconds 25 passed on both FFA maps. With three seats, two blue rows, an open first red slot and a fourth out-of-range bot, the servers admitted Desann and Reborn, then Alora and Galak Fyarr at skill 3. This exercises the spawn command and roster. Still check a graphical listen-host launch across a module switch, preview appearance, real password cancellation, delayed vote execution, Power Duel rotation, per-source refresh history and the Academy campaign voice override on save and restore.

## X7 commands and announcements

The X7.2 review covered 24 outcomes across 11 responsibilities. The implementation and review changed 92 existing block targets and added 16 bindings. Nineteen outcomes now have source support. Five remain partial. Check campaign dynamic configuration and level-shot producers in both titles, two successive attackers during a private reply with latency and a followed subject in both arenas, and Outcast flag orders once Capture the Ysalamiri is available.

LLVM 23.1.7 Release and fresh JKX resolver diagnostics passed. The staged game module matched the linked DLL at SHA-256 `3F7C9157AA9F4DD1B46136D4F2F50F6477D3B970AFA83DBFA7C73F49A1BE3DCA`. The combat policy fixture includes X7 commands, orders and announcer timing, private team tally validation, chat wrapping and carrier range checks. It passed alongside saber sweep, archive materials, Raven text and BSP fixtures. These checks do not establish audible playback or remote visibility.

The native Academy arena text refresh and Classic asset checks passed, including the 15-language HUD key inventory. The staged Vulkan three-client runs on FFA Raven and FFA2 passed `jkx_match_presentation.py --title both --force-presets --player-setup` (local run 1798153476715586800). Both titles also passed `--title both --team-ballot` in Team DM (1798153735592347500). All sessions used isolated profiles, muted 720p clients and a dedicated server. The final log assertions were replayed against all six client logs.

Both red clients received the nomination, private chat and passing ballot. Blue received none. Only Outcast announced Voter2 as the new leader. The teammate captures showed the candidate and a 1–0 tally with 27 and 28 seconds remaining respectively. The blue captures had no ballot. The Outcast message was hard to read over a dark wall. Compare the Classic chat painter's treatment of native ^0 and ^c683 colour escapes against the Academy text path before altering the palette. Side changes during voting, Master transfer outside PVS, reward speech timing and auditory checks remain outside this live sample.

## X7 follow scores and rotation

X7.3 reviewed 26 outcomes in 13 responsibilities. It advanced 16, retaining seven partial outcomes, two missing winner notices and one blocked Outcast skirmish record. The register review covered 59 changed targets and 22 new bindings. The resolver could not uniquely locate the nested flag and optional graph branches after the HUD changed. Both were explicitly rebound to their matching condition in DrawMatch. The single-player paths have no arena consumers.

The LLVM 23.1.7 Release build, fresh resolver diagnostics, combat policy (including X7 modes, board, summary and obituary method round trips), saber sweep, archive materials, BSP and Raven text checks passed. The staged and linked game DLLs matched at SHA-256 `42C0CFE40B2F31B6111CACF99F5A67BA8B8FF29BD68BE9173155B693AFF5187F`. The round trip checks preserve the base scoring method for all 119 combinations of seven causes and seventeen methods. They do not prove each damage declaration occurs in a live match.

In the initial impaired run (1798154730913639400), FFA Raven passed. The Academy observer returned to play and reconnected but one dropped packet did not produce a visible red column in the three sampled frames. The Outcast follow screenshot also showed a collision between the portrait and connection figures. Moved the figures beside the graph, rebuilt, and repeated the same five fixtures and fresh HUD diagnostics. Final linked and staged SHA-256 `1DF6A6EDF47349E7119066939260A8DD276380CC5B707A81BA078EEC0BA190C6`. The impairment test now takes six additional samples 800 ms apart and still requires a full-height red column.

Final Vulkan checks used muted 1280×720 clients on the secondary screen and the existing isolated prediction profiles. Three clients played DM, the third followed the first, returned via free spectator and rejoined. The observer had 100 ms delay, 20 ms jitter and 5% drop enabled. FFA Raven (1798155378032960500) passed with 28 matching HUD samples and five drops in 105 inbound packets at the first network report. The initial FFA2 report in that run saw no inbound losses in 49 packets although the follow capture later showed loss. The harness now includes the follow and returned images and a second report before disabling impairment. Rechecking the Outcast logs and images passed. FFA2 (1798155801113647700) passed with 20 matching samples, four drops in 81 inbound packets and red columns in both follow and return. Manual review confirmed the connection figures cleared the portrait in both titles. Team DM private voting, team chat and title-specific promotion passed in both games (1798155680563745000).

Still check late-join winner retention, team report expiry across visibility changes, throttled snapshots, projectile variant attribution, individual Saga and Siege start pools, Duel and Power Duel role changes and scoring during objective transactions. These arena sessions do not qualify those paths or award a baseline pass to every source outcome.

## X7 flags and objectives

The source pass in 578bfea97 with register 8461ee7 reviewed 16 outcomes across 12 responsibilities. Nine advanced to implemented and seven remain partial. The batch queue moved from 740 to 731. This counts source decisions, including the Academy marker path, independently of live checks.

Release compilation used LLVM 23.1.7. The staged and linked game modules both hashed to `58052D8BFD824F9F7EEABCB25DE9319D7BAD43051C7B9CA789AA40C25F89E5D6` (SHA-256). Fresh resolver diagnostics, staged formatting, whitespace, the generated batch check and the native combat policy, saber sweep, archive materials, Raven text and RBSP fixtures passed. X7 fixtures covered flag projection, named and unnamed returns, Saga audience routing, class ownership, splash filtering, pain timing, return deadlines and independent radar marker export. The source and runtime gates are separate.

The final Release build matched SHA-256 `80217CED839BB7EEE9F2B23A4E84CF2AED3E5DCC4ECCF921AE22A9314BD0A0D2` at builddir/content/jkx/jkx-game_x64.dll and .install/jkx/game_x64.dll. The five native fixtures above passed again. Seven receipt checks, three arena publication checks and the Classic asset checks across 15 languages passed. Automated gameplay used muted Vulkan, 1280×720, the secondary monitor, isolated writable profiles and the staged executables.

**Korriban.** The previous one-client probe never left warmup. Both converter test steps now use a listen server and one remote client on opposing teams, without bots. The compiled conversion under prediction/compile supplied 94 Siege starts, 63 initially disabled. Both clients loaded all 23 individual chunk and return effect declarations with zero missing chunk warnings. The earlier bundle registered only its first graph. Visual checks of individual effects remain separate.

The direct activation fixture exercised all three groups without scoring. The objective fixture rejected a Bryar hit at the first gate, required the last point of 1,500 saber damage, completed objectives 1–4, counted down 2, 1, 0 and revealed objective 5. The immediate gate cleared at 16,832 ms. The delayed gate cleared at 28,768 ms after breaking at 23,760 ms. Both were hidden and non-solid. The original run found an opposing player occupying the third group's footprint. Moving that client back to its first spawn before counting free starts confirmed the full 16 choices. The two tests used controlled commands, with logs in `.tmp/x42d-siege-objectives.log` and `.tmp/x42d-siege-starts.log`. They do not establish end-to-end match completion or timed item-return visuals.

**Academy CTF1.** The previous four-client run reached the lift but never started the fall deadline. The older conversion lacked the negative damage key. The native refresh now checks both hazard fields, binary platforms, the two 70% flag meshes, 10 named movers, 18 trigger connections and 45 starts. The one-bounce grid at maximum surface light detail yielded 7,215 valid probes out of 7,215. The old publisher refused to retire the two unscaled meshes. After rollback, `convert_jk3_arena.py --map ctf1 republish` with the original retail paths checked the completed native receipts and reused the bake. All 1,880 installed files matched their hashes, including both unscaled originals and both scaled world models. Four publication fixtures passed, including rollback on a failed retry.

The final dedicated-server run with `jkx_mp_prediction.py --academy-spawn ctf1 --clients 4 --ctf-hud` passed. Each client used the correct initial and reinforcement groups, restored loadout and displayed a replicated death pose. The two tinted team rows yielded 1,680 and 1,670 sampled pixels and the stolen flag 1,386. Capture and support scores ended at 109 and 24. Suicide returned flag 2. Lift height ranged from 64.25 to 375.75. Slot 1 life 5 started falling at 177,472 ms and died at 180,480 ms, returning flag 144 after 3,008 ms. See local log `.tmp/x42ctf4.log`. Outcast Saga remains fixture-only. The [six platform light bindings](jkx-world-source-inventory.md#x7-arena-debris-declarations) need environmental follow-up.

## X8 scripted actor placement

This pass covered 23 outcomes across 11 responsibilities. Twelve reached source implementation, ten remain partial and one requires multiplayer protocol work. See the [mission checks](jkx-mission-source-inventory.md#x8-scripted-actor-placement) and [NPC checks](jkx-npc-source-inventory.md#x8-scripted-actor-placement). Existing references and gameplay results remain historical.

* LLVM 23.1.7 Release, unified JKX game, client, dedicated server and renderers. The linked and staged game DLLs both hashed to `341289C363313863B9575E4363DC820B3A7CDAB31686B8CD5C72710D638CC2BE` (SHA-256). Fresh resolver diagnostics found no errors in 14 translation units. Two trigger bindings were re-resolved after removing the unused flags argument. The review covered 138 changed blocks and 350 sharing endpoints, with 25 additional target bindings.
* Native combat policy, saber sweep, archive materials, Raven text and RBSP fixtures passed. The added cases cover campaign actor dimensions and guards, server counts and aliases, forced march, infantry profile and launcher rules, protected trigger teams, tied and changed Siege control, and selective trigger export. These are decision and conversion checks.
* Pending grouped Vulkan checks for X8 include occupied teleports and save restoration, undying and linked callbacks, named removal, launcher safety and gun visibility, the two-client Siege delivery and delayed ownership sequence, and script changes across retries. The remote player visibility and collision case needs a protocol owner and a per-life receiver before prediction and late-join qualification. No multiplayer packet or campaign save fields changed.
* The hidden Vulkan `stage_academy_specialists.py arena-actors` run used the isolated converter scratch profile. It published 3,456 files into the existing runtime. The generated arena declaration contains the StormPilot model and actor, and all 99 StormPilot paths matched their SHA-256 receipts. This verifies asset publication only.

## X8 navigation and orders

Source commit `52555624e`, register `68c6a42`. Of 24 actionable outcomes, 15 advanced at source (three JK2SP, four JK3SP, eight JK3MP). JK2MP has no matching NPC behavior receiver. Keep the nine remaining outcomes in scope. This pass did not change save or network layouts.

* LLVM 23.1.7 Release built the unified game, both renderers, client, dedicated server and native fixtures. Fresh resolver diagnostics found no errors in the 11 checked translation units. The block review covered 186 changed mappings and 573 sharing checks. The generated batch check passed at 703 actionable and 26 dependency-blocked outcomes.
* Combat policy, saber sweep, archive materials, Raven text and RBSP fixtures passed. The new cases exercise stance and script flags, actor input, guide focus, clip eligibility, patrol and protection rules, paused push time, server warning-only commands and behavior slots.
* The isolated Vulkan arena actor conversion published 3,456 files. The staged arena NPC declaration contains 41 bindings apiece for BOTH_CROUCH1, BOTH_INAIR1 and BOTH_LAND1. This verifies asset availability only.
* The linked `builddir/content/jkx/jkx-game_x64.dll` and staged `.install/jkx/game_x64.dll` matched SHA-256 `E2BAA669053A41A6B58C7A3987C6E1128843536B38A6AEB49BC5DB7CBF844EE9`. Both runs loaded the staged module. Run `tools/tests/jkx_task_restore.py` with each of `--title jk3` and `--title jk2`, the retail Q4 path, Vulkan, screen 1 and 1280×720. The muted charge-light profile on Arc B580 passed both Yavin1b and Pit. See `task_restore_jk3.log` and `task_restore_jk2.log` in its JKX logs.
* Yavin1b recorded start and join on serial 1 before restoration, then arrival, middle and outer continuation on serial 1 exactly once. This exercises a controlled noclip order and two nested inserts, without claiming normal route traversal. Both titles completed the existing runner, parameter, task cancellation, media and delayed callback assertions.
* Keep the X8 grouped gates for Kejim stance, jump and landing, Academy locked targets, guide replacement and combat, server protection and remote clip transitions. The animation owner needs plant measurements, the flight owner needs direct command playback and the missing arena flyer roles, and the flee owner needs armed and unarmed retreat checks. Preserve the documented OpenJK push exclusion and check two real clients against an NPC blocker after pause.

## X8 investigate and form squads

* [Source review](jkx-npc-source-inventory.md#x8-investigate-and-form-squads) covers 13 Academy server outcomes. Twelve have source implementations. The sniper and grenadier danger callers remain partial pending the specialist dispatch pass. No campaign or Outcast MP outcome changes.
* LLVM 23.1.7 Release built the game, client, dedicated server and renderers. Eleven translation units returned fresh diagnostics without errors. The linked and staged game DLLs matched SHA-256 `4A31E6E00C196EAC2C84AF476E9481C38931747224F96C12437EADAEEA02805D`.
* The combat policy test with all three X83 fixture groups, saber sweep, Q3 BSP, archive materials and Raven text tests passed. These checks cover isolated decisions and conversion. Live qualification remains pending.
* At the X8 boundary, use Vulkan and `d_predictionLog 1` to compare JKX_SQUAD, JKX_SQUAD_ORDER and JKX_SQUAD_LOSS. Check wake callbacks, personal versus group sight, scout arrival, blocked transfers, commander loss with and without a lieutenant, and lone retreat before timer expiry. Repeat across pause, forced march and slot reuse. Recheck campaign investigation offsets and reservation release.

## X8 choose cover and engage

* [Source review](jkx-npc-source-inventory.md#x8-choose-cover-and-engage) covers one Academy campaign and twelve Academy server outcomes. The server hunt remains partial. The Galak Mech attack owner must supply the authored lob velocity before checking pursuit outside the target's PVS.
* LLVM 23.1.7 Release and fresh resolver diagnostics for eleven translation units passed. The staged and linked game DLLs have SHA-256 `5CE6DADA1D0E21BC933D49C8969585B78CA7C56E4F6C6BB62C377B91E868D079`.
* Combat policy with the four X84 fixture groups, saber sweep, Q3 BSP, archive materials and Raven text passed. These cover hearing, cover, surrender, firing and capture orders at decision or converter level.
* Pending grouped Vulkan checks include a leaning campaign target behind glass, a suppressed server squad losing its officer, capture orders under fire and a disarmed soldier reaching a dropped weapon or surrendering after a failed escape. Check remote item visibility separately from server pickup acceptance.

## X8 aim equip and fire

* [NPC timing and attack admission](jkx-npc-source-inventory.md#x8-aim-equip-and-fire) and [campaign orders](jkx-mission-source-inventory.md#x8-aim-equip-and-fire) cover 19 outcomes. Fifteen have source implementations. The two campaign equipment rows still depend on mounted weapon owners. The Academy server needs NPC emplacement control and the thermal and baton windup producers. Outcast multiplayer has no campaign NPC command receiver.
* LLVM 23.1.7 Release and fresh resolver diagnostics on ten translation units passed. Linked and staged game DLL SHA-256 `16C05A1F5C22BAAAD9E993D41AC22C8E34F3965FFF64F8E7DB0D26FB60BCB56A`. The combat policy test includes four X85 groups covering campaign aim and protected targets, dual-pistol eligibility and spacing, Academy server sight and fire decisions and shared beast contact boundaries. Saber sweep, Q3 archive materials, Raven text and native BSP fixtures passed.
* The staged Vulkan client ran the native Academy duelists export in the isolated charge-light profile. No campaign map was rebuilt. The offline roster check in `tools/tests/jkx_academy_jedi.py` passed for 30 infantry, four civilians, 13 droids and 53 Jedi with 25 Jedi model and skin bindings. It checks both commando hang joints, the dual torso clip and its attack frame.
* Pending grouped Vulkan checks include Rosh's weapon and charge after load, the first and last commando muzzle and rejected shots, Galak and Boba primary callbacks, a server squad firing past an ally and a weak pane, a search transition and beast contact while holding a victim. Keep the timing probes separate from the roster check.

## X8 patrol and reposition specialists

* Source review at `8a728469f`, register `248a085`. Six JK3MP patrol, pursuit, obstruction and tactical dispatch outcomes and two JK3SP assassin shield outcomes closed. The shared predicates retain campaign behavior. JK2MP has no equivalent specialist NPC dispatch. The dashboard reported zero invalidated axes. Batch discovery checked 656 open outcomes and 26 dependencies.
* LLVM 23.1.7 Release, fresh clangd diagnostics and native combat policy, saber sweep, archive materials, Raven text and RBSP fixtures passed. Linked and staged game DLL SHA-256 `7A7D751644DECF572EDE2DB1BEDEAC68D075C8A8C82D6B26592AC76A574DE4BE`.
* The muted Vulkan converter in the isolated charge-light profile regenerated the assassin from the native duelist job. The body matched the installed mesh byte for byte. The additional shield has 58 vertices and 112 triangles. Published the shield, ion material and texture without touching campaign geometry. The native rotating material retains the two layers. Exact vertex bulge and UV turbulence remain a presentation difference.
* Pending grouped X8 gameplay checks include competing patrol reservations, sniper aim history and pause, Fett's distance switch, explicitly equipped thermal and baton commands, and assassin shield contact, E11 suppression, damage, death and mid-cycle reload. Track held weapon release and ammo under the existing NPC weapon dependency. No live match or campaign result is inferred from conversion.
* The Vulkan arena export published 3,848 files. The staged declaration contains 79 actor profiles. All six Gran and Rodian roles have unique actor and spawner declarations with attack and thermal ready/throw aliases. Both ordinary Grans retain thermal ownership and select melee. Rodian selects disruptor, Rodian2 and Gran shooter select blaster, and Gran boxer selects melee. The offline Academy roster fixture passed for 30 infantry, four civilians, 13 droids and 53 Jedi.

## X8 patrol and disable ground droids

Implementation 4e46339fc, register d744f8d. The [ground droid review](jkx-npc-source-inventory.md#x8-patrol-and-disable-ground-droids) closed seven source outcomes per applicable variant (JK2SP, JK3SP and JK3MP). JK2MP has no actor path. Fourteen remain partial. The batch check passed with 635 outstanding and 26 blocked across campaigns. The generated dashboard reports zero invalidated axes.

- LLVM 23.1.7 Release client, both renderers, dedicated server and unified game compiled. Linked and staged game DLL SHA-256 matched 73C1F9B98FD6786182FE9FC149FA55CCFEA360E8665F2CBB3558C893FFD1CF57. Fresh resolver checks passed. Combat policy, saber sweep, archive materials, Raven text and BSP fixtures passed including droid aliases, reaction selection, direct part thresholds, Mark stance and corpse gates.
- Native Vulkan arena conversion on the Arc B580 published 3,861 files. Verified the staged mouse LWO, JPEG, material and all nine sound shader sample paths. The separate Academy roster check passed for 30 infantry, four civilians, 13 droids and 53 Jedi.
- Pending grouped X8 gameplay checks include patrol, collision, motor loop, DEMP, corpse timing, late observer and restored surface state. The converter needs the outstanding profile aliases, original Mark chassis and canister bindings. The script importer needs activated mouse callbacks. Verify each on authored assets before closing those partial outcomes. Native conversion alone establishes no combat or multiplayer runtime result.

## X8 acquire and pursue airborne targets

Implementation f9cc70f13 and register 86c95d9. The [airborne review](jkx-npc-source-inventory.md#x8-acquire-and-pursue-airborne-targets) closed 17 source outcomes across 13 responsibilities. JK2SP accounts for two, JK3SP three and JK3MP twelve. JK2MP has no corresponding actor dispatch.

- LLVM 23.1.7 Release client, both renderers, dedicated server and unified DLL built. Linked and staged DLL SHA-256 matched E8E0F03EACDD8EF4BEBC1F2390259E5DE1A19795B30BA835A9EFC6C6FA8F903A. Fresh resolver diagnostics, combat policy, sweep, BSP, Raven text, archive material and batch checks passed.
- Native Vulkan conversion verified six Outcast practice droid outputs and published 3,878 Academy arena files. Checked probe gun joint, aas_probe selection, seven probe samples, remote_sp LWO, material, hiss and bolt binding. Roster validation passed for 30 infantry, four civilians, 13 droids and 53 Jedi.
- Pending grouped X8 gameplay checks cover pursuit, blocked strafe, simultaneous fire, interruption of jet flight, restore and remote observation. Conversion and fixtures alone do not verify these encounters.

## X8 deploy sentries and seekers

Implementation e30eaa4ca and register 01bc02d. The [droid review](jkx-npc-source-inventory.md#x8-deploy-sentries-and-seekers) and [holdable review](jkx-weapon-source-inventory.md#x8-deploy-sentries-and-seekers) closed 24 source outcomes in 11 responsibilities. Five were JK2SP, six JK3SP and thirteen JK3MP. The JK2MP portable item paths remain shared. No autonomous JK2MP droid was added.

- LLVM 23.1.7 Release client, both renderers, dedicated server and unified DLL built. Linked and staged DLL SHA-256 matched 1ECF2DFF4876A276B7AA63A99E8645610DAB1DA804714F277A9A690DDB28448A. Fresh resolver diagnostics passed on 14 units. Combat policy, saber sweep, archive materials, Raven text, BSP, nine specialist job tests and the generated batch check passed. The review added 84 target bindings and revised ten existing sharing records.
- The first Vulkan conversion revealed that the staging filter omitted the new remote mesh, texture and material. After correcting the filter and adding a dependency check, the second run published 3,913 arena files. Matched 52 flight assets to the receipt. Checked six definitions, the two distinct remote models, all three sentry muzzle joints, four shield and attack aliases, three interrogator tool joints and 22 sound bindings. The separate Academy roster check passed.
- Grouped X8 gameplay validation remains pending. Exercise the class dispatch, player and NPC owner loss, obstruction and reacquisition, DEMP during a burst, death order, pause, campaign restore, Siege cvar and late observer cases in the linked reviews. The original interrogator explosion and chatter remain outstanding. Outcast map-specific spawner coverage is separate from the shared NPC and inventory controllers.

## X8 wake and pursue creatures

JKX 4e773cc90, register 10ef4c8. The batch covers 11 responsibilities. Sixteen tactical outcomes and three shipped-profile decisions advanced. Three separate legacy media checks remain blocked under [native creature conversion](jkx-npc-source-inventory.md#x8-wake-and-pursue-creatures). JK2MP has no corresponding autonomous NPC route. The generated plan has 575 open and 29 blocked outcomes.

- LLVM 23.1.7 Release client, dedicated server, renderers and game built. The staged game DLL and linked module both hashed to `56E2C028649FA994A4B9A3CDD98888CD2DC16544532F9818F8350C0C403BF485` (SHA-256). Fresh resolver diagnostics, staged formatting, whitespace and generated batch checks passed. The dashboard reports zero invalidated axes.
- Native combat policy including X52, saber sweep, archive materials, Raven text and RBSP fixtures passed. The BSP fixture distinguishes campaign mutant and fast flags from arena aliases. It tests profile selection before the converter validates installed dependencies.
- Isolated Vulkan conversion used the installed Outcast and Academy archives. The first export rejected the lit, blended Glider wings. Actor conversion produced the existing two-sided cutout at 0.5. The successful jk2-mine-media export staged 62 files. Campaign beasts published 233 and arena actors 3,913 files, including existing assets. Checked four profile bindings, two arena spawners and three effects on both sand variants. The Academy roster test also passed for 30 infantry, four civilians, 13 droids and 53 Jedi.
- Live encounters remain queued for the X8 boundary. Check Howler leap failure and sonic interruption, authored patrol and slot-zero filtering, Mine Monster reaction at 9 and 10 damage, full-body gait, remote pose and pause, plus thermal capture, turf and repeated triggers through save/load. No campaign map was rebuilt or played here.

## X8 capture and release victims

- Source commit `bcacd0014` and register `87621c9` reviewed 21 Academy outcomes across 12 responsibilities. Seven remain partial. Neither Outcast variant has the Academy monster branch. Fresh resolver diagnostics on 11 translation units had no errors. The register review found zero invalidated axes. The batch check reports 561 unfinished and 29 blocked outcomes.
- LLVM 23.1.7 Release client, dedicated server, renderers and game DLL built. Linked and staged DLL SHA-256 matched `3CCFE142C63F2F067563C420999CBC95878F7EAA26A1F56A94923A88898600CB`. Native combat policy including X53, saber sweep, archive materials, Raven text and BSP fixtures passed.
- The initial campaign asset check incorrectly expected descending bounce bounds and encountered duplicate scratch paths during cleanup. After fixing both checks the isolated Vulkan exports published 239 campaign files and 3,914 arena files. The staged breath effect contains four groups and a 0.3 to 0.7 bounce range. All 56 definition files containing BOTH_GRABBED also contain the swim and three hanging aliases, including the six selectable Jaden families. The staged roster check passed.
- `tools/tests/jkx_academy_beasts.py` on jk3/yavin1b, muted hidden Vulkan 1280×720 on screen 1 at medium difficulty, log `academy-beasts-ea8ad2d0.log`. Across 42 samples per opponent the Wampa grabbed and damaged both. Rosh went from 500 to 424 and the player from 100 to 54. The player bound to the Wampa, went through sniff and drop and ended unbound. Rosh showed hold attack and hold end. This covers close SP contact. It does not qualify pursuit, a saved capture, Rancor bites and breath, multiplayer late joins or the remaining grouped X8 checks.

## X8 grouped qualification

Release gameplay at `bcacd0014` used the same staged and linked module SHA-256 `3CCFE142C63F2F067563C420999CBC95878F7EAA26A1F56A94923A88898600CB`. The grouped runs used muted Vulkan, isolated profiles and the existing JKX install. The nine specialist job tests passed. No gameplay or register scores change with these fixture checks.

- See [mixed use, Kejim, mine creatures, mutant breath and staff contacts](jkx-npc-source-inventory.md#x8-grouped-actor-checks). The earlier X6 backtile failure was resolved by rebuilding the renderer after `c6e8f5650`. These Yavin1b sessions reached gameplay without the JPEG fatal.
- Yavin1b at medium difficulty. Tusken, Noghri and sniper targets started at 500 and ended at 440, 486 and 485. All five sniper requests fired. The rocket officer reached Z 974 over 45 flight samples. The ordinary trooper acquired two locks and fired two alternate shots.
- Boba's six interrupted counters included four flips and two rolls. Saved and restored clip names, deadlines and hull state matched. Cinematic takeover cleared the counter and crouched hull. As in Academy NPC_RunBehavior, Boba's specialist dispatch precedes forced march, so the interruption fixture now uses a cinematic order. The initial parser missed the indefinite idle end time of −1. Rechecking the same trace with signed times passed.
- In the restore trial a visible standing Rosh occupied the destination and the trooper stayed idle. The jump cooldown was empty in that run, so the trace alone cannot identify the precise rejection gate. With a 40-unit astromech target the recharging and ready variants each launched once and showed BOTH_FORCEJUMP1 on both channels. Removing the target after takeoff let the first land beyond the barrier at (610.08, −4643, 900.26). The second started jet flight and returned to idle after target loss. Boba selected refuge over distant, hid at one health, then returned once at 400 after reload. The final verifier passed on the recorded session after separating the visible rejection check from the optional cooldown diagnostic.
- In the Academy Pit overlay, two Vulkan clients including a late observer matched the server on seven droid profiles and three infantry profiles. Server shots were E-11 ×7, repeater ×23 and flechette ×6. Both observers saw consecutive Howler bites 2,016 ms apart and Mine Monster attacks 1,456 ms apart. This verifies shared attack poses, not remote damage totals.
- The first Wampa trial fell at 3,056 ms before the late peer's first pose at 14,384. The fixture now issues the arena default order through jkxSetScriptField after both players arrive. A non-staggering throw can strand a waiting opponent out of reach, so the fixture allows new placements between attempts after five stationary seconds and rejects any fall spanning a reset. The passing run used no resets. A second strike interrupted the first fall. Both clients matched spawn 49193 on the replacement fall at 26,048 and rise at 31,152, with server recovery at 32,160 ms. Unassisted pursuit after separation remains a separate navigation question.
- Scope stops at these observed paths. The seven remaining X8 batches, their dependencies and untested variants retain their existing status. No fresh JK2MP arena result is inferred from Academy replication.

### X8 full register audit

The full resolver scan completed with 6,082 unchanged, 5,266 relocated, 254 modified and one extracted endpoint. The 255 direct differences cover 92 locations. Of these, 252 differ only in dependency descriptors. Review the remaining converter animation event, grapple and worldscript identities alongside the dependency findings before accepting any new fingerprints. The check remains red. The dashboard uses this scan's results after verifying the endpoint counts and reproducing every impact chain in register order. No stored evidence was replaced. These are review invalidations, not measured gameplay regressions.

Two earlier resolver requests exceeded 180 seconds and could not establish any coverage. The successful audit allowed 720 seconds per request. Subsequent queries group translation units to reduce repeated AST loads. Full-scan speed after grouping is unmeasured. The dashboard replay with partition-local history projection peaked at 1.73 GiB sampled working set. The migration test still exercises complete historical data and should run separately from other large register jobs.

## X9 tracking and pursuit qualification

Implementation a18333f03 and register 72fd883. Release compilation passed for the unified module, client, dedicated server and native fixtures with LLVM 23.1.7. Fresh resolver diagnostics found no errors in NPC.cpp, Jedi.cpp, SaberMoveController.cpp, MP Player.cpp, Q3Convert.cpp, JK2CombatPolicyTest.cpp and Q3BspTest.cpp. The staged game DLL matched the linked module at SHA-256 `F9EE9696C6A6217622DD66039E3C6901B29532A4F025D4C5373F3D26DC292646`.

* Combat policy, saber sweep and Q3 BSP fixtures passed. X91 checks cover the ambush column, cone, taunt, facing, pursuit, incoming saber, detached hilt, Fett ranges and spawner flag choices.
* The isolated Vulkan native converter refreshed 3,914 arena files in the existing runtime. SpecialistJobs.test_arena_named_duelists passed on those definitions, including the scepter profile and shared Tavion media. No map was rebuilt.
* Incremental review checked 55 existing endpoints and added 21 target bindings. The compact dashboard uses those results with the prior audit for unaffected mappings. Keep the 185 other findings pending for full validation. The roadmap index contract passed.
* At X9 close, test both campaigns' ceiling holds and reflected target choice, Academy patrol versus a thrown saber, leader loss and blocked jumps, dropped versus returning hilts, grounded Fett, and late observers. Recheck JK2MP saber behavior in FFA Raven. No live match credit for this batch.

## X9 reactions and counters qualification

* Incremental LLVM 23.1.7 Release client, dedicated server and unified JKX game built. The linked and staged game DLL SHA-256 was `0DF7CDCF417EC30BED1DE3C64A24C1B47400994B0C4191A8BDAFE483D6FA6EF3`. Fresh warm resolver diagnostics passed for affected translation units and the two native test drivers.
* Combat policy (including X92 SP, MP, counter and shared assertions), saber sweep, Q3 BSP and Raven text fixtures passed. Eight bot staging checks include pre-speed Siege metadata upgrade and rejection of changed or misindexed values.
* Refreshed arena-actors and campaign duelist-profiles in the existing stage. Both named arena duelists and campaign cultist/Reborn dependency checks passed. Of 49 staged jk3_duelist definitions, 45 contain BOTH_DODGE aliases. The two rocket troopers, hazard trooper and saboteur sniper are outside the Jedi dodge selection. No Siege map or campaign geometry was rebuilt.
* Source review is incremental. Rechecked changed targets and adjacent dependency changes, retaining unrelated pending reviews. This does not certify the full register or live play. At X9 closure run grouped Vulkan checks for possession and support jumps, push audio, wall interruption, dodge and counter poses, weapon switches and late flight observers. Check duel countdown replay in both arenas and class speed on a refreshed Siege definition when available. Refresh Outcast reaction declarations before checking the corresponding campaign actors.

## X9 boss phase qualification

* Incremental LLVM 23.1.7 Release and fresh resolver diagnostics passed. Linked and staged JKX module SHA-256 matched `FAFE024931062AF4D8728D3F7D3C9874431277ABF4500676E04FB69EFC47A3C9`. Combat policy, saber sweep, Q3 BSP and Raven text fixtures passed. The native arena, duelist and Galak exports ran without a map bake. Boss media, named arena duelists and campaign cultist/Reborn checks passed.
* Muted Vulkan, isolated charge-light profile, medium difficulty. On Pit2 spawn Academy Luke opposite each of Academy Tavion with scepter, Tavion with Sith sword, Shadowtrooper and Outcast Galak. Five-second samples showed attack, saber pull, knockdown and idle respectively. Galak produced 12 missing image warnings. MarkSurfaces emits per-surface material keys while the exported mesh reuses skin materials. Check each component against the actual exported shader before closing Galak presentation. Sampling alone does not verify each phase.
* On Yavin1b, `jkx_academy_jedi.py --twins --reload` observed 48 pulses and final health 240. The free approach in `--role cultist_destroyer --reload` failed the commitment assertion. No commitment was logged. Keep the approach check open with Jedi pursuit. The controlled `--pit --role cultist_destroyer --reload` fixture on Pit2 entered at 32 units, committed at 1552 ms and exploded once at the restored deadline of 4352 ms, taking target health from 250 to −710.
* Incremental register review retained 159 pending target findings. Full register validation and grouped MP gameplay remain outstanding. Six Academy arena mech outcomes await the model, skeleton and effects documented in the [NPC inventory](jkx-npc-source-inventory.md#x9-resolve-boss-phases).

## X10 boarding and control qualification

* Incremental LLVM 23.1.7 Release client, dedicated server and unified game module compiled. Staged and linked game DLL SHA-256 matched `B758EAD6F9F01B98DA0165F2FAF094ED19642FF1AA5B56CFF2843BEA9F9DF4C3`. Fresh warm resolver diagnostics passed on the affected translation units. Source validation was incremental.
* JK2 combat policy including X101 shared, SP, MP and abandonment boundaries, saber sweep, native Q3 BSP and Raven text fixtures passed. BSP cases cover aliases, unnamed SAFE and floor dispatch, final use metadata, delayed MP spawn and linked versus deferred vehicle callbacks. They do not execute the translated death script.
* The initial staged fighter check found no shot graphs. Re-exported Academy vehicles through the native converter under Vulkan in the isolated profile. Profile validation found 15 data records, 13 weapon definitions and two deferred creature mounts. The refreshed fighter check passed for 17 shot graphs, X-wing socket and six fighter rigs. Frame banks passed for both walkers and both Tauntauns. No geometry or lighting was rebuilt.
* Grouped live checks remain pending at X10 close. Use the Vulkan vehicle course for both campaign marker pursuits, herd leadership after restore, contested transfer and throw with a changed enemy. Check mounted pitch and sensitivity through exit and death. Use the arena harness for pause, disconnect, late join, obstruction during banking, roll direction, passenger and droid ejection and repeatable spawner chains. Verify Hoth3's translated callback when that campaign scene is staged. No live gameplay credit from these fixtures.

## X10 mounted weapon control

* LLVM 23.1.7 Release client, dedicated server and unified game module compiled. Staged and linked game DLL SHA-256 matched `460CEC85679BA9DF34296B7183B1080C1E76535BA2CDD4844BB80F0F05432853`.
* Native combat policy, saber sweep, Q3 BSP and Raven text passed. X102 covers interrupted weapon hands, thermal eligibility, fighter camera boundaries, lock loss, walker preference, turret eye height and rescan deadlines, duel lockout and fractional sentry wrap. Fresh resolver diagnostics showed no errors in the nine edited translation units and the combat fixture.
* Incremental source checks covered 55 affected target entries and 38 additional bindings. The flash condition now follows successful fire inside FireVehicleWeapon. LaunchVehicleShot still owns projectile creation and the legacy walker pulse. TurretAimHeightMP gained an origin offset. The H13 histories retain the previous conditions. Full unrelated fingerprint validation remains a campaign-close check.
* Pending grouped Vulkan checks include a scripted thermal release and mid-hold reload, both protected and vulnerable emplacement displays, linked guns against a wall, remote idle-to-track and muzzle motion, mixed infantry and walker targeting and Siege respawn waits. Check the absent media and rigs against the importer inventories before closing their dependent outcomes.

## X10 impacts and damage

* Release d89ac412b and register 4f3f303. Linked and staged game DLL SHA-256 `BCBDDA7132125E7EE7563E43762A0173947AB245FD578F827F611B2917209951`. Fresh LLVM 23.1.7 diagnostics included the converter after the scrape graph correction.
* Combat policy, saber sweep, Q3 BSP and Raven text fixtures passed. X103 includes pilot command ownership, crew death, impact exemptions, walker pain, gauges and delayed impact visibility. Incremental block refresh checked 63 entries and seeded 55 bindings. Full validation remains at campaign close.
* Isolated Vulkan import initially rejected the scrape sound primitive. Routing it through the vehicle graph importer succeeded. The HUD import used a second existing isolated profile to preserve earlier scratch material output. Checked 17 shot graphs, six fighter rigs, four frame sound banks, 24 indicator declarations and 416 HUD images.
* Pending grouped Vulkan checks include moving hull attachments, walker pain sounds and overlays, delayed rings across reload, crew ejection, late spectator entry and pilot reconnect with matching gauge event support. Four residual outcomes remain in the crosswalks.

## X10 flight and recovery

* Release 206c6d803 with register 0f6bffb. Linked and staged DLL SHA-256 `BCC1BD5A5B74F76EA80503C738F42C12C5CDEFE56984A8AE85B599875365E547`. Incremental block review covered 97 target entries and 59 additional bindings. Fresh LLVM diagnostics reported no errors. Combat policy, saber sweep, Q3 BSP, Raven text and roadmap contract passed. The dashboard retains 153 unrelated unresolved target checks. Full register validation remains a campaign gate.
* Muted Vulkan sessions from .install, isolated profiles, 720p. Run the following tools under tools/tests with --q4 pointing at the retail asset root. An initial server invocation with a relative .install asset root failed before opening a console. No stock maps were played.
* jkx_fighter_mp.py --observer passed on the Academy contact fixture with the 320 ms loss interval. Both replicas followed entity 40 from 232.25 up to 259.55 and 254.50 respectively and back to 232.25. Both recorded hidden states 0/1/1/1/0. jkx_vehicle_course.py --family legacy and --family walker passed boarding, motion and release. jkx_fighter_sp.py passed save/load, damage split and one destruction at 8752 ms against an 8746 ms deadline. The initial 760 ms lift ended at 289.30 inside the 300-unit probe. The longer held command showed the 2 to 0 to 1 gear and wing transition by 497.52.
* jkx_academy_infantry.py --group rocket recorded two locks and two alternate shots. The counter group passed six directional pose checks after sampling the 15-point cast before regeneration. The air group now triggers actual jet recovery via world_hurt. A plain upward impulse did not start the pack. With the saber equipped, a contextual flip-stab displaced the intended Force jump. Selecting a ranged weapon isolated the officer tracking test. Boba resisted while flying and the officer retained the 900.2 takeoff reference above 1235 target height.
* Still unverified live are rotated hyperspace exits, multi-vehicle scan refresh, passenger control, alternate pitch limits, wet drift, generic knockback timing and contention for jump points. No JK2MP fighter path exists. Keep general JK2MP regression and prior mounted checks separate from these seven runs.

## X11 scene and visibility

- Release 6b418ffa1 with register 9c25c46 and pack correction e1e863b6b. Linked and build-tree JKX DLL SHA-256 `2E7496ABC7328C71D6E3A85AAC3E0E5A696C58EFAFA9764D1ABF25C3546D617D`. The interactive stage remains at the X10 build pending grouped X11 Vulkan checks. Deploy matching executable, renderer, game and pack together.
- LLVM 23.1.7 client, dedicated, both renderers and JKX built. Fresh resolver diagnostics found no errors. Reviewed 62 direct target entries, three additional presentation dependencies and 46 new bindings. The incremental dashboard carries 146 pending target entries across the register. Full reconciliation remains a separate gate.
- Native combat policy, saber sweep, Q3 BSP and Raven text fixtures passed. The BSP rerun checks ordinary secondary models independently of the Academy asteroid field, campaign-only angles, signed animation scale overflow and raw cull extents. The module probe passed game API 73 and renderer API 49 with required flash material and supplemental Ysalamiri labels. This probe does not enter gameplay.
- Thirteen of 23 outcomes meet source criteria. Ten retain partial implementation. At X11 close use [scene probes](jkx-presentation-source-inventory.md#x11-scene-and-visibility) and [world gates](jkx-world-source-inventory.md#x11-scene-and-visibility). Compare newly converted scenery in both views, test hidden reveal across restore and check movers on clients. No live result claimed here.

### X11 camera and overlays

- Release 543bbb148 with register b25ab0e. The linked JKX DLL and build-tree module match SHA-256 `0CFB2BF77889C185A965236675E4731D8AE3C6461897C47C43E8BA6139C2E82F`. Client, dedicated, both renderers and JKX compiled with LLVM 23.1.7. Fresh resolver diagnostics found no errors in the affected translation units.
- Combat policy (including X112 shared, campaign and arena cases), saber sweep, Q3 BSP, Raven text and the module packaging/API check passed. The API check does not exercise a level load.
- Reviewed 100 direct entries and three dependent targets. Retained the original camera clipping branch on rebinding and added 42 target bindings. The incremental dashboard carries forward 132 pending target findings. Full fingerprint and gameplay validation remain campaign gates.
- [Camera and overlay evidence](jkx-presentation-source-inventory.md#x11-camera-and-overlays) covers 29 source closures and 11 partial outcomes. At X11 close use staged Vulkan to check chase, remote and capture framing, stair transitions, Force Speed, liquid exits, near and far blast duration, saber return and replicated pickup and death cues in the applicable variants. Refresh generated media first. No staged live result is claimed here.

### X11 breakage and ambience

- Release c52f4026d, register 6b15ed4. Linked module and staged .install/jkx/game_x64.dll SHA-256 `0565D2A8F48DD61551FC69B643EDD87F83E2501323638BC00396D21066FDD76D`. LLVM 23.1.7 client, dedicated, both renderers and JKX built. Fresh diagnostics found no errors. BSE order and particle math, combat policy, saber sweep with limb decisions, BSP, Raven text and module checks passed.
- Reproduce with `python tools/tests/jkx_environment_effects.py <q4-root>` in the staged runtime. Muted Vulkan on Intel Arc B580, screen 1 at 1280×720, isolated charge-light profile, FPS and light counters. With the synthetic effect isolated, Pit2, Yavin1b, FFA Raven and FFA2 peaked at 168, 168, 168 and 216 active particles respectively. The two arena probes used local listen servers. The first arena assertion expected campaign-only testMission output. The rerun checks the spawn and filtered particle count in every mode, plus campaign effect identity in SP.
- This verifies parsing, emission and map execution. It does not establish exact image distribution, shake and shadow appearance, staged retail media refresh, camera transitions, positional audio or remote PVS replay. Retest [scene visibility](jkx-presentation-source-inventory.md#x11-scene-and-visibility), [camera paths](jkx-presentation-source-inventory.md#x11-camera-and-overlays) and [breakage](jkx-world-source-inventory.md#x11-breakage-and-ambience) with regenerated declarations and a remote observer.
- Incremental reconciliation reviewed 66 direct entries and one dependent target. Added 39 bindings. The regenerated dashboard retains 131 pending target findings. Fourteen source outcomes closed. The effect graph importer, Mark II arena motor and absent Academy welder assets retain six partial outcomes.

### X12 trajectories and triggers

- Release d7e02fbd5 and register 7ea29e1. Linked and staged JKX module SHA-256 `4F7EB2DFA4714BAD8FE9E4B49F2508A28CDC3379563F7C660BE40E27F406588E`. Client, dedicated, both renderers, JKX, stage and manifest succeeded. Module loading passed without entering a map.
- Fresh resolver diagnostics on 15 translation units found no errors. Six native fixtures passed covering particle order and math, combat policy including X121, saber sweep, BSP conversion and Raven text. Incremental reconciliation added 44 target bindings. The dashboard retains 130 pending target findings. Nine source outcomes closed. Both arena trajectory outcomes retain the R3 moving ricochet discriminator check.
- Pending grouped Vulkan gameplay checks include scripted combined travel through blockers in each campaign and Academy MP, Academy investigation and hurt triggers with stationary and thrown actors, crew exposure, mounted rotor warnings with refreshed media, and both arenas' remote resting pellets and discarded hilt contact. Compare the first snapshot after a missed moving bounce against a linear deflection. No live qualification claimed in this batch.

### X0 pickup follow-up

- Release e07935edb, register 54f1855. Linked and staged JKX module SHA-256 `A93AF8791ADE44E15529A3053D34C7D6CE83798678634320940C2DF8DD1AE371`. Client, dedicated, both renderer builds, JKX, stage and manifest succeeded. The module check loaded interfaces without entering a map.
- Fresh resolver diagnostics found no errors. Six native fixtures passed covering particle order and math, combat policy with X01Return, saber sweep, RBSP trigger conversion and Raven text. The incremental dashboard covers 104 changed mappings and 32 added bindings. It retains 127 pending target findings. Six of nine outcomes closed at source level.
- Grouped Vulkan checks remain pending. Refresh Academy profiles and campaign-beasts before checking hilt colors and Mark loot. Reconvert campaign triggers for the team, vertical facing and E-Web checks. Exercise signed reserve travel, arena death, first snapshot and replay. Use authored NPC pickups for class exclusions, allowed contacts and the old-drop timer. The two campaign crystal balance cases and Academy arena NPC armor, holdable and timed-effect consumers remain partial.

### L6 placement checks

The first group moves eight shared headers. The [world helpers](jkx-world-source-inventory.md#l6-world-helpers)
retain their callers in entity, weapon and multiplayer code. The
[player helpers](jkx-player-source-inventory.md#l6-shared-movement) retain the
existing SP pose and MP replay boundary. The actor and MP dependencies of
Posture remain explicit in the import review. No class, guard, save field,
snapshot field or gameplay decision changes. Compare the relocation against
the L5 inventory using the same stable block IDs. Keep all previous sharing
evidence and the prior descriptors in history. Live qualification remains
with L7.

| Group | Files | Mappings | Targets | Register revision |
|---|---:|---:|---:|---:|
| World, posture and actor support | 8 | 16 | 22 | 17 |
| Combat, pickup and presentation helpers | 8 | 14 | 24 | 20 |
| View, hazards and weapon execution | 14 | 30 | 42 | 24 |

All 88 targets resolved as relocations. Three reverse anchors retained
their body digests. Revision 21 separately corrects [door visibility](jkx-force-source-inventory.md#l6-door-visibility).
The SP mapping retains an inactive target. Only the MP mapping executes it.
See [weapon dispatch](jkx-weapon-source-inventory.md#l6-shared-weapon-execution)
and [retained mixed owners](jkx-world-source-inventory.md#l6-retained-mixed-owners)
for the file boundaries. No new gameplay credit.

Each group passed Release compilation, the combat policy fixture, staged
formatting and include checks. Git detected all renames. Only includes
changed in the C++ diffs. The dependency audit retained 602 reviewed pairs
across 2,940 imports. Meson rediscovered all three moved weapon units.
Fresh clangd diagnostics passed on the actual translation units. Opening
Environment, SpeedTrail, DamageView, DisruptorImpact and TerminalWall as
standalone inline files misses declarations supplied by Player, Actor,
PlayerView, Game_local and Projectile respectively. Recheck those owning
units in L7 before reviewing any dependency-only findings. The first
post-move scans temporarily lost references in ThinkNPC, Profile, Think,
Collide and AutoSelectSP. Repeat scans resolved them without edits to
their fingerprints.

Revision 25 updates eight ClientReceiveEvent citations. The L5 rename
in 06af6b02c changed the file-local identity of scriptAnimationBytes
from ScriptAnimation.inl to PlayerAnimation.inl. The Academy client
guard and seven 32-bit fields remain identical. Only that dependency
identity changed. The previous descriptors and reviews remain in history.

### L7 prediction fixture

The Pit conversion now retains 24 campaign waypoint markers (f82e24ce9).
The arena fixture accepts only hidden, nonsolid waypoint markers alongside
the known campaign layout. It still rejects unknown gameplay entities,
other marker classes and a missing Tavion. The original Pit stays intact.
Run `python -B -m unittest tools.tests.jkx_mp_prediction.PitLayoutTests`.
The staged source produced two deathmatch starts and no waypoint markers
in memory. This check covers fixture construction only.

### L7 staged asset checks

The Release build at `dda1a24af` and the staged `.install/jkx/game_x64.dll`
both hash to `D99502A04CFE0E84DC91E8C7564EEDD9BBCDE184F0D07D1391D4961BC111C414`
with SHA-256. The combat policy, saber sweep, BSP and Raven text fixtures
passed. The Python sourcemap suite passed 120 tests with two opt-in skips.
All three include-policy tests passed.

Q6 preserves logical saber cues (6927e9b7f) and binds the Force Push image
through its material (f027cf9f8). Check the shader bank and actual samples,
the material and its retail image, and the directly bound mounted MD5
clips (8bc7597f4). The inventory passed for six families, 108 roles,
69 meshes, 1,444 compatible animations and 101 specialist and view clips.

Isolated Vulkan runs used a muted 1280×720 secondary window. The Academy
saber fixture exercised dual and staff equipment and returned to Outcast.
The movement fixture recorded water entry, immersion and exit in both
lanes. Only the audible lane emitted running, walking and wading cues.
Classic Pit and Yavin1b produced 33 captures in one session. The campaign
task restore checks passed in both titles. Pit target grant, denial and
retry passed for both campaign adapters. Academy held the paired lock for
42 sampled ticks through Protect, Absorb, Sight and Rage. The fighter
course passed seat, lift, wing mask, shield split and destruction reload.

### L7 arena checks

The two-client Outcast FFA HUD fixture matched 52 and 23 samples, including
scoreboard, scale and Stock checks. Each title passed three takeoffs and
landings through the prediction fixture. Academy dual contact used 3,171
of 4,096 baseline bits. The retest verified 12 blade passes, two grouped
health updates and a replicated minimum of 40 health.

The old contact assertion compared raw sweep damage directly with armor
and health after hit-location scaling. The current gameplay order
(2525f4f4b) applies the regional multiplier first. Match each pass to
one victim region and one damage row. Preserve raw sweep totals and
independently check the resulting shield split and replicated health.
The three Pit and Academy fixture tests pass with
`python -B -m unittest tools.tests.jkx_mp_prediction`.

Yavin1b passed `jkx_yavin_companion.py --trees saber` and `--howlers`.
Both solid brushes received a blade hit and were removed. The two
movers reached (-76.98, 0, 0) and (-76.97, -44.98, 0) degrees and
retained those exact samples across reload. Rosh crossed both trees.
Extinguishing the blade after the first cut kept its idle contact out of
the pursuit check. The Howler count went from three to two to one to zero
before the gate released. Both death handoffs passed.

Both titles passed lightning holds (23/22 pulses in Outcast, 22/22 in
Academy). Outcast replicated both lock releases. Its weapon run matched
all twelve ammunition samples with 16 server launches and zero client
launches. Both Academy fighter clients observed the seat release and
1,500 to 1,498 health change.

The two-client get-up reached BOTH_FORCE_GETUP_B1. In the held block
run the defender presented four poses for five acknowledged contacts.
The 25,520 and 25,536 ms receipts arrived together. Only the later guard
occupied the replicated slot (cc223e284, 718d2b904). The fixture requires
both receipts, the idle sweep and the matching later acknowledgment
before accepting one pose. All four prediction unit checks passed.

Fresh Pit fixtures for both titles passed the mover, brush, glass and
held-use checks. Sample the empty server during post-load execution
before it goes idle. Use normal FFA reserves for pickup checks because
the full prediction arsenal starts at capacity. The first shader event
occurred at 304 ms. The two brush chains replicated through the endcap.

Kejim Post passed the baton regression. Primary and alternate attacks
reduced health from 100 to 78 to 56. The out-of-range swing missed and
the held input connected three times. With the nearby pistol shooter
removed before the material probes, ordinary and glass samples ended at
500 and -499. The grate reached -989 with collision cleared before its
scheduled removal. The timed shock expired and both saber toggles passed.

The mixed scene and `jkx_title_runtime.py --switch` passed. Both navigation
tasks stayed pending through reload with torso holds intact and completed
on a traversable Yavin lane. Outcast uses the target origin while Academy
measures from 24 units up, so the faster visitor must keep approaching
until the other actor is in range. Restore the authored speeds and assign
the two opponents at callback time. Both took damage in each run.

Force selection was visible at 31,312 ms and item selection replaced it
at 31,440 ms. The return through Pit and Pit2 preserved weapon bits 5
and the respective 0 and 100 shield starts.

The follow-up Outcast runs passed the 2→3→1 style sequence and rank-three
throw guard. A 128 ms attack pulse avoids requesting a second cut while
retaining the busy style request at 240 ms. Academy passed the dual
offhand throw (both clients 1→2→0), binocular and bacta selection and
both dual and staff contact on two clients. The staff victim reached -6.

For contacts between snapshots, require the exact server health on every
frame between the two replay starts. For a death replacing pain, require
the same life, fatal tick and pose on both clients and the server. Seven
prediction unit tests passed, including negative cases. These checks cover
the sampled replay paths only.

Outcast Pit also played two first-person stone samples between
`BEGIN_JUMP_first` and the next case. The Outcast visitor in Academy
played boot steps on the wall run and jump. The gauges pass produced
nine additional captures across Pit and Yavin1b.

### L7 binding review

The full LLVM 23.1.7 pass used the unchanged source at `dda1a24af`.
Fresh diagnostics on Player, Actor, PlayerView, Game_local and Projectile
returned zero errors. Their include contexts own the L6 fragments.
The [reference context table](jkx-reference-contexts.md) records 482
OpenJK and 118 Outcast MP commands across nine targets. Preserve the
listed local edits and the old math declaration conflict. The reference
maintainer must supply the historical SDKs and check explicit profile
selection and diagnostics before claiming coverage for unbuilt targets.
The movement of JKX code adds no new retail semantic or gameplay credit.

The [upstream review](jkx-systems-source-inventory.md#l7-upstream-boundaries)
separates Q4 slot, snapshot and vote checks from JKX callers. The
[converter review](jkx-world-source-inventory.md#l7-converter-bindings)
distinguishes declaration moves from changed asset checks. Catalog and
HUD sounds bind the Q6 retail members (6927e9b7f, 66d6dbe20).
The actor catalogs still determine the same equipment and animation sets.

The flight review corrects both [FlyingRoute](jkx-npc-source-inventory.md#l7-flying-pursuit)
citations. Resolved NPC types expose the actual camera, grapple, combat,
steering and effect receivers. The shared jump tables moved in ac9294853.
Player, NPC and vehicle callers keep their previous title and mode tests.
Review changed dependency edges at both ends. Retain the distinct cases
that reach a common target, including campaign and arena guard selection,
entity submission, typography and native map export. The register keeps
the previous descriptors, participating variants and impact chains.

Schema 6 checkpoint 77 (`cdcde45`) preserves history for 299 updated
responsibilities. Resolverator `e638523` recovered five whole-function
references in `PrepareCampaignRunners` and retained ten nested ranges.
The checkpoint check reused the full pass for unchanged source and the
focused result for that function. It compared the live API rows with the
intended edits and regenerated the dashboard from those results. No second
full resolver pass ran. All 3,305 mappings across 1,383 responsibilities
passed link validation. Of 528 sharing reviews only the two flying pursuit
targets changed participants.

| Placement measure | L0 | L7 |
|---|---:|---:|
| Resolved references out of 12,087 | 11,960 | 12,087 |
| Distinct resolved ranges | 6,474 | 6,489 |
| Pending sharing reviews | 171 | 0 |
| Uniform file candidates | 118 | 121 |
| Disjoint include pairs | 27 | 17 |

The final references comprise 6,834 unchanged and 5,253 relocated
bindings. Of 1,066 mapped JKX files, 551 align, 361 mix owners and 33
have irregular participation. The remaining 121 candidates need a check
of unmapped code and dispatch guards before any further moves. Another
208 files belong to external owners. For residual imports, MP maintainers
should check the guarded Siege deployable path (`a928187bd`), shared
contact types (`fc7afcd18`) and squad combat points (`72ce1f756`) before
moving their declarations.

The grouped checks above cover all four variants. MP qualification still
needs isolated guard and knockdown requests for Academy and followed
meters on staged FFA Raven and FFA2. Presentation needs a pickup suppression
assertion beyond the strip capture. NPC qualification needs independent
Outcast delayed bite and default arena fallback checks. These remain
limits on gameplay evidence.

## Academy map survey

Reviewed the [mission](jkx-mission-source-inventory.md#academy-map-survey)
and [world](jkx-world-source-inventory.md#academy-map-survey) paths against
the pre-survey implementation and Academy SP and MP source. The compiler
serves both games. Academy-specific script operands, equipment removal and
prop motion remain gated by source or session and actor identity. Shared
mover completion, Force execution and view submission retain their existing
consumers. Academy Sight gates the main view's material input in SP and MP.
Changed enclosing function fingerprints include unaffected sibling
decisions. Preserve their earlier evidence and participation sets.

Release BSP, material and Raven text fixtures passed. [Map receipts](jkx-map-survey.md)
measure native export and dmap flooding only. Live checks for Korriban actor
orders and bridge timing, Vjun receiver changes, Taspir offhand removal and
Sight rendering remain separate. No campaign or multiplayer gameplay credit
is inferred from the survey.

The schema 6 checkpoint at `256c61d` updates 268 target slots across
205 direct mappings. The review retained history on 438 mappings, including
635 sharing endpoints, and refreshed three reverse anchors. Named mover
dispatch now serves both Academy modes. Restart policy remains MP-specific.
The focused clangd review used 46 distinct ranges with the previous reconciled
baseline for unaffected mappings. All 12,087 stored targets resolved in that
combined check. A separate token check covered 673 distinct ranges in changed
files, accounting for raw string line endings. This was not a new whole-tree
clangd scan. Fourteen translation units returned no diagnostic errors.

## CL11 cleanup qualification

The gameplay source is CL10 at b4d1201117 with schema 6 revision 665 (0d5d78a). The Windows x64 Release build used LLVM 23.1.7 and the jkx-stage target. SHA-256 matched the linked files for the client (5b20d3ca2978), dedicated server (a8a0b93b32fd), Vulkan renderer (8c359ee723b2) and game module (5c5782df226a1d26a25597dc6f5f5d8b2166a3812ed49933b3973e8f75669cb5). Runs used .install, muted isolated charge-light and prediction profiles, and no stock maps. An obsolete copy of automation.cfg lacked the copyright line and was set aside before the helper regenerated it. The two refused starts produced no gameplay evidence.

Saber sweep, combat policy, Raven text and BSP executables passed. Python contracts passed for match ranking, bot goals, ownership includes, blockers, cleanup, physical ownership, sharing, reverse discovery and XL. These checks cover source and decision contracts separately from runtime behavior.

| Exercise | Observed result | Boundary |
|---|---|---|
| Late binding and gait | Pit with Luke and Yavin1b with Rosh both saved and reloaded after binding. Both logged BOUND, REUSED, DELAYED, USE and CHILD once in order. | Combined jkx_late_behavior and jkx_player_gait inputs. Yavin used a test floor. These samples do not requalify remote foot clearance. |
| Movement | Pit run 250, walk 126 and attacking run 212 units/s. Academy single, dual and staff runs reached 250 with BOTH_RUN2, BOTH_RUN_DUAL and BOTH_RUN_STAFF. Dual attack retained running legs at 211.9-212.0 with a separate torso attack. | Forward input only. |
| jkx_script_seats.py --chair | Both campaigns completed lock, turn and unlock. Outcast fired three shots, transferred and released the seat with reserve 996. Academy completed hilt selection and clearance. | Scripted equipment and control handoff. |
| jkx_npc_use.py | Both actor titles in Pit gave one voice reply, suppressed the duplicate and accepted a scripted use after cooldown. | Mixed actor dispatch on an Outcast map. |
| jkx_jump_voice.py | FFA Raven and FFA2 replayed 88 and 87 jumping frames respectively at 80 ms latency, 10 ms jitter and 2% loss. Both vetoed the first request, accepted three distinct launches in one life and respected the sound setting. | Logged voice events on a muted client. |
| jkx_initial_event_contract.py | Production writers passed independent byte checks for 46-byte enhancement and 19-byte drain, ordering, expiration, listen-local suppression and targeted versus broadcast delivery. | Synthetic corpse and seat payloads and an isolated event sink. Outer admission and network visibility require actual peers. |
| jkx_academy_beasts.py | The Wampa grabbed both targets on Yavin1b. Rival health fell from 500 to 415. The player was released with health 100. | Controlled grab and drop, without a campaign encounter script. |
| jkx_mp_prediction.py --contact | Two Outcast peers saw a server health sequence of 100, 40 and 35 with replicated minimum 35. Largest player baseline was 3,214 of 4,096 bits. | Pit test arena, authoritative saber hits. |
| jkx_mp_prediction.py --charge | Server and client matched charge starts and releases for slots 0, 4 and 6. Four model-less projectiles rendered, none only at termination. | Outcast loopback. |
| jkx_npc_replication.py --scenario reuse | Server and two clients agreed on slot 45 changing from 73773 to 77869. | Academy NPC lifetime, separate from gait clearance. |
| jkx_fighter_mp.py --observer | Server admitted player1 at 41936 ms and released at 48000 ms. Both clients observed flight and health falling from 1500 to 1498. | Academy pilot and observer, no occupied-seat late join claim. |
| jkx_match_presentation.py --impaired --unbaked | Three clients per arena passed on FFA Raven and FFA2. Both resumed the HUD after the board and showed latency and loss on follow and return. | Classic HUD automation with development lighting. |

### CL11 mounted correction and repeat checks

The [mounted restore correction](jkx-vehicle-source-inventory.md#cl11-mounted-input-after-restore) in d5753eb852 required a new stage. Client 6593439666f9, dedicated server c959c542ffe0, Vulkan 8c359ee723b2 and module 72e89535afe5fe9b94d5b3d8fead8cb20c3c5d0630142cf5a84caac18312533c matched builddir. All four native executables passed again. Earlier observations above retain their own build identity.

- Both legacy walkers passed jkx_vehicle_course.py --components with and without --restore. The right gun survived 40, both failed at 41, surface masks advanced from 280 to 290 hex and the shot sequence was 3, 4, 1. The initial Outcast export lacked its rig. The native Outcast walker job staged 34 files after preserving an obsolete receipt and two leftover source markers.
- Both FFA tests initially had no bot personalities. Native --roster-only staging validated 28 Outcast and 43 Academy entries with 84 and 146 meshes respectively. Two bots per arena with an observer logged eight pickups and 33 shots on Raven, three pickups and one shot on FFA2. Raven also logged 76 gait wraps and two stops. FFA2 selected Reborn Twin and Rodian. This sample establishes activity, without a claim about all roster combinations, lift routing or CTF orders.
- jkx_world_arena.py --warmup passed on both titles with two clients. Server trigger 901 fired at 304 ms, followed by two grants on Outcast and one on Academy. The late peer received the same 902 clock at 6640 and 6672 ms respectively. Both clients restored the initial remap and starting armor after explicit restart.

### CL11 restart dependency

The original world fixture waited for a 300 ms event before joining. Empty dedicated servers now suspend (8786202ef94). The maintained after-load hook keeps simulation active through the initial trigger. With zero warmup, Outcast completed late replay, then one WORLD_RESET initiated two map restarts as GAMEON followed the explicit restart. Both clients logged reliable message overflow. The warmup control isolates one restart and leaves the original failure reproducible. The multiplayer lifecycle owner should trace the ordered server info and restart payloads in Game_local, GameState and MultiplayerGame, then run jkx_world_arena.py without --warmup on both titles. Require both clients to remain connected, see the reset remap and return to 25 armor. No protocol change or zero-warmup pass is claimed.

## Playtest fix review

Manual review from JKX `a6a6b3c70b` through `a4f3c188f8`. The playtest policy
(`fdeb4d8294`) defers register edits until requested. This checkpoint tracks
the changed decisions and their callers. Gameplay scores and variant scope
remain separate from observations in individual saves.

### Campaign and cast

* `c31ed05785`, `59c63e3ae8`, `4addd6909c` — Both SP titles read converted
  start flags before inventory restoration. The selected start and the second
  start target both fire. KEEP_PREV participates in carryover, STUN_BATON
  selects the fallback and NO_WEAPON applies after transfer. Outcast fills
  non-explosive ammunition and starts with Force skills that opening scripts
  can remove. Academy distinguishes ordinary starts from devmap. The skip
  resolver prefers the owning runner, then a different parent, then an
  unowned runner. It rejects a tie at the best rank.
* `75342dadbd`, `67e9036727`, `83f985cce7`, `b9f67b098a` — See
  [Academy ceremony and Hoth](jkx-mission-source-inventory.md#playtest-campaign-bindings).
  In two Hoth intro checks the weapon mask and all 18 Force ranks survived
  the transition. A standalone map start does not imply prior mission gear.

### Contacts and riders

* `edf7eef9ce` — In both campaigns the dropped model supplies the rigid
  collision hull and may rotate. The larger pickup trigger stays independent.
  The key, cargo and death-drop callers use the shared item path. This
  does not change arena pickup rules.
* `c7fd5182f5`, `5143f4ce0b`, `2f0dbf75cb`, `a1f7daa3f8` — See
  [enemy selection and firing](jkx-npc-source-inventory.md#playtest-infantry).
* `eee6137404`, `2a2488cce1`, `a4f3c188f8` — See
  [rider placement and attack recovery](jkx-vehicle-source-inventory.md#playtest-riders).
  Shared mount and saber endpoints include arena paths. The Hoth saves
  exercise Academy SP only. No new multiplayer qualification is inferred.

### Diagnostics and graphics

* `2cda47381a`, `928af31053`, `1f2e7c9750`, `55e712cc15` — Developer
  verbosity and subsystem switches control event and frame output. Fixtures
  request their trace categories explicitly. Rechecked logging calls in
  movement, contact, Force, AI, weapons, weather, script, entity and MP
  presentation paths. The diagnostic predicates gate output and diagnostic
  work. They do not select gameplay variants.
* `de8a2343df`, `eb9e930eae`, `25c5926f74` — Kejim fitted surface light
  refresh uses BSP emission. Vulkan linear atlas sampling and portal lighting
  corrections concern rendering. They earn no gameplay credit.
* `46dd66e1b7`, `3682cbbf10`, `d7682cbf9d` — Hoth guide sprites retain
  authored pulses. Complementary terrain masks use shared projected images,
  cached PBR on both layers and additive grid lighting. The Hoth 2 Vulkan
  check found 55 pulsing flares and the captured terrain seam was gone.
  Material export remains a dependency of model playback. These renderer
  changes do not establish another gameplay outcome.

### Review scope and limits

The focused comparison used the CL11 result after matching its mapping IDs
and fingerprints to the previous register. Of 393 existing targets in the
changed functions, 366 changed in place, 22 moved and five needed explicit
rebinding. Seven new bindings cover start gear and Force initialization,
skip ownership, mount filtering, ranged attack admission and the two weapon
pose selectors. All 31 changed reverse references were checked against
their own Git revisions and clangd ranges.

The dependency review covered 85 held outcomes. Changes to shared files
did not supply the missing actors, assets, callers or world data. In
particular, terrain blending does not implement terrain generation and
mounted muzzle corrections do not supply missing launcher assets.
The existing owners and reproduction checks remain applicable.
The playtest refresh adds no fresh arena run or general campaign pass.
