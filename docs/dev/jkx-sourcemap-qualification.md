# JKX sourcemap campaign qualification

Group related changes into batches that share fixtures. A campaign can span
several batches that use the same maps or multiplayer sessions. Agree on the
boundaries and affected variants before assigning work. Keep scheduling in
the [roadmap](roadmap/jkx.md).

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
