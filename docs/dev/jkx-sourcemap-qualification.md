# JKX sourcemap campaign qualification

Group related changes into batches that share fixtures. A campaign can span
several batches that use the same maps or multiplayer sessions. Agree on the
boundaries and affected variants before assigning work. Keep scheduling in
the [roadmap](roadmap/jkx.md).

## Register checkout and publication

The public [sourcemap repository](https://github.com/mrnuku/jkx-sourcemap.git)
holds the schema 5 register. JKX pins one data commit at
`tools/jkx/sourcemap/`. Ordinary builds work without this submodule.
Initialize it before running register, inventory or dashboard checks.
From a clean JKX checkout, run

```sh
git submodule update --init -- tools/jkx/sourcemap
git submodule status -- tools/jkx/sourcemap
```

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

Use the [JKX store](../../tools/jkx/sourcemap_store.py) to load the
register with `sourcemap_store.load()` and save it with
`sourcemap_store.write(sourcemap_store.ROOT, register)`. The writer
maintains the order in `index.json` and chooses partitions automatically,
targeting 10–20 MiB. Review additions, removals and changed files together
when a partition splits. Use stable responsibility and block IDs in
evidence so it survives a change in file boundaries.

1. Create a work branch inside the submodule from the pinned commit.
   Review the data diff and run the [reproduction checks](jkx-sourcemap.md#reproduction)
   appropriate to the qualification stage. Keep retail sources, converted
   assets and local reports out of the public register.
2. Commit the reviewed data in the submodule and publish it to the public
   repository first. If contributors use a fork, wait for the data change
   to land upstream and check out the resulting public commit.
3. In JKX, stage the pointer with `git add -- tools/jkx/sourcemap`.
   Review `git diff --cached --submodule=log -- tools/jkx/sourcemap`.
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
