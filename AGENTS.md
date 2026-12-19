# openQ4 Agent Guide

This file describes project goals, rules, and upstream credits for anyone working on openQ4.

**Project Metadata**
- Name: openQ4
- Author: themuffinator
- Company: DarkMatter Productions
- Latest available release: 0.15.0 (the Multiplayer Edition)
- Withdrawn release: 0.14.0 (tag `v0.14.000`); retain historical evidence, but do not present it as an available release. Source changes after 0.15.0 are unreleased; see `docs/user/release-status.md`.
- Website: `www.darkmatter-quake.com`
- Repository: `https://github.com/themuffinator/openQ4`
- Game Sources: `src/game/` (SDK EULA), one tree for single-player and multiplayer; Awakening SP additions in `src/game/awakening/`

**Goals**
- Deliver a complete code replacement for Quake 4: a GPL-covered engine and SDK-EULA game code.
- Preserve behavior required by the shipped Quake 4 assets (base PK4s) where practical.
- Maintain full single-player and multiplayer parity with in-tree game code.
- Modernize the engine and game code while keeping stock-asset compatibility as a guiding constraint.
- Ship one game module (`game_<arch>`) that serves single-player and multiplayer, loaded in the `game_sp` or `game_mp` mode, under the one unified game directory (`baseoq4/`).
- Establish a cross-platform foundation targeting modern systems (Windows, Linux, macOS; x64 first) through SDL3 and Meson.
- Keep canonical Quake4SDK-derived game-library sources in-tree under `src/game/`, with their SDK EULA and provenance preserved.
- Keep BSE source integrated in-tree under `src/bse/` and treat it as first-party openQ4 code.

**Rules**
- Do not target compatibility with the proprietary Quake 4 game DLLs; openQ4 ships its own game modules and keeps full freedom to evolve the project.
- Treat `openQ4-game` and `openQ4-game-awakening` as archived historical references; apply all new game-library edits in this repository.
- For SDK/game-library work, edit canonical `src/game/` directly. Keep Awakening SP additive and scope campaign content/substitutions to active `q4xbase`; do not add an expansion multiplayer module.
- Keep one game tree and one game module. Do not reintroduce a second game tree, a second module or a compile-time mode switch: gate a real single-player/multiplayer difference at runtime with `gameLocal.isMultiplayer` (code that runs with a map loaded) or `gameLocal.IsMultiplayerMode()` (code that can run without one), and use `idModeCVar` for a cvar whose default differs per mode. Campaign save code and multiplayer wire code must keep their formats; see `docs/dev/unified-game-module.md`.
- Treat `src/bse/` as the canonical BSE source location.
- Build BSE into the client executable; do not reintroduce an external `openQ4-BSE_<arch>` runtime module without an explicit project decision.
- Dedicated server builds keep the disabled BSE manager path unless a change proves they genuinely need the full effect runtime.
- Keep `baseoq4/` as the single unified game directory; do not split SP/MP into separate mod folders.
- Keep repo-authored runtime overrides under `content/baseoq4/`; treat `.install/baseoq4/` as staged output rather than an editing target.
- Make every project change in the active task worktree, including small experiments, their inputs, and generated test outputs. Publish a prototype through reproducible source or tooling in that worktree.
- Ask the user before implementing or publishing a workaround. Explain the underlying cause and what the workaround would change. Continue diagnosis and direct fixes while waiting for approval.
- Keep gameplay, rendering, and asset conversion changes reproducible from versioned source, data, or maintained tooling. Implement the rule before publishing its generated results to `.install/`. Treat console experiments and manual asset edits as prototypes. Record the inputs and use the maintained build, converter, bake and staging commands to reproduce the final result.
- Convert all JK2 and JK3 assets in the native `jkxQ3Convert` tool under `src/tools/q3converter/` unless the source asset itself is tracked in this repository. For retail imports, keep parsing, declaration generation and output rewriting in the native converter. Python and installer scripts may orchestrate conversion, validate results and stage files unchanged.
- Keep `.install/` as the single playable JKX development runtime. Publish and test the current build and assets there in place. Reuse existing writable profiles and transient converter storage without creating additional playable asset trees. Preserve user saves and captures.
- Always give automated runs an existing isolated writable profile, even when they load binaries and maps from `.install/`. Never write `openQ4Config.cfg` in the package root. Interactive launchers must leave mouse sensitivity, FPS cap and VSync to the player's profile.
- Follow `docs/dev/source-layout.md` for directory placement and file naming: vendored code under `src/external/` or `subprojects/`, licence notices under `LICENSES/`, single lowercase words for first-level `src/` directories, and the naming family of the surrounding code. Do not rename inherited id/Raven files to a new style. `tools/tests/repository_path_portability.py` enforces the path rules.
- Prefer changes that match Quake 4 SDK expectations and shipped content behavior.
- Do not hardcode map-specific positions, camera poses, or waypoints in converter or gameplay logic. Read authored positions from source map data or explicit map-scoped definitions. Keep benchmark and test coordinates in fixture data or launch configuration.
- Document significant changes in the documentation and keep `README.md` accurate.
- Use `docs/dev/roadmap.md` as the single active development plan. It is the brief index: status, priorities and one line per open task. Each category's checkpoints, acceptance conditions and evidence live in `docs/dev/roadmap/<category>.md`; record progress there, and keep the index's task lines, closed lists and counts in step (`tools/tests/roadmap_index_contract.py` checks them). Keep the index brief. Extend the stable work items and acceptance gates instead of creating parallel plans or TODO backlogs. Archived plans preserve historical scope/evidence; technical contracts and acceptance registers remain supporting references, not independent scheduling authority.
- `README.md` is the players' front door. Add to it only a short, benefit-first feature bullet or player-guide link once players can use the feature. Keep implementation progress, developer contracts, validation evidence, investigation notes and per-release detail in `docs/dev/`, `docs/user/` and the release notes, never as README prose.
- Treat release changelog maintenance as part of feature completion. User-facing curated release notes belong in `docs/dev/releases/vX.Y.Z.md`, and the manual release workflow will publish that file when it exists.
- Write release notes for end users first: lead with the visible benefit, call out any action or compatibility note the reader needs, and avoid dumping internal implementation trivia unless it materially helps the audience.
- Use `builddir/` as the standard Meson build output directory for local builds and validation. The VS Code build tasks use `builddir-perf/` (`debugoptimized`) and stage it into `.install/`, which the launch configurations run.
- Never add VS Code `preLaunchTask` entries to launch configurations; launch tasks must remain direct game launches.
- `.vscode/launch.json` is generated by `tools/debug/generate_vscode_launch.py`: edit its tables and rerun it instead of editing the JSON. Every launch pins `r_renderApi` and `ui_retained 1` (the retained RmlUi interface; only the Stock UI entries set 0) and leaves `fs_basepath` to the engine's install discovery.
- Treat `.install/` as the release-style package root; stage built binaries into `.install/` and `.install/baseoq4/`.
- Keep game-module outputs available under both `builddir/baseoq4/` (direct run) and `.install/baseoq4/` (staged package).
- Keep `.install/` focused on runtime/staged content: engine executables in `.install/`, game DLLs and staged overrides/assets in `.install/baseoq4/`.
- Do not rely on `.install/` as a linker artifact store; keep compiler/linker intermediates and development-only outputs in `builddir/`.
- MSVC import libraries (`*.lib`) are not runtime requirements for openQ4 execution; prefer keeping them in `builddir/` (or other developer artifact output), not in release-style `.install/` packages.
- Use `meson install -C builddir --no-rebuild --skip-subprojects` (via `tools/build/meson_setup.ps1`) when staging `.install/` to avoid third-party subproject installs outside the package tree.
- The multiplayer smokes qualify the staged `.install/` tree, not `builddir/`. Stage the latest build before running multiplayer smokes. They refuse to run against a stage older than the build, and `OPENQ4_ALLOW_STALE_RUNTIME=1` overrides that check. The same guard, which also refuses a stage with no unified `game_<arch>` module (one from before CORE-07, whose engine asks for `game-sp_<arch>`), covers `renderer_validation_matrix.py` and `renderer_gameplay_benchmark.py`.
- `tools/build/meson_setup.ps1` compiles the in-tree game sources directly; compiler inputs must not be staged from a companion checkout.
- Use `python tools/build/meson_setup.py ...` for the JKX rebuild on Windows, Linux and macOS. It initializes the Visual Studio environment only for native Windows builds. Existing editor/packaging workflows may continue using `tools/build/meson_setup.ps1` or `.sh` until their callers and regression coverage migrate. On Windows, do not invoke raw `meson ...` from an arbitrary shell without the compiler environment.
- Write new shared build, conversion, launch, audit and benchmark orchestration in Python 3.11+ using the standard library where practical. Keep platform-specific code behind explicit platform checks; use subprocess argument arrays rather than shell-built commands. Prefer extending existing Python helpers over adding PowerShell scripts. Retain minimal `.cmd`/shell entry points only for platform integration or double-click launchers. Migrate existing scripts with behavior tests rather than bulk translations.
- Prefer platform abstractions through SDL3 and avoid introducing new platform-specific dependencies in shared engine code when an SDL3 path exists.
- Keep Meson as the primary build entry point and keep dependency management through Meson subprojects.
- Treat x64 as the baseline architecture for active support while staging additional modern architectures incrementally.
- Keep credits accurate and add new attributions when incorporating upstream work.
- Localize all user-facing UI text: never introduce hardcoded display strings in GUIs/UI code when a `#str_*` lookup is possible; add/update language-table entries whenever new text is needed.
- Follow `docs/dev/ui-visual-design.md` for all UI work. The user-authorized `idtech5-ui` replacement reconstructs Quake 4 framing, controls and symbols as editable vector art, preserves the 45-degree motif, and permits bitmaps only for complex imagery. Retain stock references for fidelity; do not add extracted proprietary art to Git. Track full runtime/editor/migration completion under UI-01 through UI-11 in `docs/dev/roadmap/user-interface.md`, with detailed acceptance in `docs/dev/ui/product-requirements.json` and `docs/dev/ui/migration-manifest.json`.
- Avoid adding engine-side content files (e.g., custom material scripts) unless absolutely required for compatibility; the goal is to run with the original game assets and only openQ4 binaries (engine + game modules, plus minimal external libs).
- Any existing custom `q4base/` content is treated as an expedient bootstrap, not a long-term solution. The goal is to remove this reliance by fixing engine compatibility issues rather than shipping replacement assets.
- For investigations, reference the log file written by `logFileName` (VS Code launch uses `logs/openq4.log`), located under `fs_savepath\<gameDir>\` (e.g. `${workspaceFolder}\\.home\\baseoq4\\logs\\openq4.log`).
- For runtime validation, use mode-specific launch tasks: use the SP launch task for single-player testing and the MP launch task for multiplayer testing.
- Automated multiplayer profiles (`renderer_gameplay_benchmark.py`, `stock_asset_baseline.py`, the dedicated smokes) keep an explicit `+set ui_autoJoin 1` so clients enter gameplay without menu input. The interactive VS Code MP launch configurations instead pass `+set ui_autoJoin 0`, which is the shipped default and starts at the join screen. Always set the value explicitly; never rely on omission, because the CVar is archived.
- Do not treat main-menu startup as sufficient validation; enter in-game/map gameplay relevant to the change before concluding tests.
- For macOS testing/debugging, use the compliant Apple-hardware VM/host workflow in `docs/dev/macos-vm-testing-workflow.md` and `tools/macos/Invoke-openQ4MacOSWorkflow.ps1`. Keep macOS installer/restore-image inventory under `E:\ISO\macos\`. Do not use Windows VMware macOS unlocker/Hackintosh-style setup guides for openQ4 automation.
- Use `.tmp/` directory in repository for any temporary files required for tasks.
- Always consider cross-platform compatibility for any changes.

**JKX title integration**
- Maintain one game DLL, shared gameplay classes and native Q4 execution. Resolve the mission title from worldspawn and actor overrides from spawn arguments. Keep asset paths independent of gameplay identity. No IsJKX gameplay abstraction.
- Prefer the owning class, then jkx:: for shared helpers. Reserve jk2:: and jk3:: for incompatible retail definitions and import adapters. Parameterize balance values. Separate materially different decisions with JK2 and JK3 suffixes. Avoid parallel class trees.
- Compare codeJK2 and code single-player sources before generalizing rules. Classify decisions as common, parameterized, specialized, exclusive, native or unresolved in the gameplay crosswalks. Preserve script source semantics and actor ownership.

**JKX gameplay ownership**
- Resolve title from world and entity data independently of Q4 session mode. Use jk2sp, jk2mp, jk3sp and jk3mp as derived variants only. Keep the existing game module, save and network boundaries.
- Keep shared mechanics in their owning JKX subsystem. Put shared campaign code under sp/, verified title-specific campaign code under jk2sp/ or jk3sp/, and future multiplayer rules under mp/, jk2mp/ or jk3mp/ as required. Keep gameplay identity independent of asset paths.
- Update the owning subsystem crosswalk and the responsibility register with ownership changes. Verify semantics before sharing same-named functions. Keep the retail source trees local and untracked.

**JKX sourcemap strategy**
- Group related reverse findings only where the same caller path, variant scope and explanation apply. Retain each target's own Git commit and digest. Use `decision` for JKX policy, `support` for dependent operations, `mixed` for policy shared with native Q4, and `unresolved` for a specific missing trace or dependency. Only independent JKX decisions can propose responsibilities. Preserve unresolved entries in the local queue.
- For JKX-first discovery run `python tools/jkx/sourcemap.py --discover-jkx` after refreshing the gameplay inventory on a clean committed `src/game/jkx/` tree. Use the local `.tmp/sourcemap/jkx.json` and `jkx.md` queues. Trace Git history and live callers with clangd-rslvr. Verify the decision, consumer and applicable variants before adding a `reverseDiscovery` record with a function digest. Mark independent unregistered responsibilities as proposals. Recheck changed bodies before updating their digests. Keep inherited and mixed policy in their own review. Discovery alone never changes a scored outcome.
- Before expanding a subsystem, refresh the inventory and run `python tools/jkx/sourcemap.py --discover`. Review the relevant entries in `.tmp/sourcemap/discovery.json` across JK2SP, JK2MP, JK3SP and JK3MP. Trace callers, consumers and variant dispatch. Same-name groups, lexical callers and crosswalk pairings are leads only. A function may contain several decisions.
- Give each independently observable decision a stable responsibility or outcome. Preserve existing IDs and historical evidence, distinguish newly discovered scope from implementation progress and avoid counting the same behavior twice. Use `source` plus `reviewed` for mapped definitions. Use the register's `discovery` section for supporting, native, excluded and proposed responsibilities as described in [JKX-R05](docs/dev/roadmap/jkx.md#responsibility-discovery). Keep unresolved and new entries pending until reviewed. Never count them as missing simply because an owner has not been located.
- Report discovery, registered implementation and baseline gameplay verification separately. Keep the milestone pending until the entire variant's scope is reviewed and approved. Refresh the compact dashboard alongside register changes. Keep the per-definition discovery queue local.
- Work in three passes unless the user requests a different order. Keep source consolidation, gameplay corrections and runtime qualification independently reviewable.
  1. Consolidate one subsystem at a time. Map pinned Raven releases, OpenJK changes and current JKX decisions at block granularity. Trace callers, state, ordering and side effects before sharing behavior. Align names and boundaries in Q4 style, keep verified common rules with their owner and dispatch real title or mode differences at runtime. Preserve behavior during extraction and check it with focused fixtures.
  2. Record discrepancies against the stable block ID and affected variants in the owning crosswalk. Link the finding from the register. Include the retail condition, actual JKX result, observable consequence, dependencies and a regression check. Prioritize corrections by gameplay impact, shared dependencies and affected variants. During consolidation, fix crashes, regressions or defects blocking reliable reconciliation promptly in separate commits. Group other related corrections in a later implementation pass.
  3. Qualify affected subsystems together through representative staged gameplay scenarios. Recheck shared paths in each affected variant. Record build identity, test conditions, results and unresolved cases separately from source review. Keep each change traceable to its own checks in the batch.
- Review implementation sharing at each JKX decision target in schema 5. Start with `"sharing": "pending"`. Keep retail relationship, observed Q4/JKX decision ownership, variant implementation status and runtime verification independent. Neither sharing nor candidate overlap changes scores. A common retail decision may have separate ports, and specialized retail functions may share native execution.
- Use [Implementation sharing](docs/dev/jkx-sourcemap.md#implementation-sharing) and the generated `.tmp/sourcemap/sharing.json` queue. Start with common decisions, then shared SP/MP and title-specific decisions, then variant exceptions. Check runtime title and mode dispatch, callers, early returns, active consumers and indirect paths across all four variants with clangd-rslvr and Git history. Split divergent branches into decision blocks first. Equal addresses, fingerprints, filenames, predicted ownership and a shared helper alone never establish shared behavior.
- Record the exact participating variants with `python tools/jkx/sourcemap.py --review-sharing BLOCK_ID --target 1 --variants jk2sp jk3sp --notes "dispatch and consumer" --evidence report.md#heading`. Use the one-based target number and actual variants for that decision. Keep other combinations explicit. Review separate mappings independently, including those referring to the same range. Recheck affected callers and targets after changes, retain prior evidence in history, and refresh the dashboard with `--write` and `--check`.
- Each schema 5 `blockMap` entry carries `subsystem` and `responsibility` matching the parent area and the part of its ID after the first dot. Give the decision a meaningful `label`. Preserve the existing block ID, history and evidence across moves, renames and rebindings. A shared physical range may serve several responsibilities. Keep names on each mapping and never infer ownership or coverage from them.
- When porting, refactoring or reconciling JKX code, recover meaningful Raven and OpenJK comments beside the corresponding JKX decisions. Preserve gameplay rationale, edge cases, intentional quirks and still-applicable FIXMEs. Verify each comment against the active code and distinguish original Raven intent from later OpenJK changes. Preserve attribution and respect source and destination licenses. Where direct transfer is inappropriate, explain the intent in your own words and reference the pinned source block in the sourcemap. Omit obsolete comments and commented-out code.
- Track source reconciliation per responsibility and variant in schema 5 of tools/jkx/sourcemap.json. Follow [Source reconciliation](docs/dev/jkx-sourcemap.md#source-reconciliation) for structure, call tree and behavior. Keep each axis pending until supported by its own evidence, including exclusions. Separate release behavior from OpenJK changes and local edits. Use the [block maintenance workflow](docs/dev/jkx-sourcemap.md#block-maintenance). Check affected targets with the warm jkx resolver before and after refactoring. Retain prior evidence and review each affected axis before accepting new fingerprints. Generated candidates never earn credit.
- Follow [JKX-R05](docs/dev/roadmap.md#jkx-rebuild-from-the-upstream-baseline) and its [Academy order and 60% review criteria](docs/dev/roadmap/jkx.md). Keep scheduling in the roadmap. The SP and MP logs are historical archives. Record new runtime evidence next to the affected subsystem finding and reference its heading from the responsibility in tools/jkx/sourcemap.json.
- Before porting a responsibility, trace its callers, decisions, state, timing and observable results in JK2SP, JK2MP, JK3SP and JK3MP. Record absent or unresolved branches explicitly. Classify retail relationships as common, parameterized, specialized, exclusive, native or unresolved.
- Record observed decision ownership separately in tools/jkx/sourcemap.json. Compare with the pinned openQ4 baseline and follow active callers. Use Q4 for an inherited decision, JKX for a mod-owned decision even when it uses native services, and Q4+JKX when both supply policy. For mixed cases record what each side decides and whether to retain or extract that policy. Split distinct decisions when they need different owners. File location, name similarity and engine calls alone never establish ownership.
- Keep Academy SP and MP ownership plans separate. Require a retail basis for Expected, matching observed ownership for Confirmed, and leave the plan Undecided when evidence is insufficient. Never use a prediction to assign a function, credit implementation, change scope or establish verification. Follow docs/dev/jkx-sourcemap.md#reproduction. Commit the compact dashboard when its totals change. Keep generated inventories, four-way candidate tables, expanded evidence and MP function listings under .tmp/sourcemap/ outside Git. Maintain JK2MP review rules in tools/jkx/jk2mp_crosswalk.txt.
- Use the warm clangd-resolverator for semantic changes. Separate behavior-preserving refactors from gameplay corrections. Update the relevant crosswalk entries, links and evidence in the same commit as each change. Preserve stable pairing IDs and dated findings. Link evolving game definitions with Markdown link titles such as [`Think`](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::Think"). Use @1, @2 etc. only to disambiguate overloads in definition order. Keep pinned retail references separate. Do not refresh unrelated reports for line shifts.
- Check decisions with focused fixtures and observable results in the staged runtime. Recheck affected variants after shared changes. Track source review, implementation and gameplay verification independently. Never infer completion from symbol matches, lines of code or passing builds. Keep unreviewed applicable work in scope.

**JKX batched qualification and reusable implementation agents**
- Default to [batched qualification](docs/dev/jkx-sourcemap-qualification.md) for sourcemap consolidation and implementation campaigns unless the user specifies otherwise. Preserve separate release and upstream integration gates.
- Per implementation commit, compare retail decisions, use warm clangd-resolverator, review staged formatting and whitespace, and update the register and owning crosswalk. Write regression fixtures with corrections. Limit executable validation to incremental Release compilation. Record pending fixture and gameplay checks against the affected blocks and variants.
- Run focused deterministic fixtures at each batch boundary. At campaign close, run all affected fixtures, full sourcemap validation and grouped live regressions against the matching staged build. Run checks early only for suspected crashes, serialization incompatibility, fundamental architectural uncertainty, blocking dependencies or explicit user requests.
- Reuse three implementation agents across batches for shared logic, single-player and multiplayer work where applicable. Assign disjoint files. The coordinator owns architecture, integration, sourcemap edits, builds, staging, commits and qualification.

**JKX Names and Class Ownership**
- All mod-owned classes use the `jkx` prefix: `jkxJedi`, `jkxWeaponSaber`, `jkxMouseDroid`. Do not use `idJKX`, `rvJKX`, `rvWeaponJKX`, or `idTarget_JKX`. Preserve inherited SDK and converter class names.
- Give every mod-owned class a separate neutral-named header and implementation in its subsystem under `src/game/jkx/`, for example `src/game/jkx/ai/Jedi.h/.cpp`. Extract mod classes from shared SDK files; do not rename inherited SDK files.
- Prefer verified retail JK2 names for runtime variables, commands, cvars, entity keys and authored animation names. Otherwise use descriptive names without redundant JKX branding, retaining meaningful native prefixes such as `r_`, `g_` and `cg_`.
- Keep `fs_game jkx`, `jkx.pk4`, shared `jkx/` asset namespaces and localization identity. Use plain entity names such as `luke`, title-qualified asset paths under `jk2/` and `jk3/`, and unbranded asset leaf names. Detect case-insensitive path and declaration collisions before publishing.
- The converter command is `jkxQ3Convert`; converter classes and namespaces remain unchanged. Update active runtime, converter, scripts, tests, packaging and documentation references together. Do not retain obsolete-name aliases or add save migration for this refactor.
- Preserve provenance through separate structural extraction/move and naming commits. Review Git rename/copy detection and blame; do not rewrite existing commit history or combine unrelated behavior changes with mechanical moves.

**JKX Rebuild: C/C++ Style**
- Prefer `idLexer` for parsing standalone text definitions. Reuse an existing `idParser` path when the format relies on its preprocessing or expression handling.
- Follow the root `.clang-format` and `docs/dev/cpp-style.md` for new and rebuilt JKX C/C++ code. Use clang-format 23.x (qualified with 23.1.7). Validate profile compatibility before changing major versions.
- For local JKX Windows builds, use the matching clang-cl, clangd and clang-format in `C:\progs\llvm-23.1.7\bin`. Pass the explicit clangd path to resolverator on startup and check its version. See `docs/dev/clangd-workflow.md`.
- Use four-column tabs, attached braces, spaced parentheses/subscripts and name-attached pointers/references. Put one statement and one variable declaration on each line. Use braces and expanded bodies for branches and loops; the ordinary for-loop header is exempt from the one-semicolon-per-line convention.
- Do not use `auto`, including range variables, structured bindings, generic-lambda parameters or `decltype(auto)`, in new/rebuilt JKX code. Use explicit types or meaningful aliases. Do not disguise deduction with decltype(expression).
- Resolve existing inferred types semantically with clangd. Preserve const/reference qualifiers, signedness, lifetime and ownership. Replace stored inferred closures with named helpers or function objects where appropriate; do not introduce blanket std::function conversions.
- Use the warm `jkx` clangd-resolverator service with `builddir/compile_commands.json` for the rebuild. Request fresh diagnostics after header changes; cached diagnostics or timeouts cannot establish a clean check. Windows clang-cl builds use `tools/build/windows-clang-cl.ini` through the Python Meson entry point. See `docs/dev/clangd-workflow.md` for commands, validated scope and remaining warnings. Keep the preserved staged JKX runtime separate from this baseline build.
- Game code and the rebuilt integrated Q3-family converter must not use STL containers, algorithms, strings, smart pointers, callable wrappers or related standard-library facilities for memory, files, timing or threading. This covers src/game/, game-owned helpers/headers compiled into the JKX game module, and the integrated converter under src/tools/q3converter/. Use existing idTech/SDK abstractions such as idList, idStaticList, idStr, idDict, idHashIndex, idMath and the native event, memory, filesystem and platform APIs.
- If an existing library class lacks a needed operation, add a narrow reusable method to that class/library with appropriate validation; keep shared extensions independent of JK gameplay. Do not add parallel JKX collection libraries or STL-backed aliases/adapters to bypass this rule. Preserve ownership, ordering, allocation and bounds behavior when replacing old code.
- The no-STL game rule is separate from formatting and explicit types. It does not require rewriting the old standalone converter reference or unrelated developer tools, and it does not require modifying third-party dependencies. Existing unported game code is not implicitly compliant; audit it before accepting the rebuilt game module.
- Formatting is layout only. It does not remove auto, split multi-variable declarations, insert required braces, rename APIs or establish semantic correctness. Keep type/behavior changes in separate reviewable stages with appropriate diagnostics/build checks.
- Before committing C/C++ changes, run clang-format 23.x against only the staged diff, using git-clang-format --staged --diff followed by git apply --cached, or equivalent staged-content/diff-range tooling with the repository .clang-format. The --staged flag alone selects input lines but can still apply output to the working tree; verify the actual index result. Operate on index content so partially staged files retain their separate unstaged edits; do not format the whole working-tree file and re-add it as a substitute. Review any formatter expansion to surrounding statements/blocks and the complete resulting staged diff. Recheck staged whitespace with git diff --cached --check. This is a commit policy, not an installed automatic hook; do not bypass review or let a hook silently stage unrelated changes. Auto/STL compliance requires the separate semantic review described above.
- Format explicitly selected rebuilt files or sections. Keep unrelated upstream lines, license blocks, macros, include order, generated/staged output and third-party/reference sources intact. Do not run a repository-wide formatter during the rebuild.
- `main` is the JKX integration and release branch on `origin` (mrnuku/jkx). The local `upstream/openq4` branch tracks `upstream/main` (themuffinator/openQ4). Keep the private mirror on `origin2`. Preserve the old feature branches as references. Review shared engine corrections on `feature/engine-fixes` before integrating them into `main`.
- Q3-family converter rebuilding belongs on feature/q3-converter, initially based on the openQ4 baseline, separately from gameplay and feature/engine-fixes. Target src/tools/q3converter/ and the existing engine tool-command path (like dmap), with idTech libraries and no STL in the rebuilt integrated converter. It is a reusable engine tool, not part of the game DLL. Keep shared Q3-family conversion separate from explicit game/format adapters; initial reference coverage is Raven JK2/JK3, not a claim of support for every Q3-based game. Keep conversion independent of loaded campaign state; use explicit owned output paths and read-only retail inputs. No placeholder command or DLL establishes completion.
- Preserve the complete codex/jkx-lighting-experiments reference in rebuild scope, including lighting/grid conversion, projector trimming, light tags/subgroups and diagnostics. Port each component to its owning feature branch with explicit types and focused evidence; do not omit lighting or import the old compressed implementation wholesale. feature/build-tooling owns Python/Meson/analysis tooling; feature/jkx-mod and feature/jkx-gameplay root at their qualified dependencies. Integrate qualified changes into `main`.
- New feature branches use the feature/ prefix (for example feature/q3-converter and feature/engine-fixes). Reserve `main` for JKX and `upstream/openq4` for pristine upstream history. Historical codex/* reference branches remain intact.
- For upstream integrations, run `git fetch upstream`, switch to `upstream/openq4` and run `git merge --ff-only upstream/main`. Switch back to `main` and run `git merge upstream/openq4`. Review conflict resolutions against both parents, especially shared functions. Qualify the configured Windows clang-cl Release build including native test targets, run affected fixtures, stage matching binaries and packages in .install, and enter Kejim Post in the isolated background profile. Record the upstream revision and results in the roadmap.
- Put new JKX-only player behavior in its owning subsystem with small calls from the shared SDK. Extract existing behavior when a concrete recurring conflict warrants it.
- Track remaining rebuild stages in `docs/dev/roadmap.md`. The specimen under `docs/dev/style/` demonstrates layout only; it is not runtime/game code.

**.install/ Folder Layout (Staging Target)**
- `.install/` is the runtime package root used by local staging and `fs_cdpath` overlays.
- Keep executable/runtime artifacts here (for example `.install/openQ4-client_x64.exe`, `.install/openQ4-ded_x64.exe`, `.install/baseoq4/game_x64.dll`).
- Stage editable override content under `.install/baseoq4/` (for example GUI scripts in `.install/baseoq4/guis/`).
- Avoid shipping build-only linker artifacts in `.install/`; keep `*.lib` in `builddir/` unless intentionally producing a developer SDK artifact set.

**Stable Test Executable Paths**
- Use the primary display and borderless fullscreen for interactive JKX launches.
- For visual JKX verification, use an isolated 1920×1080 windowed background run without activating the window or changing display settings. Skip RoQs and in-engine cinematics unless they are the subject of the check. Remove NPCs from the diagnostic session when the check does not need them. Inspect the captures and share the relevant images in the reply. Start an interactive session for the user only when requested.
- Reuse executable paths across runtime tests so Windows Firewall permissions remain useful. Rebuild and stage in place; do not create a new executable name or launch directory for each task, timestamp, or run.
- Keep the active Kejim maps and converted assets in `.install/jkx/`, with the campaign manifest in `.install/`. Launch the staged maps directly. Reuse the shared image cache and one fixed writable scratch profile for ad hoc JKX checks. Replace superseded generated variants in place and retain only the evidence needed to reproduce an unresolved difference.
- Use `.install/openQ4-client_x64.exe` and `.install/openQ4-ded_x64.exe` for ordinary Windows testing, with the existing mode-specific launch options. Re-stage the current build and matching runtime modules before testing.
- Isolate each test's writable configuration, saves, logs, and captures under `.tmp/<task>/` using supported filesystem options; test-data isolation must not require copying the executable.
- When a comparison, stock-only probe, architecture, or build configuration genuinely requires a separate runtime, reuse a small set of fixed project-local locations, such as `.tmp/runtime/baseline/` and `.tmp/runtime/candidate/`. Keep each executable with its matching modules, record the tested build identity, and coordinate use so another task cannot replace a runtime during a test. Retain these reusable locations across tasks; clean disposable test data separately.
- Apply the same convention when adding or updating test harnesses. Resolve recurring firewall prompts through stable launch paths; do not disable the firewall or its notifications, add broad exceptions, or modify firewall rules without the user's explicit instruction.

**Development Procedure (Correct Direction)**
1. Develop against the installed Quake 4 assets only (base PK4s), not repo `q4base/` content.
2. Prefer launching from the repo `.install/` directory so locked `fs_cdpath` targets staged openQ4 overlays; use a different working directory only when intentionally testing stock-only behavior.
3. If something is missing or broken, fix the engine/game/loader/parser rather than shipping new material/decl/shader assets.
4. If engine-side shaders are needed, prefer internal defaults or generated resources that ship with the executable.
5. Re-run Procedure 1 after each fix to verify clean initialization without custom content.

**Release Changelog Workflow**
1. Treat release-note maintenance as part of the definition of done for any shipped user-facing, packaging, compatibility, input, rendering, or platform change.
2. Keep candidate release material current in `docs/dev/release-completion.md` while work is in progress.
3. Before cutting or re-cutting a release, create or update `docs/dev/releases/vX.Y.Z.md` with polished release notes intended to be read directly by players and package users.
4. Prefer a clean Markdown structure with short sections such as `Highlights`, `Upgrade Notes`, and `Change Log`, using concise bullets that scan well on GitHub releases.
5. Write in benefit-first language: explain what changed, why it matters, and whether the reader needs to reinstall, replace files, or rebind anything.
6. Keep curated notes free of internal-only clutter such as source paths, temporary investigation details, or commit-by-commit noise unless that detail is genuinely useful to the release audience.
7. If no curated file exists, the manual release workflow falls back to the generated commit-history notes; treat that fallback as a safety net, not the preferred release presentation.

**Procedure 1 (Debug Loop)**
1. Launch using the correct mode-specific task (`SP` launch task for single-player, `MP` launch task for multiplayer).
2. Close the game after 3 seconds.
3. Read `fs_savepath\<gameDir>\logs\openq4.log` (commonly `${workspaceFolder}\\.home\\baseoq4\\logs\\openq4.log`).
4. Identify errors and warnings to resolve.
5. Resolve the errors and warnings.
6. Repeat until clean.

**Planned Review**
- Strong preference to review and reduce `q4base/` usage, file-by-file, until the engine runs cleanly without any repo content overrides.

**References (Local, Not Included In Repo)**
- Quake 4 SDK: `E:\_SOURCE\_CODE\Quake4-1.4.2-SDK`
- Quake 4 asset source: `E:\_SOURCE\_ASSETS\Q4`
- Upstream engine base (local folder name retained): `E:\_SOURCE\_CODE\Quake4Doom-master`
- Quake 4 BSE (Basic Set of Effects): `E:\_SOURCE\_CODE\Quake4BSE-master`
- Quake 4 engine decompiled (Hex-Rays): `E:\Repositories\Quake4Decompiled-main`
- Quake 4 installation (Steam, 1.4.2, includes `Quake4Ded.exe`): `E:\SteamLibrary\steamapps\common\Quake 4`

**Upstream Credits**
- [Emile Belanger (emileb)](https://github.com/emileb): original Android, SigmaTouch and GLES support; see `docs/dev/android-gles-integration.md`.
- [rebelancap](https://github.com/rebelancap): the openQ4-ios iPhone, iPad and Apple Vision Pro port, adopted under IOS-*; see `docs/dev/ios-port-integration.md`.
- Justin Marshall, including recovering and publishing Quake 4: The Awakening.
- Robert Beckebans.
- id Software.
- Raven Software.
- Ritual Entertainment, with Raven Software, for Quake 4: The Awakening.

