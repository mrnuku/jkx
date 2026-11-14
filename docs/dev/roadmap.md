# openQ4 development roadmap

> **Development status:** This document describes the current source tree and its evidence, not the contents of the latest available 0.13.2 package. The 0.14.0 release was withdrawn. See [release status](../user/release-status.md).

Updated 23 October 2026. Stage-one implementation and tested source:
`7674acef91c2653e8c6153ae11e7b158c05e52ff`. The
[baseline evidence record](baseline-evidence.md) binds current native tests,
windowed gameplay and original-content controls to their exact source, binaries
and assets. Historical findings retain their original evidence scope; source-only
risks and remaining device/performance qualification are identified separately.

This is the single active development plan for openQ4. It consolidates the
outstanding implementation, integration, compatibility and release qualification
work across the engine, games, renderers, platforms and tools. Work should extend
the current implementation and close its remaining gaps while preserving retail
Quake 4 behavior and the supported package layout.

The [planning archive](archive/2026-10-18/README.md) preserves the previous plans,
proposals and their evidence. Historical checkboxes and instructions there do not
set current priorities or establish present support. Technical contracts, visual
specifications, requirement registers, format policies and test procedures remain
in force where this roadmap incorporates them. They provide detail and evidence;
future work and decisions are coordinated here.

## How to use this roadmap

- Keep task IDs stable. Record implementation commits, exact tested package,
  evidence and remaining limitations against an item before closing it. Split an
  item if implementation is complete but its qualification remains open.
- **P0** establishes safety, truthful scope and the evidence needed by other work.
  **P1** closes functional or qualification gaps in the intended product.
  **P2** completes broader functionality and measured quality improvements.
  **P3** is a deferred design decision or optional expansion, not a release promise.
- **Implementation** means code is missing; **integration** means relevant code
  exists outside the active source or is not connected to the production path;
  **qualification** means a scoped implementation exists but needs the stated
  evidence; **decision** means scope or compatibility policy must be settled first.
- All unchecked items remain open. A capability described as implemented below
  should not be rebuilt merely because an older plan calls it missing.
- Priorities order work within the selected delivery scope; they are not a promise
  that every P1 item ships in the next release. Select an explicit release subset
  with its dependencies, exclusions and rollback policy before implementation.
  Optional platforms/features do not block unrelated supported configurations.
- Close implementation and qualification separately. Each selected item needs an
  accountable workstream, exact source entry points, a failing/reproduction case
  where applicable, regression checks and the evidence required for its exit.
  Existing source-token checks establish contracts, not behavior or timing.
- Keep completed release material in [release completion](release-completion.md)
  and polished player notes in `releases/`. Those are release records, not a
  second development backlog. Keep the [capability matrix](engine-capability-matrix.md)
  and [platform support matrix](platform-support.md) aligned with accepted evidence.
- GitHub issues retain reports, reproductions and contributor discussion; PRs
  retain proposed changes and review. Link them to the work items here. A partial
  fix or merged PR does not close a report whose remaining symptoms are unproven,
  and a request for reporter evidence is not grounds for automatic stale closure.

## Report and contribution traceability

Reviewed 18 October 2026. These links connect the open reports and contributions
to the existing workstreams; they do not create separate schedules or promise a
release. GitHub remains the source for subsequent discussion and PR/check state.

| Report or contribution | Owning work and remaining acceptance |
| --- | --- |
| [#168: disappearing menu text after preset changes](https://github.com/themuffinator/openQ4/issues/168) | UI-01/UI-07, REN-04: the earlier glyph reload fix is partial evidence; qualify current GL/Vulkan preset changes and seek confirmation of the intermittent symptom. |
| [#169: resolution scaling affects menus](https://github.com/themuffinator/openQ4/issues/169) | REN-04/UI-07: reproduce the recorded softened/cropped UI in current stock and retained routes; require native-resolution 2D output through scale changes and restart. |
| [#170: weapon effects, sound and reload animation](https://github.com/themuffinator/openQ4/issues/170) | Q4-03/AUD-01/HF-04: preserve the merged BSE sound-diversity fix; identify and qualify each remaining weapon/effect/animation symptom separately. |
| [#181: rebuilt hub2 cannot load](https://github.com/themuffinator/openQ4/issues/181) | CORE-05: the compiler allocation crash was fixed by #182; oversized runtime surfaces and silhouette warnings remain. |
| [#183: machinegun transparency](https://github.com/themuffinator/openQ4/issues/183) | Q4-01/VK-04/REN-08: establish exact version, backend, settings and assets before assigning a rendering cause; qualify matching GL/Vulkan views. |
| [#184: Tech Li at the hangar1 lift](https://github.com/themuffinator/openQ4/issues/184) | Q4-02: #189 addresses an unreachable-patient stall, but the reporter's exact save and progression still need confirmation. |
| [#185: GOG offline installation on macOS](https://github.com/themuffinator/openQ4/issues/185) | PLAT-04/REL-01: provide extraction/path guidance and qualify the reporter's installer/package combination; do not imply that openQ4 imports Windows installers. |
| [#186: subtitles](https://github.com/themuffinator/openQ4/issues/186) | AUD-07/UI-02/UI-04: define supported dialogue text, timing, localization and accessible display coverage. |
| [#187: dialogue volume](https://github.com/themuffinator/openQ4/issues/187) | AUD-06/UI-01: independent spoken-dialogue gain with real mixer classification and persistent settings. |
| [#173: high-DPI menu cursor PR](https://github.com/themuffinator/openQ4/pull/173) | UI-02/PLAT-05: preserve controller-to-mouse handoff and console ownership; requalify against current routing. |
| [#180: GUI save migration PR](https://github.com/themuffinator/openQ4/pull/180) | Q4-05/Q4-07/UI-09: preserve scripted values and evaluation flags through subsequent GUI updates; validate both legacy and retained presentation. |
| [#189: medic approach watchdog PR](https://github.com/themuffinator/openQ4/pull/189) | Q4-02: bounded stall recovery, SP/MP parity, restore behavior and normal heal/progression regression; does not by itself prove #184 resolved. |
| [#190: numeric clipboard harness PR](https://github.com/themuffinator/openQ4/pull/190) | CORE-04/GOV-02: mock-interface fix merged; the subsequent atlas math-include fix passes locally. Complete fresh CI without suppressing checks; neither fixture fix alone qualifies the full product. |

## Current baseline to preserve

| Area | Current implementation and boundary |
| --- | --- |
| High refresh | Rendering is decoupled from exact 60 Hz scheduling. Camera, view weapon, eligible world transforms and skeletons interpolate; local multiplayer body presentation, ordinary joint modifiers, clock-phase correction and weapon GUI, muzzle-flash and flashlight lights are aligned. Alternate views, client debris and active ragdoll poses share the clock, and opt-in late look turns the drawn view toward unapplied input. Remote actors and the recorded exclusions in the [presentation owners contract](presentation-owners.md) remain separate work. |
| Game time | Ordinary game code advances in 16 ms steps. Network game timestamps deliberately use that same clock while scheduling uses the exact 60 Hz ladder. Do not apply a global 16-to-16.667 ms conversion as a presentation fix. |
| Vulkan | Stable supported opt-in on Windows x64 following the October NVIDIA/Intel qualification; experimental on Linux and macOS. OpenGL remains the desktop default and `best` selection. Historical failed runs remain evidence for their specific builds and conditions. |
| Modern rendering | Native GL/Vulkan PBR is default-on for authored PBR materials; stock materials stay classic. Shared classic rendering domains exist but remain default-off. Aggregate modern-visible lighting still has `MODERN_LIGHTING_PARITY_PROVEN_DOMAINS=0`; these are different promotion decisions. |
| Temporal rendering | Automatic TAAU supports subnative bilinear/bicubic scaling and dynamic resolution on eligible desktop GL/Vulkan paths; crop/nearest modes and VR are excluded. Rigid, skinned and first-person weapon motion vectors and reactive effect coverage exist. Dynamic resolution and GPU skinning remain opt-in. GLES has no temporal resolve. |
| VR | The active source implements OpenGL PC OpenXR, stereo, tracked input, room scale, crouch, two-handed aiming, haptics, comfort controls and vehicle views. Vulkan/EGL/Quest work is recoverable from archived history, not active implementation. Real-headset qualification remains open. |
| Android | Experimental ARM64/API 24+ GLES3 client, SDLActivity host, in-tree game modules, signed APK/release verification and dependency licensing are implemented. Device qualification and integration of archived onboarding/touch/lifecycle work remain open. |
| UI | Many retained screens and HUDs now run by default. The register preserves 349 rows, 310 active requirements and 39 superseded rows. UI-10 reconciled retail/base/Awakening mounts to 358 source/include-bound variants; all remain unaccepted for migration. Historical hashes and invalidated inventory acceptance are preserved. |
| Retail and Awakening | Canonical SP/MP sources and BSE are in-tree. Awakening is additive SP content under `q4xbase`, not a separate multiplayer module. Retail decl and BSE audits have already resolved extensive earlier gaps. |
| Multiplayer | Dual-stack networking, pure asset checks and bounded rcon2 exist. Actual MP defaults are `net_mpLagCompensation 0` and `net_mpPredictMode 0`; the player networking guide now agrees. `RemoteExtrapolationMS()` is still a zero placeholder because the server cannot observe the client's prediction choice. Retail 2.85 interoperability is outside the current openQ4 2.41 protocol contract. |
| Platforms | Windows x64 and Linux x64/Steam Deck are first-class platform targets; macOS arm64 and Linux ARM64 are previews; Windows ARM64 and Android are experimental. Renderer tiers are separate from platform tiers. |
| Foundations and tools | The bounded job service, worker DDS prefetch, generated-cache experiments, native dmap/AAS commands, save-format compatibility readers and experimental map workspace already exist. Their remaining scope is defined below. |

## Delivery sequence and dependencies

| Stage | Work to conduct | Exit condition |
| --- | --- | --- |
| 1. Establish the current baseline — complete | GOV-01 through GOV-03, HF-01/HF-02, Q4-01, UI-10; scope/recovery review for VR-01/VR-06 and AND-01 | Current-source ownership, clocks, compatibility inventory, tests and evidence identities agree. [Closure evidence](baseline-evidence.md) retains reproduced failures and later-stage qualification limits. |
| 2. Close product gaps — in progress | UI-01/UI-02 plus the first UI-06 editor round trip, UI-07 measurements and UI-09 toolkit work, then UI-03/UI-04 at accepted scope; Q4-02 through Q4-05/Q4-07, MP-01 through MP-08, AUD-01; selected VR-01/VR-06 and AND-01/AND-03 scope | Required player flows work through the intended UI and runtime; remaining unsupported cases are explicit and fail safely. |
| 3. Improve motion and rendering | HF-03 through HF-08, VK-01 through VK-07, REN-01 through REN-08 | Visible gameplay meets declared correctness, latency and frame-time budgets with rollback paths intact. |
| 4. Complete tools and broader quality | Remaining UI-06 scope, CORE-01 through CORE-06, remaining P2 items; TOOL-01 through TOOL-04 only when the paused map-editor work resumes | Authoring and runtime workloads meet their stated completion gates; optimizations are justified by measurements. |
| 5. Qualify packages and promote scope | PLAT-01 through PLAT-05, REL-01 through REL-04, UI-07/UI-08/UI-11, VR-02, AND-02 and selected AND-05 scope | Exact release packages pass the selected platform, device, gameplay, visual and human acceptance matrix. |

Independent workstreams may proceed together. GPU/renderer optimization depends on
the current timing and workload baseline; UI cutover depends on its complete
requirements and migration evidence; support promotion depends on physical device
and final-package evidence. Optional P3 work never silently becomes a prerequisite
for shipping an already supported configuration.

These stages apply to each delivery increment, rather than deferring all testing
to a final project-wide phase. Important dependencies are:

| Work | Required predecessor or boundary |
| --- | --- |
| Full UI migration/cutover | UI-10 refreshed inventory and resolved scope; a real SYSTEM editor round trip and RmlUi decision at `GATE-003`; shared toolkit/editor qualification at `GATE-004`; UI-11 evidence-controlled acceptance. Working screens may continue to improve before full-product acceptance. |
| Remote-player smoothing or lag-compensation promotion | HF-01 and MP-07 must define the displayed remote pose, extrapolation and server rewind together. Do not enable both corrections independently. |
| Vulkan/Quest VR integration | VR-06 fault-safe lifecycle and current renderer/module contracts; Android variants also need AND-01 packaging/verifier work. Existing GL headset qualification can proceed independently. |
| Android sustained operation | AND-02 includes AUD-03/CORE-03 aggregate memory and cancellation behavior, not only renderer FPS. |
| Modern-renderer promotion | Each REN-01 shared-domain gate is separate from REN-02 aggregate visible-lighting ownership. Keep their defaults and rollback decisions independent. |

## Governance and baseline evidence

- [x] **GOV-01 — P0, qualification: reconcile current scope and defaults.** Audit
  current source, capability/support claims and remaining historical findings.
  Classify each as reproduced, resolved, intentionally unsupported, qualification
  pending or optional. Preserve old failure records without presenting them as
  current failures. Correct stale reference/player documentation against the
  actual shipped defaults, beginning with multiplayer prediction/lag compensation
  and audio distance units; a documentation claim must not drive an unqualified
  default change. Close when every supported configuration and promoted default
  has an identifiable current evidence owner. Completed: the
  [configuration/ownership table](baseline-evidence.md#current-defaults-and-accountable-workstreams),
  capability/platform matrices, multiplayer guide and audio contract now agree
  with source; no unqualified default or support tier was promoted.
- [x] **GOV-02 — P0, implementation and qualification: recover missing regression
  coverage.** Review the imported game-history tests, beginning with
  `presentation_interpolation_contract.py`, now restored in this checkout.
  Restore/adapt relevant contracts to in-tree SP/MP and add executable clock/state
  tests where source-token checks are insufficient. Preserve licensing/provenance.
  Map the missing historical tests to current coverage first; restore behaviors
  that are untested, not obsolete filenames or duplicate token assertions. Verify
  test discovery, native suite registration and CI actually execute the checks.
  Close when validation runs those checks without either archived companion repo.
  Completed: [83 historical entries mapped](game-test-coverage.md), 74 relevant
  Python contracts/compiled fixtures recovered, production native clock and
  platform probes registered with Meson and push/PR CI. The current Windows
  Meson run passes all 184 tests; Linux portability/checksum probes pass in WSL.
- [x] **GOV-03 — P0, qualification: bind results to the actual workload.** Record
  source revision, staged binary hashes, backend/device/driver, map/entity filter,
  camera, settings, capture mode and sample interval. Keep hidden offscreen,
  visible-window, software-rendered and physical-device results distinct. Retain
  failed reports alongside reruns. Use current benchmark and support-evidence
  machinery instead of creating incompatible parallel acceptance formats.
  For timing comparisons declare warmup, sample size, run ordering, measurement
  overhead and acceptable noise/tolerance before testing; retain distributions
  and failures rather than promoting a single favorable average. Completed:
  [baseline workload/timing policy and report hashes](baseline-evidence.md)
  retain clean-source runtime identities, original media, overlays, cameras,
  capture modes and failures using the existing harness formats. The current
  visual controls make no before/after performance claim.

## High refresh presentation and input

Sources: [historical high-refresh scope](archive/2026-10-18/high-framerate-rendering-plan.md),
[temporal presentation](temporal-presentation.md), and current
`src/game/Game_local.cpp`, `src/framework/async/AsyncServer.cpp` and
`src/framework/UsercmdGen.cpp`.

- [x] **HF-01 — P0, decision and qualification: specify clock ownership.** Preserve
  exact scheduling versus the current 16 ms game/snapshot clock unless a separate
  gameplay-timing project is accepted. Specify wall, usercmd, game, prediction,
  pose, material/effect, UI, audio and capture time; cover slow motion, competitive
  pause, ordinary SP pause and Arena freeze. Test long-run timestamp agreement,
  event ordering and unchanged gameplay across presentation caps. Completed:
  [clock ownership contract](presentation-clock.md), one-million-tick production
  scheduler/SP/MP/network agreement and deterministic event/state fixtures across
  presentation caps. Full game replay and physical pacing remain HF-06/HF-07.
- [x] **HF-02 — P1, implementation: improve fractional presentation precision.**
  Replace or justify millisecond-quantized draw-phase sampling using one
  high-resolution monotonic tick-phase source and one frozen scene sample. Keep
  established integer timestamp APIs at their boundaries. Test 16/17 ms scheduling,
  non-divisor refresh rates, jitter, catch-up, missed ticks, resets and clock wrap;
  verify no accumulated phase error or authoritative state mutation.
  Include VR smooth-turn/frame deltas and distinguish the host clock from XR
  predicted display time. Completed: shared monotonic fractional SP/MP policy,
  one frozen phase per scene, unchanged integer API boundaries and high-resolution
  XR host deltas. Native/pause tests and 256 live samples each in SP and MP pass;
  see the [clock contract](presentation-clock.md) and [evidence](baseline-evidence.md).
- [x] **HF-03 — P1, implementation: finish low-latency look presentation.** The
  optional `GetPresentationViewDelta()` sampler had no game-side consumer.
  Integrate a defined presentation-only path for mouse and applicable controller/
  gyro input, respecting sensitivity, zoom, filtering, recoil and UI ownership.
  Define displayed aim versus authoritative firing, prevent double consumption and
  keep collision/network commands authoritative. Measure input-to-display latency
  as well as smoothness; previous-to-current interpolation has a deliberate delay.
  The existing helper deliberately omits filtering; choose and test a filtered-
  versus-late-look policy. Define same-fire-frame muzzle/tracer/impact alignment
  for stock and `launchFromBarrel` weapons before enablement. Cosmetic correction
  must not alter authoritative traces, damage, projectile spawns, network events
  or RNG. Test rapid turns, zoom, movers and prediction recovery with identical
  authoritative command/event replay. Completed, opt-in (`in_presentationView 0`
  default): an absolute-angle engine sampler (game API 54) covering mouse, gyro,
  look keys and sticks without consuming input, and one frozen per-draw SP/MP
  correction that turns only the drawn eye and what it holds. Filtered input keeps
  the authoritative view; aim, firing alignment and exclusions are defined in the
  [presentation owners contract](presentation-owners.md). The native pipeline
  test, mutation-checked contract and live SP probe show input consumed once
  (turn rate within 0.03% in both modes), the drawn view equal to the sampled input
  within 0.007° and about 16 ms of delay removed. Live MP, zoom, mover and
  prediction-recovery runs and physical latency moved to HF-08.
- [x] **HF-04 — P1, implementation and qualification: close remaining visual
  ownership gaps.** Inventory muzzle-flash lights, independent weapon effects,
  unbound client models, world BSE, trails, debris, fractures, active articulated
  figures and stateful joint modifiers. Reuse completed GUI-light, bound-effect and
  projectile fixes. Implement bounded draw-only owners with spawn/age/sound events
  executed once, or record a precise release exclusion. Test moving/rotating
  carriers, attachments, terminal projectile states and restore/reconciliation.
  Completed: draw-only owners for the view muzzle-flash light and flashlight,
  unbound client debris, brass and gibs with their trails, and active AF
  (ragdoll) poses blended between their two authoritative samples; every other
  category has a recorded disposition in the
  [presentation owners contract](presentation-owners.md). Live SP counters show
  99% of ragdoll draws blended and thrown barrel debris interpolated, with no
  errors; all new state is transient. A by-eye review moved to HF-08.
- [x] **HF-05 — P2, decision and implementation: alternate views and remote
  actors.** Define cinematic, private/security, third-person, spectator and nested
  camera smoothing with cut/discontinuity rules. Keep remote-player interpolation
  separate from the generic entity pass until snapshot smoothing, server rewind
  and visible aim agree. Local-body admission is already implemented and needs
  regression coverage, not reintroduction. Qualify vehicles and joint-bound cameras.
  Depend on MP-07's prediction/rewind contract before changing remote poses.
  Completed: cinematic and private cameras, third person (on foot and in
  vehicles) and the death camera are sampled once per tick and drawn on the scene
  clock. They restart on authored cuts, camera or kind changes, skipped ticks,
  jumps and non-interpolable carriers. Decision: while the local client plays,
  remote bodies stay on the tick, because MP-07 rewinds by the displayed pose age
  and a draw-phase delay would need a protocol change. A spectating client,
  which fires nothing, draws remote bodies, the followed player's third person
  and the death camera on its camera's clock. Both rules are contract-pinned
  beside the local-body admission. Vehicle cockpit eyes are bounded to under
  0.05 units against their interpolated cockpit, and nested monitor views keep
  their static cameras; see the
  [presentation owners contract](presentation-owners.md). By-eye review of
  cut-heavy cinematics and cockpits is HF-08.
- [x] **HF-06 — P1, qualification: preserve cross-system presentation.** Exercise
  TAA history/motion vectors, shadow caches, BSE multi-view servicing, retained UI,
  demo/AVI clocks, audio, VR and save/map resets together. Verify repeated draws and
  stereo/subviews do not rerun Think, prediction, scripts or effect events and that
  presentation buffers remain valid for their actual renderer lifetime.
  Account for intentional current bypasses: `PreparePlayerSceneForRender` skips
  demo/timedemo playback, altered tic rates prevent fractional animation, and
  noninterpolated cameras return the scene to authoritative time. Define game/
  network-demo, render-demo and timedemo behavior separately; preserve deterministic
  playback/benchmark meaning before extending smooth presentation to those paths.
  Progress: per-system behavior, including the separate game/network-demo,
  render-demo, command-demo and timedemo rules, is defined in the
  [presentation owners contract](presentation-owners.md); new owners are transient
  and contract-tested against Think, physics, sound and effect creation. A
  diagnostic guard now counts event dispatch, script threads, entity physics and
  effect spawns that start inside a prepared draw, and the runtime harness fails
  on any. Effects BSE starts while the renderer services it (particle impacts,
  nested segments; once per particle or effect step) are counted apart. Every
  SP and MP case on 24 October counted none. A session that records a render
  demo under late look, then plays it back with `timeDemoQuit`, captured and
  played back cleanly. Stereo draws from the in-tree OpenXR test runtime (2,340
  frames) and a remote-camera monitor drawn in every frame also counted none.
  Completed: one session ran temporal AA, shadow maps, late look, retained UI
  and audio together, through a save and load, a `vid_restart` and an AVI
  capture. All four captures recorded 256 interpolated late-look draws, with no
  gameplay in any draw and no errors, so presentation state reseeds across map
  resets and renderer restarts. Frames taken mid-turn under TAA and late look
  show no ghosting. Viewing in motion on the reference display and a physical
  headset run move to HF-08 and the VR track.
- [ ] **HF-07 — P1, qualification: establish supported frame-rate behavior.** Declare
  target hardware/scenes/settings and latency/p95/p99 budgets for 240 Hz (4.17 ms
  frame interval); retain 360 Hz (2.78 ms) as experimental until qualified. Include
  30/60/120/144/165/240/360 and uncapped, VSync/VRR where available, low-FPS catch-up,
  menu/loading/background policy and preset/Steam Deck overrides. Verify physical
  motion and pacing; a cap, average FPS or hidden capture alone cannot close it.
  Progress: targets, budgets and the measurement procedure are declared in the
  [presentation owners contract](presentation-owners.md), with
  `presentation_look_runtime.py` for engine-side latency and smoothness; its
  `pacing` case runs the cap matrix and judges 240 Hz against the budget, but
  only operator-declared `--reference` runs qualify. An occluded window on a
  loaded machine presented 57 Hz (GL) and 15 Hz (Vulkan) at a 240 cap. A later
  engine-side matrix held 30/60/120/144/165 and reached 189–204 Hz at 240 (p95
  7.2–8.5 ms). On that laptop (hybrid graphics, 240 Hz panel) preparing a draw
  costs 0.35 ms of a 5 ms frame, and vsync settles at 138 Hz. The declared
  frame-rate policy (hidden-window, loading and preset caps) is contract-pinned,
  and a hidden window capped at 240 measured 60.0 Hz.
  Physical runs on the desktop reference remain.
- [ ] **HF-08 — P1, qualification: late look and alternate views in play.**
  Run late look in live MP (listen host and remote client, prediction recovery),
  zoomed, on lifts and trams and through rapid turns, and measure physical
  input-to-display latency on the HF-07 reference before any change to the
  `in_presentationView 0` default. Review cinematic, security-camera, third-person
  and death-camera smoothing and cuts, ragdolls, debris, the view lights and
  temporal AA under late look by eye. Engine-side evidence alone cannot close it.
  Progress, 24 October: loopback listen-host and remote-client runs consumed
  input once with late look off and on (−220.00 ±0.01°/s) and drew the input
  sampled for each draw (p95 0.0001°), removing about 16 ms in both. The
  frame-to-frame residual fell from 0.26° (host) and 1.17° (client) to 0.08°.
  Spectating and a walker cockpit entered by script were also exercised (the
  cockpit is linear within each tick to 0.0001°); see the
  [presentation owners contract](presentation-owners.md). Zoomed (railgun,
  50% sensitivity), riding a lift and a remote client losing 5% of its packets
  showed the same: input consumed once, the drawn view equal to the input
  sampled for the draw, and about 16 ms removed. So did a remote client under
  40 ms latency, 10 ms jitter and 5% loss each way, confirmed by `netImpairment`
  after the join. Rapid turns at 2200°/s consumed input once and cut the
  frame-to-frame residual from 4.67° to 0.09°. Physical latency now has its instrument:
  `com_latencyFlash` paints the first frame after a fire press for click-to-photon
  sensors (procedure in the owners contract). Late look stays excluded in vehicles by decision, because
  vehicles turn under their own rate limits (a walker turned 196°/s for a
  220°/s input). Physical latency and the by-eye review remain.

## Vulkan rendering

Sources: [Vulkan gap history](archive/2026-10-18/plans/2026-09-20-vulkan-gap-closure.md),
[frame pacing](vulkan-frame-pacing.md), [device selection](vulkan-device-selection.md),
[authored programs](vulkan-material-programs.md), [HDR](vulkan-hdr.md), and
[point-shadow evidence](vulkan-point-shadow-parity.md).

- [ ] **VK-01 — P1, qualification: extend the supported driver/platform matrix.**
  Preserve Windows x64 NVIDIA/Intel support and qualify AMD, physical Linux GPUs
  and MoltenVK on real Apple hardware separately. Cover stock SP/MP, restarts,
  device/surface loss, resize, captures, long sessions and final-package budgets.
  Software Vulkan CI remains useful regression evidence but cannot promote a
  physical platform or change `best` by itself.
- [ ] **VK-02 — P1, investigation and qualification: visible presentation pacing.**
  Reproduce the hybrid-adapter/power-state conditions using current foreground
  windowed workloads and unchanged budgets. Separate host scheduling, fence waits,
  GPU execution and display presentation. Hidden Vulkan now renders offscreen;
  use actual presentation evidence for queue/latency claims and retain the older
  failure conditions. Close with repeated direct/hybrid-adapter results meeting
  the declared budget, or a reviewed support-scope limitation tied to retained
  reproduction evidence. Merely recording an exception does not qualify a failing
  configuration as supported.
- [x] **VK-03 — P1, implementation: finish bounded device admission and recovery.**
  Audit fixed-size instance/extension enumeration, optional extension truncation,
  the explicit-device index limit and retry after later resource/device creation
  failure. Preserve explicit adapter selection. Exercise incomplete/error/capacity
  driver responses, automatic fallback, repeated restart and resource cleanup.
  Completed, 23 October: [complete inventories and adapter retry](vulkan-device-selection.md#complete-inventories-and-adapter-retry-23-october-2026-vk-03)
  replace every fixed-size or truncating list (probe layers/extensions, renderer
  instance and window extensions, the optional device-extension lookup, present
  modes, an eight-image swapchain cap) with complete, fail-closed inventories.
  Automatic starts resume on the next compatible adapter after a logical-device,
  swapchain or resource failure (bounded to four); explicit `r_vkDevice` choices
  never substitute and accept indices to 255. 107 native fake-driver cases, the
  production startup route against adapter doubles and hardware drills
  (`r_vkStartupFailureDevice`) on NVIDIA/Dozen/Intel cover it; three repeated
  `vid_restart`s in airdefense1 held Vulkan memory at the same blocks and
  allocations. Physical AMD, Linux and MoltenVK qualification stays under VK-01.
- [ ] **VK-04 — P1, qualification and targeted implementation: authored material
  parity.** Expand executable GLSL/ARB and VFS-override coverage across mixed and
  custom lighting, alpha/translucent receivers, animated models, texgen, decals,
  `_currentRender`/`_currentDepth`, offscreen views and reloads. Implement reproduced
  missing semantics; do not recreate the existing program translator/executor.
  Require visible paired GL/Vulkan results, bounded resources and safe rejection.
  Make rejection visible and intentional: current failed authored GLSL/ARB stages
  are skipped, while failed diagnostic translation of a stock pair retains its
  native path. Specify the supported subset and missing-stage/material/frame
  fallback policy; test appearance, diagnostics and recovery after reload. Existing
  per-program compile/allocation diagnostics should be retained, not recreated.
  Progress, 23 October: the [rejection, capacity and fallback policy](vulkan-material-programs.md#rejection-capacity-and-fallback-policy-23-october-2026-vk-04)
  is specified and implemented. Skips are per stage and reported once per program
  and reason; `reportShaderPrograms` lists state, diagnostics, draws, skips and
  stale versions. The 256-version table evicts frame-safe stale versions instead
  of filling for good, a full ARB table no longer ends the session, the
  per-frame draw and program-pipeline limits are raised, and capacity warnings no
  longer repeat every frame. Shader parameters with no Vulkan value follow GL
  (registers or default) instead of skipping the stage, and authored pipelines
  honour alpha-to-coverage. The [paired laboratories](vulkan-material-programs.md#laboratory-results-on-the-committed-build-23-october-2026)
  pass on a clean build of that commit: authored GLSL (20 controls), live reload
  and repair (16) and translated ARB (15), each within one display level of
  OpenGL with exact recovery images and no validation messages. Capacity and
  eviction limits, the authored-lighting laboratory and mod content remain open.
- [ ] **VK-05 — P1, implementation and qualification: internal HDR and complex
  view composition.** Extend complete-scene admission for remaining baked/material,
  portal, capture, nested and authored-post combinations. Verify radiance, alpha,
  image orientation, exposure, reset and whole-view fallback. Current production
  PBR is display-referred; internal linear HDR and HDR monitor output are separate
  capabilities. Share temporal/shadow acceptance with REN-03/REN-04 and HF-06.
  Progress, 23 October: [domain changes and late failures](vulkan-hdr.md#domain-changes-settling-and-admission-counts-23-october-2026-vk-05)
  now keep per-domain exposure, invalidate temporal history on a flip, settle a
  linear view that missed its output, and release the accumulation after a failed
  combine. `rendererVulkanHDRInfo` reports the main view's outcome and per-map
  admission counts. The GPU self-tests pass under validation. No declined
  combination was admitted; classic ambient blends were shown unsafe to admit.
- [ ] **VK-06 — P2, measured optimization: submission and resource lifetime.**
  Profile descriptor/pipeline churn, barriers, command recording, uploads and
  attachment reuse before changing them. Preserve GUI/transparency/post order,
  bounded caches and restart generations. Require matching output, resource
  plateaus and improved frame-time tails on a declared workload before promotion.
  Record decisions for indirect drawing/Hi-Z culling, parallel command recording,
  transfer/upload overlap and pipeline warm-up. Production currently uses one
  graphics queue; the timeline-semaphore bring-up test does not prove asynchronous
  production overlap. A measured decision to defer a mechanism is valid; adding
  it without a workload and correctness/benefit gate is not required modernization.
  Decision, 23 October (pipeline warm-up): deferred. The 6 October Intel Xe
  measurement of airdefense1 plus a full camera sweep created 33 pipelines in
  49 ms total (slowest 11 ms) from an empty cache and 4 ms (slowest 0.5 ms) from
  the persisted cache, which is written at shutdown and before each level load
  (`VulkanDevice.cpp`). Revisit only with a stock or mod workload whose
  first-encounter hitch exceeds that. The cache keeps one blob for the last
  device; switching adapters (including the new automatic retry) discards it.
  Indirect/Hi-Z, parallel recording and upload overlap still need their profile.
- [ ] **VK-07 — P2, qualification: capture and developer diagnostics.** Compare
  Vulkan debug views and engine captures with their GL contracts for color/depth/
  stencil interpretation, cubemap faces, nested targets, clipping/depth hacks,
  MSAA resolves and resize/restart. Preserve capability-limited line/point sizes
  and intentional asynchronous diagnostic readbacks. Require labelled frame
  identity, bounded deferred resources and no accidental current-frame wait or
  stale result presented as current. Use engine-generated captures throughout.
  Progress, 23 October: the [capture inventory](vulkan-captures.md) records every
  readback's timing and identity. `glReadPixels` no longer returns a cleared
  frame or a skewed, resized rectangle as success, failed captures are not saved
  as screenshots, hidden-window frames are readable whatever the surface allows,
  and stencil readbacks print their frame, age, view and target and are dropped
  after a failed submission. GL-contract comparisons for cubemaps, nested
  targets, MSAA and capture-time resize/restart remain open.

## Modern rendering engine

Sources: [modernization history](archive/2026-10-18/idtech5-modernization-roadmap.md),
[visible-light ownership history](archive/2026-10-18/plans/2026-08-16-modern-visible-lighting-ownership.md),
[capability matrix](engine-capability-matrix.md), [GPU skinning](gpu-skinning-modernization.md),
[PBR production evidence](archive/2026-10-18/plans/2026-10-04-pbr-production-readiness.md) and
[shadow production audit](shadowmapping-final-audit-2026-09-05.md).

- [ ] **REN-01 — P1, qualification: promote shared classic domains individually.**
  Finish fresh-package GL/Vulkan acceptance for root GUI, in-world GUI, ambient,
  interaction, fog/blend, deform, subview, cinematic/post and special-frame owners.
  Cover stock fixed cameras, mapped/stencil/hybrid lights, dynamic/cutout casters,
  direct/dynamic mirrors, remote/x-ray/refraction views, nested color/depth/cubemap
  targets, `_currentDepth`, root post and render-demo/Raven effects. Require
  nonzero executed ownership, same-backend classic parity, visible effect deltas,
  complete zero-commit rollback and human/platform evidence for each domain.
- [ ] **REN-02 — P2, implementation and qualification: finish aggregate modern
  lit-frame ownership.** Inventory the remaining material/light semantics against
  implemented shared corridors; finish coherent whole-frame lighting and
  composition before changing parity masks, auto-promotion or core-profile defaults.
  Require meaningful visible lighting, complete stock fallback and measured CPU/GPU
  benefit. Diagnostic readiness is not proof that the new executor owns gameplay.
- [ ] **REN-03 — P1, qualification and implementation: shadow production scope.**
  Qualify point/projected/CSM, stencil/map hybrids, moments, movers, near emitters,
  dynamic/cutout/custom receivers and constrained budgets through full scenes and
  continuous motion. Audit point static/live composition and mapped dynamic-image/
  non-explicit-texcoord alpha cases; retain stencil fallback when coverage cannot
  be reproduced. Translucent moments already exist on Vulkan. Prove cache freshness,
  bounded memory, no missing/doubled receivers and retained light on fallback.
- [ ] **REN-04 — P1, qualification: temporal AA and dynamic resolution.** Exercise
  existing rigid/skinned/weapon exact vectors and reactive surfaces through
  interpolation, disocclusion, pause, cuts, failed presents, capture, multiple
  views and retained UI. Test delayed/stale GPU timing and resolution recovery.
  Require stable quality, separate native UI, valid previous-frame identity and
  immediate current-frame/SMAA fallback. Per-eye VR temporal work remains VR-05.
- [ ] **REN-05 — P1, qualification: remaining PBR quality and portability.**
  Reproduce strict residual Intel SSAO and lavapipe scalar/texture differences and
  recorded cutout/normal diagnostic mismatches; fix or explicitly bound exceptions.
  Qualify authored mixed-material mods, skin substitutions on packed MD5R, physical
  Linux and Apple fallback. Preserve stock appearance. Box probes, probe capture,
  animated/MD5R PBR and indirect-only SSAO are implemented and need regression
  evidence rather than another implementation phase.
- [ ] **REN-06 — P2, qualification: probes, baked data and advanced effects.**
  Qualify probe capture orientation, generated-grid provenance and whether existing
  baked grids need regeneration after capture fixes. Broaden authored probe/decal
  scenes and resource captures. Validate default-off froxel, SSR and SSGI leaves
  individually and together with exact master-off rollback and bounded work.
  Keep their screen-space approximation limits explicit; classic decal routing
  does not require an invented Vulkan clustered-decal port.
  Qualify actual probe-source admission: the Vulkan loader requires immutable,
  nondefault cubemaps within the current 256-face-size ceiling, with supported
  authored RGBA8/generated RGBA16F storage. Test incomplete sources, storage/upload
  generations, reload and atlas exhaustion. Measure the synchronous upload-flush/
  readback path on source-cache misses and set cold/reload latency and memory
  budgets. Decide explicit support or exclusion for compressed, authored-HDR and
  oversized inputs; an HDR generator does not establish a general HDR loader.
- [ ] **REN-07 — P2, measured optimization: remove demonstrated CPU/GPU stalls.**
  Audit hot copy-helper GL state queries, cluster allocation/binning, per-frame
  pose work, shadow invalidation, render-target generations and upload lifetimes.
  Reuse existing job/measurement infrastructure. Shadow uniform caching already
  exists. Require at least five matched performance runs, unchanged quality/order,
  no p99 regression beyond the predeclared measurement tolerance in GOV-03 and
  bounded resources through at least 100 resize/scale cycles.
- [ ] **REN-08 — P1, qualification and targeted implementation: complete post-
  processing combinations.** Qualify motion blur independently of TAA: it has its
  own history, limited rigid-opaque object vectors and subview/time-gap resets;
  existing gameplay benchmarks disable it. Cover skinned/weapon motion, mirrors/
  portals/remote views, frame caps, pause/slow frames and TAA/HDR/bloom/SSAO/scaling
  combinations on GL/Vulkan. Require no unrelated-subview history flicker, coherent
  effect strength and accurate requested/effective settings. Fix reproduced gaps
  or publish precise supported combinations, including Apple GL 2.1 offscreen/MSAA
  restrictions and Vulkan's effective 8x MSAA ceiling. Preserve unchanged gameplay.

## Virtual reality

Sources: [OpenXR implementation history](archive/2026-10-18/plans/2026-10-02-openxr-vr.md),
[player guide](../user/vr.md) and current
`src/sys/openxr/OpenXRSystem.cpp`.

- [ ] **VR-01 — P1, integration: review recoverable Vulkan/EGL/Quest changes.**
  Review `archive/worktree-wtq-quest-vr`, especially `0d83c14c4` (Vulkan),
  `f98a1d247` (headset rendering without desktop presentation), `4b5e0c4f9`
  (Wayland/EGL), `65aa9bd88` (Quest) and `9dcd121da` (world-GUI pointing).
  Reconcile selected changes with current renderer APIs, in-tree game code, UI and
  Android packaging rather than replaying the branch wholesale. Gate integration
  on GL/Vulkan test-runtime SP/MP/menu coverage, runtime GPU/device ownership,
  restart/session-loss recovery, validation-clean Vulkan and VR-off parity. Require
  continued headset submission when desktop presentation is unavailable; qualify
  native-Wayland Vulkan/EGL and the appropriate GLX fallback independently.
  Carry VR-06's lifecycle guarantees into each recovered backend/host change.
  Stage-one scope/recovery review is complete in the
  [XR/Android recovery review](platform-recovery-review.md); integration remains open.
- [ ] **VR-02 — P1, qualification: real headset gameplay and comfort.** Qualify
  available PC runtimes/headsets for refresh pacing, tracking latency, aim/grip,
  handedness, two-hand weapons, haptics, room-scale collision/MP prediction, crouch,
  seated vehicles, zoom, menus/HUD/world GUI and loss/reconnect. Exercise full combat
  and camera transitions. Synthetic stereo/test-runtime success cannot establish
  physical tracking, readable UI or comfort.
- [ ] **VR-03 — P2, implementation: standing space and floor calibration.** Define
  LOCAL/STAGE/floor behavior, recentering, seated/standing transitions and safe
  fallback when a runtime lacks stage space. Validate crouch/body alignment and
  room-scale bounds without double-applying physical movement.
- [ ] **VR-04 — P2, measured optimization: stereo frame cost.** Profile two-eye
  front-end work, shadows, particles, UI and loading on actual hardware. Share
  view-independent work while preserving eye-specific culling/pose/output and
  exactly-once effect servicing. Establish headset-specific CPU/GPU tail budgets.
- [ ] **VR-05 — P3, decision and implementation: per-eye temporal features and
  further interaction.** TAA/dynamic resolution require independent eye histories,
  motion vectors, resets and scale control before enablement. Hand presence and
  physical-object interaction require separate gameplay/comfort designs. Quest
  distribution and device qualification also depend on AND-01 through AND-05.
- [x] **VR-06 — P1, implementation and qualification: fault-safe XR ownership.**
  Reproduce the current `Check` → `DestroySession` → `ReleaseImages` teardown
  re-entry risk in `OpenXRSystem.cpp`: session loss can be reported before
  `frameOpen`/acquired flags are cleared. Make destruction idempotent and stop
  frame/input work immediately when its owning session is invalidated. Extend the
  existing test runtime with injected session/instance loss, partial acquisition,
  wait/release failures, malformed image counts/indices, failed swapchain
  creation/resize and tracking invalidation. Require bounded cleanup, no recursion
  or stale-handle calls, balanced image/frame ownership and a recoverable desktop
  path. Ordinary call-order tests and headset happy paths do not close this item.
  Complete for the active desktop OpenGL scope: deferred retirement, bounded
  image validation, idempotent teardown and input cancellation pass 19 native
  production-method cases on Windows/Linux and 28 simulated-runtime SP/MP
  gameplay cases. Original failures, exact package identities, visual captures
  and the 207-test native suite are bound in the
  [recovery evidence](platform-recovery-review.md#opengl-xr-lifecycle-closure-18-october-2026).
  VR-01 carries these guarantees into other backends; VR-02 retains physical
  headset/controller qualification.

## Android and mobile rendering

Sources: [Android build and packaging](android-build.md),
[port integration and credits](android-gles-integration.md),
[standalone host](../../mobile/android/README.md).

- [ ] **AND-01 — P1, integration: recover onboarding, controls and lifecycle work.**
  Review archived Android changes for touch controls (`486ecf735`), diagnostics/
  lifecycle (`3ce244cda`), background tic sleep (`819846f5d`), cutouts (`20766e8d1`),
  launcher/localized data preflight (`ba6d3af2e`, `c5845ca2d`, `2f1d2d681`) and
  emulator support (`023f0eeee`, `1484195c4`). Preserve newer release signing,
  verification, notices, existing usable assets during failed extraction and the
  retained UI. Accept each integrated feature independently with recovery tests.
  Select an explicit ABI/API/device/flavor matrix before integration. Current
  Meson/Gradle admit ARM64 phones and a separate debug-only x86_64 emulator
  package. Both use exact library/asset allowlists and coordinated native
  metadata; Quest still needs its own staging and variant checks.
  The [diagnostic emulator recovery](platform-recovery-review.md#android-diagnostic-emulator-recovery-20-october-2026)
  passes native/package builds, phone regression checks and silent SP save/load
  and MP movement/release on a current GLES3, 16 KiB x86_64 image. The API 24
  image tested exposes only GLES2 and is rejected before installation. Engine
  captures exposed touch/HUD overlap and corner-hit issues; the recorded follow-up
  APK fixes them for the default landscape layout and passes fresh SP/MP probes.
  Full editable/portrait layouts retain their separate acceptance.
  Preserve matching SDL/native versions, 16 KiB
  alignment, certificate identity and licensing. Reject test-runtime/debug payloads
  from published APKs; toolchain/API bumps require their own qualification.
  Stage-one archived-change review and explicit phone/emulator/Quest scope matrix
  are complete in the [recovery review](platform-recovery-review.md). Feature
  integration, flavor verification and physical-device qualification remain open.
  The [single-window startup/fatal handoff](platform-recovery-review.md#android-window-ownership-19-october-2026)
  is repaired and passes Windows/Linux production-method checks and the matching
  ARM64/API 24 cross-build. The [S25 check](platform-recovery-review.md#s25-startup-data-path-and-upgrade-check-19-october-2026)
  reaches Storage 1, captures the opening scene and writes a save; restoration
  exposes a retained-UI thread-binding failure. The
  [engine-thread binding repair](platform-recovery-review.md#android-ui-engine-thread-binding-19-october-2026)
  passes native Windows/Linux checks. The subsequent
  [S25 restore round trip](platform-recovery-review.md#s25-original-save-restore-round-trip-20-october-2026)
  loads the original Storage 1 save, writes/reloads another save and exits
  cleanly on the recorded timer/GUI-repair APK. The later export APK also
  [restores a copy from its backup ZIP](platform-recovery-review.md#s25-exported-save-restore-20-october-2026),
  saves/reloads again and exits normally. Broader campaign/lifecycle behavior
  retains its own device gates.
  [Background audio/input and SP resume](platform-recovery-review.md#android-background-audio-and-single-player-resume-19-october-2026)
  now run before SDL blocks and return live SP behind the pause menu. Native
  Windows/Linux recovery controls and both builds pass. The S25 touch check
  below also passes audible background/resume and paused SP return; sustained
  suspension, process death and resumed network sessions remain unqualified.
  [Background timer recovery](platform-recovery-review.md#android-background-timer-recovery-19-october-2026)
  adds 100 ms background waits and bounded catch-up at every Android timescale;
  production Windows/Linux cadence, freeze and shutdown checks pass. Physical
  power/suspension and resumed network sessions remain unqualified.
  [Back and fatal-console controls](platform-recovery-review.md#android-back-and-fatal-console-controls-19-october-2026)
  now route Android Back through menu/pause navigation, accept a single touch
  owner with release/cancellation rules and use density-scaled error controls.
  Native/JVM recovery checks and both platform builds pass; physical touch,
  gesture, readability and cutout qualification remain required.
  [Cutout/configuration recovery](platform-recovery-review.md#android-cutout-and-configuration-recovery-19-october-2026)
  now keeps the actual SDL surface clear of camera cutouts and retains the
  remaining child system/IME insets. Windows/Linux host checks and exact debug
  package verification pass; real rotation/density/input and portrait work remain.
  [Gameplay touch recovery](platform-recovery-review.md#android-gameplay-touch-recovery-20-october-2026)
  now integrates the standalone vector controls with independent usercmd motion,
  preserved quick taps, touch-driven weapon selection and contact cancellation.
  Windows/Linux behavioral checks, both native builds and exact APK checks pass;
  the debug S25 updates preserve all six existing save files. Scripted
  gameplay/save round trips and physical move/look/fire, tap/hold weapon
  selection and background/resume audio pass on the recorded S25 builds.
  The full editable layout/portrait contract and setup integration remain open.
  Broader device startup and the remaining host/input/lifecycle recovery are
  still open.
- [ ] **AND-02 — P1, qualification: real Adreno/Mali gameplay.** Cover the API floor
  and current Android, ES3 capability differences, stock SP/MP, saves, map/campaign
  transitions, materials/shadows/ETC2/EAC, cold/warm caches, audio and touch/gamepad/
  mouse/keyboard. Exercise focus, suspend, low memory, process death, rotation,
  density and cutouts. Retain thermal, memory, storage and sustained frame budgets.
  Include compressed input, pending decode, retained CPU PCM and uploaded OpenAL
  residency together. Qualify Android's own OpenAL provider/capabilities rather
  than inheriting desktop provider assumptions; depend on AUD-03/CORE-03 limits.
- [ ] **AND-03 — P1, implementation and qualification: player setup and upgrades.**
  Finish scoped-storage onboarding, retail-pak validation, localized insufficient
  space/extraction/retry messages, accessible logs and save backup/export. Validate
  interrupted onboarding, APK upgrades and signing-certificate continuity. Keep
  proprietary retail data outside the APK. Optional SigmaTouch/host dependencies
  require a compatible distribution licence, not merely an available licence.
  The [extracted-package repair](platform-recovery-review.md#android-extracted-package-repair-18-october-2026)
  now verifies a bounded per-file manifest on every launch and atomically repairs
  missing/truncated/mismatched files behind `.ready`. Windows/Linux production-
  Java tests cover interruption, replacement failure, low-space preflight and
  save preservation; a real 810 MB package passes selective repair. Full engine
  PK4 checks remain enabled. Broader provider acceptance and release-signed
  device-upgrade evidence keep AND-03 open. Android now preserves the host's
  data directory when retail
  packs are absent, with production Android/desktop selection tests. An S25
  debug APK update preserves save bytes, and the original Storage 1 save now
  passes a device restore/resave/reload round trip on the recorded timer/GUI
  package. The current export APK also passes an exported-save restore/resave/
  reload check; release certificate-continuity qualification remains required.
  [Early native diagnostics](platform-recovery-review.md#android-early-diagnostic-path-19-october-2026)
  now share the host's save/log directory, with production native/JVM recovery
  checks on Windows/Linux and both platform builds. The S25 now records a
  successful installed-data check and exports its earlier native logs through
  the system picker; broader device diagnostics remain open.
  The [retail verifier backend](platform-recovery-review.md#android-retail-verifier-backend-19-october-2026)
  now checks the complete required set, engine-compatible checksums and every
  entry's payload, with optional/language findings, bounded progress and
  cancellation. The local retail set passes; the setup entry point below now
  invokes it for imports and installed-data checks.
  The [document import backend](platform-recovery-review.md#android-document-import-backend-19-october-2026)
  now copies granted provider streams through verified temporary files, preserves
  existing destinations on failure and resumes from completed archives. Host
  recovery and provider-adapter checks pass. The setup entry point below connects
  picker/grant ownership and localized recovery; physical provider acceptance
  remains open.
  The [localized setup entry point](platform-recovery-review.md#android-language-and-data-setup-19-october-2026)
  now connects language selection, the system folder picker, read-only persisted
  grants, verified import/check, bundled-file preparation and explicit SP/MP
  launch. Progress/cancellation and retry preserve completed archives; native
  storage ownership blocks setup until the game actually exits. Four resource
  sets and Windows/Linux pipeline checks cover this increment. Release signing
  continuity and
  physical provider/lifecycle/accessibility/visual acceptance remain open.
  [Settings re-entry](platform-recovery-review.md#android-settings-return-21-october-2026)
  now opens setup without ending the native game and returns to the same session.
  Two emulator handoffs preserve map/save state; desktop visibility and
  native/JVM recovery controls pass. Physical navigation on the new APK remains
  unqualified, and storage operations still require the game to finish closing.
  [Touch controls setup](platform-recovery-review.md#android-controls-setup-21-october-2026)
  adds Default/Compact/Left-handed presets, size/sensitivity controls, a live
  look-speed test and detected-controller information. Drafts stay separate
  from applied settings, which reach the engine at startup/foreground entry.
  Native/JVM, negative controls and two emulator handoffs pass. Physical setup
  interaction, controller behavior and full editor/portrait acceptance remain.
  [Interface setup](platform-recovery-review.md#android-interface-setup-21-october-2026)
  previews the section 13.2 viewing profiles with independent UI and text size.
  Each Apply reaches `ui_retainedScale`/`ui_retainedTextScale` once at
  foreground entry, so later in-game size changes survive a return. JVM/JNI,
  native parser and mutation checks pass, and the emulator drives the page from
  Apply to the engine. Physical S25 interaction and the in-game Interface
  settings page remain open.
  The [save and log export flow](platform-recovery-review.md#android-save-and-log-export-20-october-2026)
  now prepares bounded ZIPs with per-file integrity records and copies them to
  new documents chosen through the system picker. It preserves original saves,
  includes release setup diagnostics and holds native storage ownership until
  provider cleanup completes. Localized cancellation/retry, Windows/Linux
  production-Java tests and exact APK packaging cover this increment. S25
  picker exports to Downloads pass independent ZIP/manifest checks with all six
  original save files unchanged; a copy from the ZIP restores on that same
  package. Cloud/removable providers, interrupted-process recovery and release
  signing continuity remain open.
- [ ] **AND-04 — P2, implementation and qualification: mobile UI and defaults.**
  Qualify touch targets, keyboard entry, safe areas, HUD/menu scaling, bindings and
  overlay configuration. Select mobile presets from device results; explicitly
  handle GLES feature limits rather than assuming desktop temporal/post parity.
- [ ] **AND-05 — P2, integration and qualification: standalone Quest.** After
  VR-01/AND-01, qualify real installation, assets, stereo gameplay, controller/UI
  interaction, comfort, session recovery and sustained refresh/thermal budgets.
  Decide sideload/store packaging policy. Keep emulator/test-runtime results
  separate from headset support and x86_64 emulator builds separate from publication.
  Require AND-01's flavor-aware package verification and VR-06 lifecycle tests.

## New user interface

The [visual specification](ui-visual-design.md),
[product register](ui/product-requirements.md),
[machine-readable requirements](ui/product-requirements.json) and
[migration manifest](ui/migration-manifest.json) retain the full product contract.
This roadmap adopts all **310 active requirements, 358 current source/include-bound
migration variants and seven final gates**. UI-10 reconciled retail/base/Awakening
mounts while preserving the historical 271-entry manifest. The denominator follows
effective source changes; it is not a fixed completion target. Scope contradictions
remain explicitly paired with UI-05 and cannot grant migration acceptance.
Archiving their original plans does not remove requirements,
renumber IDs or accept a GUI. Stable `product:`/`original:` references retain their
archived provenance; new scheduling belongs here.

- [ ] **UI-01 — P1, implementation: complete production settings and essential
  pages.** Finish GAME, CONTROLS, AUDIO, Load Defaults and Player Setup; complete
  preset and mixed-effect transactions before SYSTEM leaves its current opt-in
  scope. Demonstrate real effect/readback, persistence, cancel/revert, failed Apply,
  interrupted writes, restart, device/capability changes and stale-owner rejection
  in SP/MP. Localize every display string and preserve current working pages.
  Progress, 23 October: [external settings refresh](ui/external-settings-refresh.md)
  closes the stale selection recorded on 22 October after console
  `applyPerformancePreset`. Clean pages adopt current values; dirty drafts and
  unfinished numeric text remain protected, with explicit conflict feedback.
  Native and windowed SP/OpenGL/MP/Vulkan gameplay checks cover this subset.
  The remaining settings/effect/editor and platform qualification stays open.
- [ ] **UI-02 — P1, implementation and qualification: text, input and accessibility.**
  Finish in-field IME/composition, shaping/kerning/fallback/styles, grapheme editing,
  caret/candidate placement, binding capture, accessibility exposure and contextual
  prompts. Qualify shipped languages, long labels/breadcrumbs, portrait/ultrawide,
  text scale/density, keyboard/controller/touch and hotplug. Keep physical input
  acceptance distinct from handler/ownership unit tests.
  Connect `NativeInputDriver`/`WindowsTextSession` to production translators,
  bootstrap, activation and disposal; they currently have tests but no normal
  construction path. Require native-message/SDL routing, focus/loss/recreation,
  held-source handling and a working fallback before claiming live IME support.
  Progress, 23 October: [focus-following prompts](ui/retained-screens.md#page-prompt-bars)
  give the pages' prompt bars Accept verbs that follow focus in the same frame:
  LOAD, DELETE, SAVE, PLAY and JOIN, from a button's new `prompt`, in every
  shipped language. Accept leaves the bar while no focused control can act.
  Contextual west/north prompts and the home screens' bars remain open.
  Progress, 24 October: [Prompt Style and Swap Confirm and Back](ui/input-routing.md#settings-rows-24-october-2026)
  are rows in Game Options > Controller, bound to `in_promptStyle` and
  `in_swapConfirmBack` in every shipped language (`INP-011`). The triggers now
  [page lists](ui/input-routing.md#list-paging-24-october-2026) a visible page at
  a time (PageUp/PageDown, Home/End) where a document declares no section events,
  and step a focused slider coarsely. Prompt glyphs for the triggers and remaining
  buttons, the right stick's detail scrolling and per-family controller runs remain.
  Progress, 24 October: the [Menu button](ui/input-routing.md#menu-button-24-october-2026)
  closes the menus and resumes play from the pause's Save, Load and Restart Level
  pages. Later that day it [applies pending changes](ui/input-routing.md#menu-button-24-october-2026)
  on the SYSTEM page and the Escape card's Admin page, and stays Back while a
  dialog or an open list holds the input. The Escape card's Match and Admin
  section strips end with [trigger glyphs](ui/input-routing.md#trigger-glyphs-24-october-2026)
  for each controller family. The [joined lines](ui/retained-screens.md#joined-lines-and-capitals-24-october-2026)
  that C++ assembled (list separators, the time in the mission, a save's date
  and time, the load time's decimal mark and unit) and the Demos page's
  capitals come from every language's table. The Admin page's Apply changes
  plate ends with the [Menu button's glyph](ui/input-routing.md#menu-glyphs-24-october-2026).
- [ ] **UI-03 — P1, implementation: complete player and multiplayer workflows.**
  Finish tourney queue/arena/watch controls, model previews, full Match Control,
  map catalogs beyond 48 entries, stable refresh focus, contextual disabled
  reasons and role-specific vote operations. Finish identity protection for
  delayed remote mute packets and kick/admin targets across slot reuse.
  Complete save chapter and
  objective/play-time details, Strogg confirmations, loading handoffs, remote-load
  arsenal and MVD rosters. Qualify real task completion and failure/cancellation.
  Progress, 23 October: [full roster scrolling](ui/multiplayer-menus.md#full-roster-scrolling-23-october-2026)
  removes the 16-row publication/document limit from Welcome, Players and the
  summary's Statistics/Scoreboard pages. Rows keep a 24 dp pitch beneath fixed
  headings; kick choices cover the engine's connection table. This bounded
  implementation does not change server capacity or accept the full UI-03 scope.
  Progress, 23 October: [player identity guards](ui/player-identity.md) bind
  selections, local friend/mute marks and retained player requests to connection
  generations. Held and queued controls cannot follow a replacement occupant;
  stale selections return to the local player. Remote voice transport and other
  player-targeted flows remain open.
  Progress, 23 October: [save browser controls](ui/save-browser.md) add date/name/
  location sorting, manual/autosave filters and explicit refresh to both page
  families. Selection and row focus follow filenames, typed names survive refresh,
  and catalog generations reject stale actions. The remaining save details and
  wider device/platform acceptance stay open.
  Progress, 23 October: [Strogg confirmations](ui/retained-screens.md#strogg-confirmations)
  give the Strogg pause and its Save/Load pages dialogs in the Strogg family,
  translating from runes as they open. Ids, focus, soft focus and timing stay
  the stock dialog's. The construction derives from section 13.7's family rules
  and awaits art review under UI-05.
  Progress, 24 October: Join Game's [row focus follows its server](ui/retained-screens.md#join-game-sub-page)
  through new orders, refreshes and filters, onto its page, as the choice
  already did; a server that leaves the list leaves the focus in place.
  Progress, 23 October: [save details](ui/retained-screens.md#save-details)
  record each run's play time and difficulty in the persistent player info
  that every save header carries, without a save format change. CONTINUE and
  the Load Game page name them, the pause adds the run's total time, and
  objectives completed on a map survive loading its saves. Saves from earlier
  builds show neither. Chapter numbers on saves are not shown: the list names
  each save's mission.
- [ ] **UI-04 — P1, implementation and qualification: full GUI corpus migration.**
  Finish all HUD, wrist/comms, scope, vehicle, cinematic, terminal/world and scripted
  surfaces with source-bound retained lowering. Preserve legacy grouping/remainder
  and established conditional-alpha behavior; finish include, script and timeline
  provenance instead of reopening resolved native alpha semantics. Preserve
  per-entity instances, projected density
  and input, saves/checkpoints and exactly-once commands. Require accepted behavior
  and artwork for every resource; conversion counts do not close migration.
- [ ] **UI-05 — P1, decision and qualification: resolve visual policy conflicts.**
  Reconcile SP/MP hit-marker defaults with visual specification section 14.7 and
  other recorded deviations before acceptance. Preserve editable vector framing,
  controls, symbols, 45-degree geometry and continuous motion; use bitmaps only for
  approved complex imagery. Keep stock references without adding proprietary art.
  Progress, 21 October: [register revision 19](ui/product-requirements.md#revision-19-awakening-single-player-scope)
  preserves `FLOW-054`/`WID-034` as history and replaces their active scope with
  `FLOW-066`/`WID-038`. Awakening single-player and ordinary Quake 4 multiplayer
  obligations remain; an expansion multiplayer module is explicitly excluded.
  This resolves the stale scope clauses without accepting a GUI. The
  [hit-feedback default correction](ui/remastered-hud.md#hit-feedback-defaults-21-october-2026)
  restores stock feedback for fresh SP/MP profiles and preserves archived opt-ins;
  four actual-map default/write/restore/reset runs pass. Optional marker artwork,
  timing and the remaining visual-policy qualification stay open.
- [ ] **UI-06 — P1, implementation: finish the visual authoring editor.** Build on
  DocumentEdit/history/prepared-view foundations: shell, hierarchy, property/layout/
  anchor tools, reusable components, pen/path/gradient/mask editing, timelines/state
  graphs/bindings, localization/assets, undo, conflicts and recovery. Use the same
  runtime renderer. Gate on editing a production screen and component/transition,
  undo/redo, interrupted save/recovery, reopen/package and SP/MP execution across
  multiple documents/viewports.
  Deliver the first real SYSTEM source round trip alongside UI-01, as required by
  `GATE-003`; judge the RmlUi architecture with that result and optimized cost.
  Complete the shared editor/toolkit exit at `GATE-004` before bulk corpus cutover.
- [ ] **UI-07 — P1, measured optimization and qualification: full UI performance.**
  Close retained title/pause parity and remaining fractional motion, cold compile,
  long-document, vertex-copy, mask/composition and GPU/memory costs. Ratify per-UI
  CPU/GPU budgets against HF-07 and VR-04; the inherited proposal is p95 at most
  10% and p99 at most 20% of the target frame interval per budget. Use optimized
  builds, at least 1,000 warm frames, cold/restart/resize results and 1,000-cycle
  bounded-resource checks. Keep whole-frame and isolated UI measurements separate.
  Begin with the SYSTEM/editor vertical slice; do not defer architecture/cost
  decisions until all screens have been converted.
  Progress, 22 October: [current-build measurements](ui/runtime-performance.md#current-build-measurements-and-presetscale-reproduction-22-october-2026)
  record five 1,000-frame Vulkan samples each for title, System and SP pause.
  Title/System exceed the proposed 60 Hz CPU budget; GPU and resource-cycle
  qualification remain open. Four GL/Vulkan stock/retained title/pause runs
  retain readable text through scene scaling and preset/restart cycles, without
  reproducing #168/#169. The System route is retained in all four; its stale
  selection after an external console preset change was subsequently repaired
  under UI-01; that repair does not change these performance measurements.
- [ ] **UI-08 — P1, qualification and decision: final cutover.** Complete all seven
  final gates with current source-bound behavior, visual/editor/performance and
  Windows/Linux/macOS/Android-GLES evidence, including dedicated packaging. Decide
  external-mod legacy loading policy before removing temporary stock-product
  routes. Update acceptance registers only for the exact scope actually proven.
  UI-10 and UI-11 are prerequisites; currently passing checkpoint validators cannot
  record product completion.
- [ ] **UI-09 — P1, implementation and qualification: production toolkit and
  engine integration.** Close the adopted RUN/DOC/WID/RES/SUR/SAVE requirements,
  not just individual pages: general controls/components, public GUI adapter
  methods, material/movie/model/generated-image operations, world-surface output
  and input, gameplay timers, independent instances and save/restart continuity.
  Current code has six canonical control roles, four node kinds,
  partial material-image operations, empty binding-name
  updates/text-wrap queries and an explicit world-output rejection. Map each
  limitation to required semantics and extend existing working facilities rather
  than rebuilding them. Test actual SP/MP engine callers, simultaneous HUD/menu/
  world/editor contexts, failed recreation, timer/presentation-clock separation,
  restored state and exactly-once actions before bulk UI-03/UI-04 acceptance.
  Progress, 23 October: optional [button contexts](ui/player-identity.md#contract)
  cancel held and queued actions when their subject changes, including changes
  back to the old subject. Existing buttons retain their behavior. This bounded
  facility does not close the toolkit or device/platform qualification.
  Progress, 18 October: generated RGBA8 upload/release now uses bounded shared
  storage and frame-safe retirement. Actual Rml callback/engine-adapter tests,
  1,000-cycle checks and GL/Vulkan gameplay alpha/reopen/restart captures pass;
  [implementation and evidence](ui/runtime-spike.md#generated-image-integration-18-october-2026)
  do not close the wider toolkit or resource requirements.
  Progress, 23 October: [queued value ownership](ui/external-settings-refresh.md)
  now checks current starting values, mixed state and choice availability before
  dispatch. Ordered pending steps still work; external changes and removed or
  disabled options reject stale proposals. Native control/page regressions pass;
  complete toolkit and exactly-once corpus qualification remain open.
- [x] **UI-10 — P0, investigation and implementation: refresh effective scope and
  source inventory.** Completed [retail/base/Awakening inventory](ui/inventory-report.md):
  264/276/324 effective paths, 358 distinct source/include-bound variants, 18
  changed loose overlays and five added base paths. Historical hashes/evidence
  remain; stale inventory acceptance was invalidated and no GUI was accepted.
  The governed inventory-revision path checks added/removed/changed sources,
  include closure and exact denominator while retaining existing validator
  restrictions. Positive and negative controls pass. UI-05 owns explicit artwork/
  exception contradictions; UI-11 still owns product acceptance tooling.
- [ ] **UI-11 — P1, implementation: evidence-controlled acceptance tooling.**
  `validate_product_requirements.py` deliberately freezes migration records and
  forbids new verified requirements/gates in checkpoint, revision and archive
  modes. Add a separately reviewed acceptance transition for exact requirements
  and resources, with current source/evidence bindings, complete dependencies and
  per-resource behavior/artwork proof. Retain existing modes' restrictions. Test
  stale evidence, partial conjuncts, changed sources, missing dependencies and
  unqualified resources as failures; a broad success flag must not accept a corpus.
  Milestone gates may accept their explicitly bounded exit scope while broader
  shared requirements remain partial, as specified by `GATE-003`/`GATE-004`.
  Final product acceptance still requires complete applicable requirements; check
  dependency evidence against the particular milestone being accepted.
  Progress, 23 October: the [acceptance transition](ui/acceptance-transition.md)
  (`--acceptance`) accepts only the requirements and resources it names. Each
  one needs committed, reviewed records that prove every conjunct, constraint
  and dependency, a gate's bounded milestone scope, and per-resource behavior and
  artwork, with all of it current against the present files. Checkpoints keep
  earlier acceptance only while it is current, or withdraw it explicitly. Its 19
  fixture tests cover the failure cases above. The transition awaits its
  separate review, and nothing has been accepted with it.

Detailed current evidence: [menu audit](ui/menu-audit.md),
[retained screens](ui/retained-screens.md), [multiplayer menus](ui/multiplayer-menus.md),
[runtime performance](ui/runtime-performance.md), [document editing](ui/document-editing.md),
and [settings transactions](ui/settings-effect-execution.md).

## Retail Quake 4 compatibility and campaigns

Sources: [retail decl audit](retail-q4-decl-parity-audit.md),
[BSE retail audit](archive/2026-10-18/quake4-bse-research-and-implementation-plan.md#retail-parity-audit-2026-10-02),
[Awakening history](archive/2026-10-18/plans/q4x-awakening.md), [save reliability](savegame-reliability.md),
[save compatibility policy](savegame-compatibility-policy.md),
[retail asset baseline](stock-asset-baseline.md).

- [x] **Q4-01 — P0, investigation and qualification: current retail gap ledger.**
  Inventory and reproduce compatibility reports against current binaries and
  installed base PK4s. Distinguish engine defects, absent media, authored-content
  issues and deliberate supported differences. Recheck historical Network2/Recomp/
  Storage1/Q4DM9 lighting findings before calling them current. Keep resolved decl
  and BSE reconstruction work closed. Audit remaining overrides file-by-file and
  replace bootstrap workarounds with engine/game fixes where possible. Separate
  compatibility workarounds from intentional new UI/campaign content; retain the
  original-asset-only baseline and record each overlay used by a qualification.
  Completed: [current ledger and 165-path overlay audit](retail-baseline-ledger.md),
  both-API four-map controls plus lit Recomp, original-content SP/MP gameplay,
  and retained complete-baseline failures with source/package identities. The
  connecting pure-client timeout belongs to MP-08/Q4-02; unsynchronized lighting
  differences and reports awaiting precise reproductions remain explicitly open.
- [ ] **Q4-02 — P1, qualification: complete stock campaign and mode transitions.**
  Cover progression, scripted triggers, set pieces, AI, vehicles, bosses,
  cinematics/lip-sync, world terminals, checkpoints and saves through full campaigns
  on supported render paths. Test SP/MP and campaign switches with original assets;
  classify expected warnings individually. Map initialization or a single capture
  is insufficient evidence of playable progression.
- [ ] **Q4-03 — P1, investigation and qualification: remaining BSE/effect parity.**
  Resolve initial-light current-versus-spawn transform and rotated model-particle
  normal/tangent questions from the October audit. Qualify light/sound/decal,
  trails, child effects, collision, stops/deletes, owner changes, subviews,
  high-refresh and demo/save lifecycle. Preserve intentional safety and
  presentation differences; BSE stays in-tree and linked into the client.
- [ ] **Q4-04 — P1, qualification: Awakening campaign closure.** Play all thirteen
  maps and restore saves during unique weapon/status/vehicle/boss states; qualify
  freeze persistence, damage gates, animation speed, and turret effects. Recheck
  transient corpse pin loss on restore as a bounded limitation. Verify base/Arena/
  MP isolation after restart. Keep the completed classes, gameplay and turret work;
  no expansion MP module or resurrection of obsolete companion-layer architecture.
- [ ] **Q4-05 — P1, decision and implementation: save failure recovery.** Preserve
  approved v2/v3/v4 readers and current corruption checks. Design safe recovery for
  object-restore failure after map teardown; evaluate staged-world rollback versus
  explicit recovery behavior. For unrecognized unstamped/build-1 payloads, assess
  restart at saved level with header loadout rather than guessing the payload;
  recognized build-1 releases already have compatibility readers. Require
  interruption/corruption fixtures and no destruction of valid existing saves.
  Current partial repair preserves live entity identities when rejecting invalid
  saved numbers, duplicate master-table entries and interrupted registrations;
  see [restore identity evidence](savegame-reliability.md#restore-identity-and-partial-registration).
  [Factory-object lifetime tracking](savegame-reliability.md#ownership-during-an-interrupted-restore)
  now releases remaining objects after map cleanup and retires attached objects
  already deleted by another owner. Native lifecycle/failure controls and a real
  script-incompatibility/reload probe pass. The subsequent
  [semantic-failure recovery flow](savegame-reliability.md#recovery-after-semantic-restore-failure)
  unwinds before session teardown, opens the retained Load Game page or classic
  dialog and leaves save files intact. Unknown unstamped formats still fail
  preflight; automatic header-only restart is intentionally excluded.
  [Saved render handles](savegame-reliability.md#renderer-ownership-during-interrupted-field-reads)
  also stay temporary until the renderer returns a current definition, preventing
  an interrupted read from giving cleanup a foreign handle.
  [Binding/team validation and failed-load teardown](savegame-reliability.md#binding-graphs-during-failed-restores)
  reject cyclic links, check complete team ordering and discard partial links
  before cleanup. [Typed spawn references](savegame-reliability.md#typed-spawn-references-during-restore)
  also validate live referenced classes before publishing a saved ID, while
  preserving expired-reference behavior.
  [Mover activation chains](savegame-reliability.md#mover-activation-chains-during-restore)
  receive equivalent cycle/membership checks and failed-load detachment without
  changing their saved layout. [Throwing factories](savegame-reliability.md#throwing-object-factories)
  also recover through the staged GL/Vulkan load page and healthy reload.
  [Script-thread ownership](savegame-reliability.md#script-thread-ownership-during-restore)
  rejects duplicate owners, interpreter mismatches and owned threads that would
  delete themselves; failed-load cleanup detaches temporary owners. Native and
  GL/Vulkan recovery fixtures pass. The
  [weapon-owner investigation and class admission](savegame-reliability.md#standalone-object-class-admission)
  now reject standalone weapon/physics/helper classes outside the writer's three
  object families before construction. Current GL/Vulkan recovery, 252 native
  checks and v2/v3/v4 historical-reader controls pass. The
  [serialized-GUI boundary](savegame-reliability.md#serialized-gui-admission-and-optional-menu-fallback)
  now preserves optional menu fallback during loading while rejecting a missing
  GUI required by the save. Windows/Linux native, 259-test Windows suite and
  GL/Vulkan recovery/reload checks pass. Other owning-graph and
  partial-constructor qualification remains open.
- [ ] **Q4-06 — P3, decision: portable saves.** `raw1` native aggregates are not
  cross-platform saves. Inventory and normalize game plus GUI/interpolator raw
  blocks before introducing a versioned portable format and ABI/architecture
  fixture matrix. Keep existing decoders and explicit unsupported-format handling.
  Retail proprietary game-DLL/save interchangeability is not a project target.
- [ ] **Q4-07 — P1, qualification: genuine historical save corpus.** Complete the
  historic-binary corpus for 0.6.95, 0.8, 0.10, 0.11 and 0.13 where current evidence
  uses equivalent/restamped fixtures. Qualify the exact HiDef #123 fixture and
  other target ABIs, identifying source executable, architecture and save layout.
  Keep synthetic corruption/layout tests separately labelled; they cannot prove
  compatibility with saves generated by the original binaries.
  Progress, 21 October: the [published-writer corpus](savegame-reliability.md#original-release-writers-21-october-2026)
  passes current restore/resave/reload for five maps from each requested release
  on Windows x64. Four releases commit their original saves; v0.13.0 rejects its
  own build stamp, so its five completed staged payloads were captured without
  changing the writer or bytes. That original transaction failure remains explicit.
  The exact [#123 retest](savegame-reliability.md#issue-123) still fails safely:
  the supplied rebuilt map lacks a saved prelight model, and the retail-map
  control reaches a GUI child-identity mismatch. Its writer is fingerprinted
  0.10.0; historical reporter confirmation and corrections to prior assumptions
  are preserved. This current failure and the other target ABIs keep Q4-07 open.
- [ ] **Q4-08 — P2, investigation and qualification: save cost and durability.**
  Measure large-save CRC/sync time and fault behavior across target filesystems.
  Directory metadata is not synced and full power-loss atomicity is not established.
  Define any stronger durability guarantee before implementing it; qualify partial
  writes, replace failures, process interruption and preservation of the last valid
  save independently from object-restore recovery in Q4-05.

## Multiplayer bots Arena and demos

Sources: [competitive closure audit](competitive-match-reference-audit.md),
[bot implementation](mp-bots.md), [Arena ceremony](arena-campaign-ceremony.md),
[demo architecture](multiview-demos.md), [MVD qualification](mvd-qualification-2026-09-07.md),
[liquid implementation history](archive/2026-10-18/plans/2026-08-07-liquid-support.md).

- [ ] **MP-01 — P1, qualification: competitive framework release closure.** Exercise
  roster invitations/substitution/bench/disconnect, replacement identity and slot
  reuse, ballots/stale operations, pool/veto/load-failure rollback, countdown/ready/
  round edges and duplicate timeout charging. Qualify role-filtered item timers,
  invalidated follow targets, journal/MVD interruption/capacity and all live roles'
  localized keyboard/controller workflows. Keep captain spectator invitations
  fail-closed and record remaining exact runtime scenarios from the current audit.
  Progress, 18 October: current staged GL role/follow and roster/reconnect runs
  pass, including replacement identity isolation. The [audit evidence](competitive-match-reference-audit.md#stage-two-current-runtime-rerun-2026-10-18)
  retains their precise scope; the remaining release checks are still open.
  Progress, 23 October: a review fixed three pipeline defects. Passed
  ballots kept the session revision their proposer saw, so any ready change
  or connection during the vote voided them; execution now revalidates
  against the current session, with once-only acknowledgement owned by the
  adapter. Veto turns are held to the series side the view shows, and a
  spectator's follow latches the target's spawn identity. Extended asset-free
  contracts fail against each reverted fix; all 52 asset-free `mp_match_*`
  contracts pass. [Details](competitive-match-reference-audit.md#proposal-revalidation-veto-side-and-follow-identity-2026-10-23).
  The live runtime scenarios above remain open.
- [ ] **MP-02 — P1, qualification and targeted fixes: bot traversal safety.** Rerun
  staged q4dm8/q4ctf3/q4ctf5/q4dz3 after the exact-state jump/unroutable-pad fixes,
  then the complete declared-map sweep including warmup (currently 33 variants).
  Separate enemy impulses from
  navigation/control failures and retain strict world-death gates. Qualify route
  generation/think budgets, objectives and real combat; source tests do not close
  the previously failing runtime safety sweep.
  Progress, 18 October: [four-map rerun](mp-bots.md#current-four-map-rerun-18-october-2026)
  passes CTF3/DZ3 but retains DM8/CTF5 world-death failures following logged combat
  impulses. The subsequent [33-map sweep](mp-bots.md#current-complete-catalog-sweep-18-october-2026)
  passes 32 maps but retains a DM8 world death following an enemy impulse. The
  gate stays open, including recovery steering and controlled timing evidence.
  Progress, 21 October: a [sloped-floor support correction](mp-bots.md#sloped-floor-support-correction-21-october-2026)
  fixes false edge braking caused by the support box/full-player height difference.
  Windows/Linux fixtures, isolated failing controls and original CTF6 geometry
  checks pass. A 60-second CTF6 bot run has no world deaths or traversal timeouts;
  remaining stalls and the renewed four-map sweep's DM8/CTF5 world deaths keep
  the wider gate open. A subsequent [live-origin correction](mp-bots.md#live-jump-origin-correction-21-october-2026)
  resolves the isolated DM8 air-step false approval: the proof had started one
  unit above the actual player and incorrectly removed horizontal momentum.
  Native regression controls and the original-map replay pass; the broader DM8
  rerun still has a world death, so its remaining cause and the full gate stay open.
  The ensuing [pad-flight investigation](mp-bots.md#jump-pad-impulse-recovery-21-october-2026)
  reproduces that separate post-hit overshoot. Supported touchdown/runout checks
  and immediate braking at an exhausted route now pass the isolated replay and
  Windows/Linux regression controls. The wider map/catalog and timing gates remain
  open; the failed intermediate touchdown-only fix is retained as evidence.
  The [renewed 33-variant sweep](mp-bots.md#renewed-catalog-sweep-21-october-2026)
  passes 31 variants and retains CTF5/q4xdm13 failures. The isolated
  [q4xdm13 dodge repair](mp-bots.md#dodge-landing-runout-21-october-2026)
  now reserves supported ground for touchdown momentum; Windows/Linux native
  controls and the original-map replay pass. CTF5 impact diagnosis, current
  match/catalog reruns and the broader acceptance gates remain open.
  The [CTF5 pad reservation correction](mp-bots.md#early-pad-reservation-21-october-2026)
  brakes before multiple nearby walking corners can carry a bot into a busy
  pad. Windows/Linux regression controls pass. A full-duration repeat retains
  two separate world deaths (low-health landing and post-rocket fall), so the
  strict map/catalog safety gate remains open.
  The [repeated-contact correction](mp-bots.md#repeated-pad-contact-and-landing-health-21-october-2026)
  models successive force-brush pushes and rechecks low-health approaches before
  the final walking corner. Native controls and the isolated landing-damage
  replay pass. The next full-duration match retains four deaths after unintended
  pad entries or combat impulses; recovery and strict catalog gates stay open.
  Progress, 22 October: the [pad corridor, unplanned-pad and knocked-fall work](mp-bots.md#pad-corridors-unplanned-pads-and-knocked-falls-22-october-2026)
  reserves shared pad corridors between bots, keeps momentum off pads a route
  did not choose, checks whole pad chains against landing health and brakes or
  steers falls a strong knock caused. The user's impulse-exclusion policy is now
  `mp_bot_audit.py --classify-impulses`: a death counts unless an enemy impulse
  precedes it, its replay falls under every fixed air input, and the moment
  without the impulse lands; 22 asset-free controls pin the rule. Windows/Linux
  native regressions and 21 single-reversal controls pass. The final build's
  q4ctf3 and q4dz3 and four catalog reruns have no deaths, but q4ctf5 keeps one
  and q4dm8 three navigation deaths (a recoverable rail fall the air choice
  missed, a tap on an already-falling bot, a fail-closed replay, an unexplained
  jump-down), and the 33-variant catalog passed 29 variants on the previous
  build with peers saturating the CPU. Remaining: those navigation causes,
  team-mate splash knockback, replay-bot replacement, one uncontended
  33-variant sweep on one build, and controlled think/route budgets.
  Follow-through: [air recovery and replay isolation](mp-bots.md#air-recovery-and-replay-isolation-22-october-2026)
  repair the missed CTF5 heading and bot replacement. The controller and both
  known recoverable headings land alive with fresh pickups per trial; all 21
  DM8 Sledge trials arm, and its surviving controller keeps that death classified
  as navigation. Independent DM8 jump-down and team-knockback causes remain open.
  The subsequent [single-build 33-variant sweep](mp-bots.md#single-build-complete-catalog-22-october-2026)
  passes every map with 215 combat kills, zero world deaths including warmup,
  zero traversal timeouts and no exclusions. Every map exceeds 40 simulated
  seconds. This closes the outstanding catalog rerun; 17 stuck events, 12 goal
  give-ups, earlier long-match failures and unratified timing tails keep the
  wider MP-02/MP-03 gates open.
  Progress, 23 October: the team-knockback cause is addressed. A bot now
  refuses a splash shot whose predicted push (RadiusDamage falloff, the
  multiplayer push direction, `knockback_team` and `g_knockback`) would
  throw a team-mate onto ground that does not hold them, with team damage on
  or off; source pins tie the prediction to the game's own formulas.
  Seven 90-second six-bot audits on this build (q4ctf5 to q4ctf8, q4dz3,
  q4xtourney1 and the liquid lab) pass the world-death gate; q4ctf5's one
  death was an enemy rocket push, which the audit classifies and excludes. The
  audits also caught a railgun hit on a team-mate standing behind an enemy:
  the multiplayer railgun penetrates players, so bots now trace its whole line
  and hold fire when a team-mate is on it ([audit results](mp-bots.md#team-knock-guard-and-trench-rims-23-october-2026)).
  The DM8 jump-down cause, controlled timing and the strict long-match gate
  remain open.
  Progress, 24 October: three 140-second q4dm8 audits on this build
  (`bot_debug 3`) record 83 kills and eight world deaths, every one an enemy
  push the replay classifies and excludes, with no navigation deaths. The
  jump-down did not recur in 419 simulated seconds, so its cause stays
  unestablished ([audit results](mp-bots.md#q4dm8-recurrence-audits-24-october-2026)).
- [ ] **MP-03 — P2, implementation and qualification: broader bot navigation.**
  Audit custom-map ladders/lifts, shallow trenches, route-cost approximations,
  pad/player collisions, graph limits, optional caching and debug growth. Extend
  only demonstrated gaps; bots and personality/chat/roster systems already exist.
  Progress, 23 October: [audit results](mp-bots.md#known-limits). Multiplayer
  player physics has no ladders (retail behaviour), so no ladder link is
  needed; lifts remain unmodelled and no stock map routes through one. The
  gap-jump scan now also links a trench's far rim (`GapJumpClear` still
  proves the arc). All 33 catalog variants still build; 24 gain 271
  trench-rim jumps (q4ctf7 75), and audits on the three most affected maps
  record no world deaths. The listen-server `bot_debugNav` line pool
  no longer fills, because the server frame clears debug lines as single
  player does. Graph limits are unchanged and documented; caching remains a
  non-goal while generation stays lazy.
- [ ] **MP-04 — P1, implementation and qualification: Arena completion.** Resolve
  world-pause versus continuing sound, restart/map-navigation cost and physical
  pause navigation. Capture victory/defeat/draw ledgers, progression and ceremony
  through save/reload and failure paths; an aborted-launch ledger is not completion
  evidence. Coordinate with UI-03, HF-01 and AUD-02.
  Progress, 18 October: [Arena sound ownership and result evidence](arena-campaign-ceremony.md#current-pause-and-result-evidence-18-october-2026)
  closes the continuing game-audio clock gap. Native ownership tests and final
  GL/Vulkan gameplay runs pass pause/resume, victory/defeat/draw and persisted
  best-result ordering. The [19 October headphone check](arena-campaign-ceremony.md#headphone-pause-and-resume-19-october-2026)
  also passes two audible pause/resume cycles. Restart/navigation cost, physical
  controls, endpoint loss/return and remaining failure-path coverage keep MP-04 open.
  Progress, 24 October: the restart cost follows from a deliberate guarantee.
  Arena matches always start from a fresh listen server
  (`idArenaCampaign::StartSelectedMatch`), so no stale match state carries over
  and bot population cannot race queued bot removals; Restart reuses that
  path. An in-place restart through `serverMapRestart` would skip the map and
  navigation load but give up that guarantee, so it needs a product decision
  before implementation.
- [ ] **MP-05 — P1, investigation and implementation: demo reliability and
  operator workflow.** Reproduce the recorded Red Rover seek/debris distortion
  using the original recording. Define retention/quota/download/partial recovery
  and structured markers; complete named/previous follow, autotracking, independent
  keyframes and desired reverse-scrub/timedemo/AVI/thumbnail scope. Preserve approved
  formats and explicit retail-stream rejection. Test partial writes, repeated
  seeking, pause/restart/round changes and transient geometry; reuse competition's
  existing auto-record lifecycle rather than duplicating it.
  Progress, 23 October: `mvdRecover` salvages an interrupted `.mvd.part`
  into a new demo, never modifying the source. An executable fixture runs the
  production reader, writer and recovery at all 2,032 cut points of a
  synthetic recording, plus corrupt-record, stale-index and damaged-header
  cases, with failing controls. Demo follow gains previous, slot and name
  targets, the overlay names the followed player, and `mvdStatus` reports an
  active recording and the last result. The runtime probe also found that
  every MVD recorded with two or more players since 27 September was refused
  at playback: The Awakening's powerups widened the start-state powerup mask
  to 18 bits while the engine validator assumed 16. Both readers now detect
  the recorded width (16 or 18). A start-state fixture covers one to six
  players at both widths with failing controls. A runtime probe killed a
  three-bot recording mid-write; `mvdRecover` kept 201 snapshots, stopping at
  a truncated record. The recovered demo played to its clean end, and next,
  previous, name and free follow all selected the expected players
  (`.tmp/mp-round/runtime/mvd/`). Retention,
  markers, keyframes, reverse scrub, AVI, thumbnails and the original Red Rover
  reproduction remain open.
  Progress, 24 October: the original Red Rover recording behind the seek/debris
  finding (`rr-managed-isolated/host/baseoq4/demos/q4dm1.mvd`) no longer exists,
  so that reproduction needs a new recording. Retention and markers need design
  decisions first: automatic recordings are linked from competitive series
  evidence, so pruning them would break those links, and structured markers need
  a new MVD record type and a game-to-engine event interface.
- [ ] **MP-06 — P2, implementation and qualification: liquid extensions.** Verify
  splash/bubble/wade effects, underwater view/muffle, projectiles, buoyancy and bot
  behavior. The current AAS compiler already emits water/swim/waterjump data;
  validate its end-to-end consumers before proposing new generation. AI swimming,
  authored swim animation, moving volumes and air-HUD replication need explicit
  content/gameplay scope. Preserve mapper guidance against duplicate hurt damage.
  Progress, 23 October: a client drained its local air reservoir once per
  prediction replay pass, N+1 times the server's rate under an N-frame lead;
  it now steps once per game frame. `s_soundWorlds` reports the underwater
  muffle. The audit found the AAS compiler never emits waterjump data
  (`AREA_LIQUID` is never set) and no consumer routes water. A six-bot audit
  of the liquid lab had no deaths but 20 stuck reports: bots surfaced whenever
  their eyes were under water, so a route onto a pool floor left them treading
  water above it. Swimming bots now dive for an underwater route corner while
  they have more than half their air; the rerun records no stuck reports and
  28 completed traversals instead of 8 ([details](mp-bots.md#team-knock-guard-and-trench-rims-23-october-2026)).
  Bot swimming, ragdoll buoyancy and an air HUD remain scope decisions.
- [ ] **MP-07 — P1, implementation and qualification: coupled prediction and
  rewind.** In `src/mpgame/gamesys/SysCvar.cpp` both enhanced prediction and lag
  compensation default off; `src/mpgame/Game_local.cpp` bounds rewind using RTT
  and reported prediction, but `RemoteExtrapolationMS()` still returns zero. Define
  server-visible/negotiated extrapolation, displayed pose age and rewind together
  with HF-01/HF-05; bound untrusted client claims and prevent double correction.
  Keep promotion separate from implementation. Qualify actual remote peers under
  delay, jitter, loss, reordering and duplicate commands, including teleport,
  respawn, slot reuse, pause and spectator changes. Cover hitscan, lightning and
  melee plus same-fire-frame presentation; restore present-world state before
  damage/effects and preserve authoritative replay. Extend existing lag-compensation
  contracts with executable state/peer tests and correct the networking guide.
  Progress, 23 October: the coupled contract is implemented. Each client
  advertises its remote extrapolation in user info
  (`net_mpRemoteExtrapolation`, read-only and derived every frame, so a
  server echo cannot change what the client simulates). The server rewinds by
  the displayed pose age: min(lead + one frame, round trip + slack), less
  min(lead, the advertised tics). Client claims can only shorten a rewind.
  `lagCompStatus` and the client's `net_mpPredictDebug` pose age expose both
  sides. An executable fixture covers the estimate, advertisement, history
  across teleport/respawn/slot reuse/map reset/pause and the rewind/restore
  bracket, with five failing controls. The networking guide now replaces the
  presets that enabled both corrections. A two-process loopback probe with
  `net_forceLatency 60` (`.tmp/mp-round/runtime/lagcomp/`) shows the
  advertisement switching 0, 16, 0 and 4 as the client changed modes. Rewinds
  were 0 enhanced, 198 legacy (the round-trip ceiling) and 134 with a 4-tic
  cap, and client pose ages were 0, 48 and 0 ms. The same probe found the
  client's reported prediction target rising about 1 ms per snapshot to its
  1000 ms cap, on plain loopback too, while its realized replay chain stayed
  at 0-3 tics. `net_verbose 2` now logs the controller's state per snapshot,
  and GL and Vulkan reruns traced it to a client regression from 19 August
  (42e765882): the catch-up step `( 1 - ( INTSIGNBITSET( delta ) << 1 ) )` is
  unsigned, and once the sum was widened to 64 bits a client behind its target
  was slammed to full slowdown instead of speeding up. It then ran one frame
  behind every snapshot, resyncing each time, and the server duplicated its
  late commands (45 ms late on loopback, 109 ms with 60 ms of forced latency).
  The steps are now signed. A fixture runs the production snapshot-timing
  block in a closed client/server loop at 0, 30 and 75 ms one way: it settles
  with no resyncs or late commands, and four controls, including the
  regression, fail. The GL rerun with the fix (`.tmp/mp-round/runtime/gl3/`)
  has no resyncs. On plain loopback the client leads by 48 ms, its commands
  arrive about 15 ms early and the target holds at 41 ms. With 60 ms of forced
  latency it settles near 170 ms (round trip 150), and duplicated commands
  appear only while it adapts to the sudden change. The server's estimates
  now follow the real lead: legacy rewinds 56 and 182-185 ms, enhanced 16 ms,
  and 120-124 ms with a 4-tic cap. Defaults stay off; real peers under
  jitter, loss and reordering remain open.
  Progress, 24 October: [simulated network conditions](mp-network-qualification.md)
  now cover delay, jitter (with the reordering it causes), loss and duplication on
  Windows and POSIX, seeded for repeatable runs (`net_forceJitter`,
  `net_forceDuplicate`, `net_forceSeed`, `netImpairment`). They replace a
  Windows-only lag queue that dropped datagrams over 1,400 bytes, so a client
  could not connect with `net_forceLatency` set. Native cases and a wiring
  contract carry eleven failing controls. Loopback probes with three bots in
  both prediction modes step through clean, 50 ms, 50 ms with 0-40 ms jitter,
  10% loss, 20% duplication and combined conditions: no resyncs in any phase,
  the client's lead follows the round trip, the server duplicates a command in
  at most six snapshots a phase, and rewinds follow the real lead (legacy up to
  the 200 ms cap, enhanced 0-16 ms). A client connecting with 80 ms, jitter,
  10% loss and 5% duplication already set joins on its first challenge. Real
  WAN peers and the defaults decision remain open.
- [ ] **MP-08 — P1, qualification and decision: network and content interoperability.**
  Qualify real cross-platform/architecture peers over IPv4 and IPv6, fragmentation/
  MTU/rate limits, congestion, high player counts, discovery and reconnect. Address
  or explicitly document single-address DNS selection: the current resolvers
  prefer an IPv4 result and do not provide a bounded multi-address/family failover
  sequence. Exercise ordered pure assets, content-only mods and explicit trusted
  local code-module admission. Keep the same-platform pure compatibility token
  distinct from cryptographic module verification or anti-cheat; standard builds
  do not enable direct asset downloading. Document clear rejection of unsupported
  protocols: retail 2.85 interoperability is a separate future scope decision,
  not a version-number change to openQ4 2.41 or a prerequisite for retail assets.
  Progress, 18 October: fixed command-argument ownership during list growth and
  reload replay, which dropped the baseline client's `connect` command. The
  [retail ledger](retail-baseline-ledger.md#stage-two-connection-regression)
  records a passing four-role stock baseline, 185 native checks and a failing
  shallow-copy control. The broader peer/architecture/interoperability gate
  remains open. The player [networking guide](../user/multiplayer-networking.md#ipv6-connections)
  now explicitly documents single-address DNS selection and the numeric-address
  workaround when the chosen endpoint is unreachable.
  October 22: published 0.13.0 and the voice-enabled candidate explicitly refuse
  each other in both directions: missing packages with pure checking, declaration
  checksum mismatch without it. The four scenarios produce no unknown voice
  messages, but no mixed-release peer joins or transmits; they do not qualify
  mixed-release voice. Capability-gating regression checks pass separately.
  [Exact compatibility scope](audio-voice-evidence.md#mixed-release-voice-check-22-october-2026).
  The [cross-platform peer evidence](retail-baseline-ledger.md#cross-platform-pure-peers-18-october-2026)
  adds passing Windows-client/Linux-server IPv4 and scoped IPv6 pure joins and
  successive reconnects. Canonical ZIP metadata fixes otherwise identical
  host-built PK4s failing package identity. WAN impairment, concurrent load,
  discovery, other architectures and the remaining content cases stay open.
  October 23: hostname connections now try up to eight resolved addresses:
  the historical first choice, then alternating families, with three
  unanswered challenges each. A runtime probe joined an IPv6-only loopback
  server through `localhost`: after three unanswered challenges to
  127.0.0.1 the client moved to `[::1]` and entered the game. Native ordering
  and failover tests cover the shared helper. The networking guide documents
  the sequence. Real multi-record DNS, WAN impairment and concurrent load
  remain open.
  Progress, 24 October: simulated WAN conditions now exist on every platform
  (see MP-07). With 20 bots on a dedicated server, one remote client holds
  16-17 ms frames and a steady 140-148 ms prediction target under 50 ms
  latency, 10% loss and 20% duplication, with no deferred snapshots or
  overflowing messages. Earlier resync bursts traced to CPU starvation on the
  shared machine; a client that cannot hold 60 Hz still falls behind toward the
  1 s cap ([evidence](mp-network-qualification.md#high-player-count-24-october-2026)).
  Real WAN peers, load across machines and discovery remain open.

## Audio and voice

Sources: [audio implementation and remaining limits](audio-modernization.md),
[retail reverb](retail-audio-reverb.md), [networking guide](../user/multiplayer-networking.md).

- [ ] **AUD-01 — P1, investigation and qualification: retail distance semantics.**
  Audit listener/source radius and authored range units against retail audible
  fixtures and distance curves before changing attenuation defaults. Both
  `DOOM_TO_METERS` and `METERS_TO_DOOM` in `src/sound/sound.h` are currently 1.0;
  the older audio report's unit-mismatch explanation is not an established current
  defect. Reconcile that report with measured source/listener behavior rather than
  applying a speculative 39.37 conversion. Preserve the authored mix and already
  implemented spatial/HRTF/EFX/reverb behavior.
  Progress, 20 October: the [current distance audit](audio-modernization.md#current-distance-audit-20-october-2026)
  passes 54 actual emitter/OpenAL measurements across three original shaders,
  with default linear and optional quadratic curves. Source/listener coordinates
  and radii remain in map units; OpenAL rolloff is zero and does not double the
  engine curve. The failed initial harness calibration is preserved. Defaults
  remain unchanged; physical audibility is still pending.
  October 21: the mod wet-path reference-distance defect is isolated and measured
  under AUD-04; no change was made to dry attenuation or either unit macro.
  October 22 audit: the remaining gate is human listening on real speakers or
  headphones against retail. The measured distance-curve audit is complete;
  keep this item open until that listening pass is recorded.
- [ ] **AUD-02 — P1, qualification: physical device and timing lifecycle.** Test
  default/selected endpoint loss and return, hotplug, pause/resume/slow motion,
  cinematics, map/restart and long sessions on target OSes. Verify audible output,
  not just backend initialization; include physical Arena pause/resume after its
  game-audio clock ownership correction.
  October 22 audit: the remaining gates require physical devices and target-OS
  audible-output checks. Counted API recovery tests and the long local voice
  session support those checks but do not replace them.
  October 23: a lost or reopened output no longer ends the one-shot sounds it
  stopped. Dialogue and effects restart at the scene clock with loops and queues,
  no voices are allocated while the endpoint is gone, and a line paused across
  the change resumes in place instead of from its first sample. A simulated
  outage (`s_testDeviceInterruption`) qualifies this path in stock gameplay;
  physical endpoint loss, hotplug and OS breadth remain the gate.
  [Output recovery evidence](audio-voice-evidence.md#output-recovery-layout-changes-and-memory-pressure-23-october-2026).
  October 24: the output-recovery, subtitle and scene harnesses pass on Linux x64.
  That is Ubuntu 24.04 under WSL2 with Mesa llvmpipe and the system OpenAL Soft 1.23.1,
  covering output loss, paused resume, live layout and HRTF resets and both stream
  fixtures. A long session replays six maps' openings three times in one client
  with flat audio residency, voices and stream reservations. Physical devices,
  hotplug, macOS and other distributions remain the gate.
  [Linux and long-session evidence](audio-voice-evidence.md#linux-voice-output-loss-and-long-sessions-24-october-2026).
- [ ] **AUD-03 — P2, implementation and qualification: bounded decode and compressed
  streaming.** Current decode admission bounds job count, while each job can
  allocate a complete PCM sample. Measure compressed input, pending decoded PCM,
  retained CPU data and uploaded OpenAL buffers together; set byte budgets and
  backpressure where needed, including Android low-memory/map-cancel cases.
  Add bounded streaming for music/VO with correct leadin/loop, seek/save restore,
  pause/time scale and underrun behavior. Existing queued PCM and decode jobs do
  not by themselves establish compressed streaming. Android's required memory
  bound can ship before optional streaming completion; keep those exits separate.
  October 21: compressed input, fixed decoder arenas and pending Vorbis PCM
  have a 64 MiB admission budget with backpressure and cancellation accounting.
  Ogg tracks above 512 KiB decoded size now stream from the VFS/PK4 through
  fixed input/decoder buffers and bounded PCM queues, with a separate
  32 MiB active-stream reservation limit. PCM/seek/overlap/loop tests and stock/
  Awakening gameplay at a 16 MiB decode budget pass pause, time scale, restart,
  save/load and gain checks without rejected tracks. `listSounds` reports sample,
  envelope, pending decoder and stream costs. A joint 256 MiB managed-payload
  budget now admits CPU/OpenAL data, envelopes, decoder arenas and conservative
  queues together, including WAV/ADPCM and bounded two-pass RoQ loading.
  Stock/Awakening tests pass at 192 MiB; deliberate exhaustion retains active
  audio, refuses new data without caching beeps, retries after budget recovery
  and survives repeated restart without reservation growth. Metadata/provider
  process memory, lengthless streaming, loading-performance, Android low-memory
  callbacks and device breadth remain open.
  [Implementation and evidence](audio-voice-evidence.md#aggregate-payload-admission).
  The October 22 queue correction retains about one second of audio within the
  same reserved bytes. This item still includes automated and implementation
  work as well as physical/mobile qualification; it is not a listening-only gate.
  October 23: an operating-system low-memory notice (`SDL_EVENT_LOW_MEMORY`)
  now frees earlier levels' samples, CPU copies OpenAL also holds and this
  level's samples idle for `s_trimIdleSeconds`, never anything a channel uses;
  freed samples reload when played. Ogg files without usable length metadata
  now stream, counted by their envelope pass and seeking sample-exactly through
  a small stb_vorbis extension; the one-hour streamed-track limit is gone, and
  the envelope pass runs on job workers during level loads. A notice from a real
  Android/iOS device, provider/process memory and device breadth remain open.
  [Memory and streaming evidence](audio-voice-evidence.md#output-recovery-layout-changes-and-memory-pressure-23-october-2026).
  October 23, second round: a streamed track started on a recycled voice never
  played, because OpenAL counts buffers queued on a stopped source as already
  processed. Once the voice pool had cycled, music, long lines and late ambience
  loops started and stopped every frame. Flushed sources now rewind, and a
  production queue test covers the case. A sweep of every stock and Awakening map's
  opening finds streams playing on recycled voices and records each level's
  residency: at most 193.8 and 242.1 MiB after an opening, with a process peak of
  255.7 MiB under the 256 MiB budget and no refusals. Device and mobile budgets
  remain open.
  [Scene and residency evidence](audio-voice-evidence.md#authored-scenes-centred-reverb-and-portrait-captions-23-october-2026).
  October 24: replaying six maps' openings three times in one client leaves each
  map's residency flat, within 83 KiB of its first pass, with voices and stream
  reservations unchanged. On Linux the trim, both stream fixtures and recycled-voice
  streams pass as on Windows.
- [ ] **AUD-04 — P2, implementation and qualification: surround and mod reverb.**
  Resolve `SSF_CENTER`/VO placement on 5.1 with stereo/HRTF fallback and nonzero mod
  room-rolloff unit handling. Keep stock zero-rolloff behavior intact.
  October 21: mod rolloff is repaired and measured using OpenAL loopback audio;
  stock zero rolloff and the dry mix are unchanged. Mono global/radio dialogue
  and explicit `SSF_CENTER` sounds now use bounded direct 5.1 buffers on a
  centre-capable output. Positional NPC speech retains its direction. Loopback
  tests (26 checks) measure exclusive centre placement, the configured VO
  fraction and silent LFE on 5.1, 6.1 and 7.1 outputs, plus identical stereo,
  quad and HRTF fallback PCM; stock compressed and Awakening PCM
  gameplay pass pause, time scale, restart and restore. Physical surround
  devices, output-layout transitions and positional mod wet sends remain open.
  [Centre evidence](audio-voice-evidence.md#centre-channel-placement).
  October 23: speaker-layout, HRTF and limiter changes reset the open device in
  place instead of reloading every sample, and playing voices re-route at their
  scene clock when the output gains or loses a centre speaker, including after
  a reopen onto another endpoint. Stock gameplay qualifies live 5.1, stereo and
  HRTF transitions on rendered output. Physical surround devices and positional
  mod wet sends remain open; stock content has no centred positional sound.
  October 23, second round: OpenAL applies no distance attenuation to the direct
  5.1 channels of a centre-routed voice, so a mod reverb's room rolloff never
  reached its sends. The engine now applies it. On OpenAL loopback, those sends
  now fall off exactly as a mono source's do (half at twice the minimum
  distance, a quarter at four times) with standard and EAX reverb, and stock
  presets are unchanged. Physical surround devices remain open.
- [ ] **AUD-05 — P1, implementation: functional multiplayer voice.** Capture,
  codec, transport and playback are implemented with explicit microphone consent,
  push-to-talk, local-only testing, connection-scoped mute, server moderation and
  existing recipient policy. The versioned 8 kHz mu-law path uses independent
  unreliable 20 ms frames, 80 ms capture/playback rings, late/duplicate/rate
  rejection and a server mailbox flushed after snapshots without retry backlog.
  October 21: Windows listen and dedicated servers with three real client
  processes pass bidirectional rendered-tone playback, volume, real-time pitch,
  mute/receive/moderation, restart, reconnect/slot reuse, loss/reorder, delayed
  frame rejection and congestion recovery. At 2,000 B/s voice yields while
  snapshots continue. Capture fault/lifecycle tests execute production code
  without a microphone. The real settings adapter and SDL dummy callback path
  also pass local-only testing, tab-exit closure and consent revocation, with
  inspected retained and Classic engine screenshots. Voice admission now tracks
  sender clock drift with a bounded slew (at most 2 ms per second of accepted
  traffic), and a simulated 24-hour drift/jitter/loss test passes. Physical
  capture, endpoint hotplug, independent-machine clock drift and OS/device
  breadth remain open; retain these qualification gates.
  October 22: the saved dedicated-server/two-client session reports 7,168.9 s
  (1:59:29), with all 120 intervals passing, continued admission after reconnect,
  bounded queues and rejected delayed backlog. Its old duration check allowed
  one missing interval, so this is long-session evidence, not a full two-hour
  pass. The harness now measures through the requested endpoint and excludes
  shutdown time. The requested two-hour rerun was cancelled at the user's
  direction; it is not required to record the useful existing evidence honestly.
  [Session evidence and limits](audio-voice-evidence.md#long-session-voice-evidence-22-october-2026).
  [Implementation and evidence](audio-voice-evidence.md#multiplayer-voice).
  October 24: voice playback follows an output loss like every other source.
  Frames are dropped while the endpoint is gone instead of being queued late, and
  playback starts again with the next frame after it returns. A simulated outage
  during the local test qualifies this with the real settings adapter. Physical
  capture and playback endpoints remain open.
  [Voice output-loss evidence](audio-voice-evidence.md#voice-chat-across-output-loss).
- [ ] **AUD-06 — P2, implementation and qualification: independent dialogue volume.**
  Address [#187](https://github.com/themuffinator/openQ4/issues/187) with a localized,
  persistent spoken-dialogue control in UI-01. Inventory actual dialogue routing
  across NPC speech, radio/comms, cinematics, scripted/BSE sources and Awakening;
  do not assume one channel or the multiplayer voice-chat CVar covers them all.
  Keep master/effects/music controls and authored distance/reverb behavior coherent.
  Qualify overlapping speech, mute, pause, save/restore, locale fallback and device
  changes, including proving that the control does not mute unrelated weapon audio.
  October 21: the localized archived control and central playback routing are
  implemented. Stock/Awakening gameplay tests cover overlapping speech/effect
  fixtures, mute, pause, time scale, restart, save/load and Turkish text with
  English audio fallback. Complete authored NPC/script/BSE/cinematic scene and
  physical device coverage remains open. [Evidence](audio-voice-evidence.md).
  October 23: an installed-asset routing audit classifies every reference to a
  speech shader with the production classifier. All 3,672 stock and 5,153
  Awakening-layer speech shaders are dialogue by sample path. Their 3,495 and
  4,912 references in NPC lip-sync keys, definitions, maps and scripts all
  follow the control, and no effect or GUI references one. Audible scene and
  device coverage remains open.
  [Routing audit](audio-voice-evidence.md#dialogue-routing-audit).
  October 23, second round: `s_logSpeech` and `audio_scene_audit.py` check speech
  as it plays. The first 30 s of all 29 stock and 13 Awakening maps, cinematics
  included, start 148 dialogue lines. No declared or flagged speech misses the
  control, and muting it silenced every dialogue voice in 378 probes while effects
  continued. Dialogue Volume also holds through a simulated output loss and in-place
  HRTF resets. Scenes past each opening, which need player input, and physical
  devices remain open.
- [ ] **AUD-07 — P1, decision, implementation and qualification: dialogue subtitles.**
  Address [#186](https://github.com/themuffinator/openQ4/issues/186) with UI-02/UI-04.
  Inventory dialogue-to-text/localization data available from installed assets and
  define licensed authored mappings for gaps; do not add extracted proprietary
  transcripts to the repository. Drive cues from actual voice playback, covering
  interruption, overlapping/radio speech, pause/time scale, save/restore and locale
  fallback. Provide readable scaling, contrast/background, speaker identification
  where available and persistent controls. Qualify SP/Awakening scenes and stereo
  HUD placement; distinguish subtitles from optional full sound-effect captions.
  Missing transcript coverage must remain explicit rather than counted as complete.
  October 21: installed-asset inventories identify 2,268 same-name lip-sync/text
  mappings among 3,672 stock speech candidates, and 1,512 among 1,584 Awakening
  candidates. Reports retain identifiers and localization keys, not transcripts.
  The playback-driven overlay now uses verified single-variant shader or full
  sample-path lip-sync text. Localized, archived enable/size/background/speaker
  controls work in both UI modes. Stock and Awakening runtime tests pass muted
  audio, interruption/overlap, pause/time scale, restart, save/restore and English
  text fallback under Turkish. Pagination and native layout checks pass; missing
  transcripts are skipped. Portrait Awakening title-card collisions, the full
  scene/locale corpus and physical stereo-HUD qualification remain open.
  [Subtitle evidence and mapping policy](audio-voice-evidence.md#dialogue-subtitles).
  October 23: the inventory reports per-language transcript coverage. The Steam
  install's 2,268 mapped lines exist only in English tables; its French,
  Italian and Spanish tables carry no lip-sync text. Awakening's 1,512 lines are
  literal English declarations. Other menu languages therefore show English
  captions, which the player guide now states.
  October 23, second round: on screens narrower than 4:3, cinematic captions now
  hang below the cinematic artwork when two lines fit there, clear of Awakening's
  title text (visual specification 1.25; captures inspected). A lipSync default the
  game makes up for an undeclared name no longer hides a sample-path transcript.
  In the map-opening sweep 65 of 148 dialogue starts have a transcript. Every cue
  shown had one, and no transcribed line lacked a cue while a slot was free. The
  full scene/locale corpus and physical stereo-HUD qualification remain open.
  October 24: the stock subtitle runtime harness (16 checks) and a four-map speech
  sweep also pass on Linux x64.

## Desktop platforms and packaging

Sources: [platform support](platform-support.md), [Deck QA](steam-deck-qa.md),
[Linux ARM64 evidence](linux-arm64-signoff-evidence.md),
[macOS policy](macos-support-matrix-policy.md), [macOS evidence](macos-signoff-evidence.md).

- [ ] **PLAT-01 — P1, qualification: Linux x64 and Steam Deck hardware breadth.**
  Broaden physical GNOME/KWin/wlroots/SteamOS, Wayland/XWayland, audio/input hotplug,
  suspend/resume, HiDPI/display and package coverage. Execute the Deck hardware
  checklist across available LCD/OLED/game/desktop modes and Steam Input routes.
  Its engineering implementation is already present; hosted compositor/WSLg tests
  cannot substitute for its remaining physical-device checks. Retain the specific
  CachyOS/RTX 3070 pacing report until matching evidence closes it.
- [ ] **PLAT-02 — P1, qualification: Linux ARM64 promotion.** Use physical
  desktop-GL-capable AArch64 hardware for native-Wayland SP/save-load, MP peers,
  packaged dedicated/client, audible audio, input and display recovery. Bind the
  accepted reports to exact candidate archive/runtime hashes under the existing
  evidence policy before changing the preview release tier.
- [ ] **PLAT-03 — P1, implementation and qualification: Windows ARM64 client.**
  Add automated client startup/renderer/audio evidence, then real-hardware SP/MP,
  save/load, controllers and package checks using available GL/Vulkan drivers.
  Native build/stage and assetless dedicated startup already exist and do not
  establish client support.
- [ ] **PLAT-04 — P1, qualification: macOS arm64 release evidence.** Use real Apple
  hardware/compliant Apple-hosted workflow at the documented macOS 11 floor and
  latest supported public macOS. Qualify both published package variants, SP/MP,
  dedicated scope, Retina/displays, input/audio, Finder/terminal/DMG/copied-app
  discovery, signing/notarization/Gatekeeper and matching symbols. Run the existing
  full Signoff/CollectResults validators before first-class claims. Legacy evidence
  schema companion-SHA fields must describe the in-tree source identity.
- [ ] **PLAT-05 — P2, investigation and qualification: Apple renderer and
  packaging decisions.** Recheck historical points/pixels/letterbox, failed
  context/MSAA preferences, VBO workaround cost and module transitions on current
  hardware. Qualify MoltenVK separately; retain its translation-layer description.
  Intel/universal2/Rosetta publication, removing the Metal-bridge package, native
  Metal and retiring comparison backends require explicit policy and evidence
  decisions; an old plan is not authorization to change the current release matrix.

## Engine loading safety and developer tools

Sources: [job service](parallel-job-system.md), [loading caches](loading-cache-modernization.md),
[runtime refinements](core-runtime-refinements.md), [map workspace](level-editor-modernization.md),
[AAS compiler](aas-compiler.md), [dmap](dmap-compilation.md).

The broader map-editor implementation remains **paused** as recorded in its
reference. TOOL-01 through TOOL-04 preserve the outstanding scope; this planning
consolidation does not resume it. Compiler/runtime compatibility fixes and the UI
visual editor have their own active items.

- [ ] **CORE-01 — P1, qualification: foundation final-package evidence.** Repeat
  job on/off, renderer-budget, retail baseline, map-cycle/cancellation and
  deterministic dedicated shutdown checks on clean committed final packages and
  required platforms. Keep installed content read-only and dedicated BSE disabled.
- [ ] **CORE-02 — P2, optimization: cache and loading promotion.** Investigate cold
  load regressions, per-file Sync, cache identity and rewrite churn before enabling
  learned/generated-cache experiments. Default worker DDS reading already exists.
  Require cold/warm baselines, corrupt-cache fallback, bounded memory and cancel/
  restart/disconnect coverage; generated data remains disposable under savepath.
- [ ] **CORE-03 — P2, implementation: justified background asset work.** Extend
  detached decode/transcode/upload scheduling and portal-aware prioritization only
  after profiling, with immutable ownership handoffs, backpressure, cancellation
  and main-thread adoption. Do not move game callbacks, GL calls or live parsers
  onto workers without a proven lifetime and thread-safety contract.
- [ ] **CORE-04 — P2, implementation and qualification: compiler and safety debt.**
  Replace `/Zc:strictStrings-` with strict-string compliance; broaden sanitizer
  gameplay and focused fuzzing for remaining parsers, event normalization and
  geometry. Preserve existing bounds, malformed-network rejection, archive/path
  safety and source provenance. Track reproduced issues individually rather than
  treating prior hardening as proof of every parser or full restore transaction.
  Reproduce historical RmlUi wrap/revision and four native input fixtures' SDL
  subproject-header warnings on a fresh current configure; repair remaining
  dependency/header mismatches without updating dependencies solely to satisfy
  an obsolete warning. Recheck lazy pre-cache/missing-retail-image diagnostics
  separately.
- [ ] **CORE-05 — P1, implementation and qualification: safe compiled geometry.**
  Resolve `hub2`'s generated 36,635,340-index runtime surface against the current
  16,777,216-index limit through safe partitioning or representation changes; do
  not simply raise safety bounds. Address `MAX_SIL_EDGES` and remaining compiler
  diagnostics individually. Gate on successful compile, runtime load, rendering,
  collision and AI behavior with bounded memory. Reproduce the historical `hub2`
  failure with the current compiler before selecting a representation change.
- [ ] **CORE-06 — P2, implementation and qualification: AAS tactical generation.**
  Complete cover/lean/corner/pinch/vantage generation or retain an explicit
  rebuilt-map limitation; path/swim compilation already exists. Test stock/custom
  rebuilt data and actual AI consumers, including malformed or absent tactical
  data. These compiler gaps remain independent of the map-editor pause.
- [ ] **TOOL-01 — P2, implementation: complete the map workspace.** Build on the
  existing transactional document service and source preview. Add docking,
  orthographic views/camera persistence, richer entity/model previews, typed
  properties and linked diagnostics. Qualify localized responsive layouts, native
  input/high DPI and desktop backends. This is not restored MFC Radiant.
- [ ] **TOOL-02 — P2, implementation: geometry and asset authoring.** Add lossless
  brush/patch adapters, grid/snapping/transforms, texture locking, one undo action
  per gesture, layers/groups/prefabs and safe rename/reference repair. Make asset
  indexing asynchronous and bounded. Test cancellation, mixed selections, large
  maps and preservation of untouched source.
- [ ] **TOOL-03 — P2, implementation: build and play workflow.** Integrate dmap/AAS
  progress, cancellation and source-linked diagnostics with an isolated play
  sandbox and editor-state restoration. Preserve previous playable output on
  failure. Consume CORE-05/CORE-06 compiler capabilities and qualify stock/custom map
  round trips and AI use of rebuilt data.
- [ ] **TOOL-04 — P2, qualification: authoring reliability.** Cover forced I/O
  failure, external edits, atomic saves, recovery, repeated undo/redo, renderer
  switches and Windows/Linux/macOS workflows. Declare startup/edit/selection/view
  latency budgets. Keep the known unbuilt legacy Radiant defects distinct from
  the supported experimental workspace and the separate UI visual editor.
  Reproduce and fix workspace labels disappearing after full video restart on
  GL/Vulkan; Vulkan reactivation helping one run does not close both backends.

## Deferred design decisions

These preserve uncompleted ambitions from old plans without presenting them as
promised features or retail compatibility defects. Promote a decision into a
workstream with scope, dependencies and acceptance before implementation.

| ID | Deferred scope and prerequisites |
| --- | --- |
| OPT-01 | Higher authoritative simulation rates: separate physics/script/prediction/demo/content design after HF-01 through HF-07; do not change tick rate to claim higher FPS. |
| OPT-02 | GPU skinning promotion for animation-heavy content: batch GL dispatches/persist source buffers and prove benefit. Current stock workloads did not justify default promotion. |
| OPT-03 | True HDR10/scRGB output, sparse/virtual textures, broad GPU-driven/async-compute work, background shader compilation, shadowed light-injected volumetrics and world-space GI: require measured need, target content/hardware and classic rollback. |
| OPT-04 | Live relay/delayed broadcast, multi-POV/multi-window audio, compression/export, persistent competitive identity/web/brackets: separate security, capacity, backpressure and reconnect designs. Forced client screenshots remain rejected. |
| OPT-05 | Overload/Harvester/Domination/Attack and Defend: keep unavailable until authoritative objectives/scoring, networking, bots and UI exist. Race/factories/rulesets remain outside accepted current scope. |
| OPT-06 | Awakening's unreachable grapple/concussion/tether/gravgun/compass content: explicit content-completion project, not a blocker for the integrated SP campaign. No expansion multiplayer module. |
| OPT-07 | HDR audio, ducking, geometric obstruction and reverb editing: optional authored-mix changes after retail audio qualification. |
| OPT-08 | Additional idTech titles, wholesale SP/MP source unification, broad third-party feature ports and extra cosmetic color syntax: require a product/maintenance decision, source/license review and concrete benefit; the old TODO is not an implementation mandate. |

## Release qualification and completion rules

- [ ] **REL-01 — P1, qualification: exact final-package matrix.** Build with
  project Meson wrappers/presets and restage current engine/renderer/game modules
  into `.install/`. Run SP, MP listen/client and dedicated roles against installed
  original assets, including campaign/mode transitions and save/demo cases.
  Record both passed and failed configurations, source/build identities and logs;
  no stale staged package or menu-only run qualifies gameplay.
  Use complete Git history for release version/save-layout generation; the current
  shallow-history rejection protects against erroneous legacy build-1 stamps.
  Test both clean installs and upgrades with existing archived CVars/configs,
  bindings, saves and mod selections. Qualify any default/config migration without
  erasing player choices merely to make upgraded installs match fresh defaults.
- [ ] **REL-02 — P1, qualification: visual and human evidence.** Use engine
  `screenshot` render-target captures and matched viewpoints/time. Perform actual
  motion, input latency, audible sound, accessibility and VR comfort checks on
  appropriate devices. Default to windowed tests. Fullscreen and input control
  require the project's specific prior user permission; never substitute OS
  screen capture or silently infer permission from a historical test plan.
- [ ] **REL-03 — P1, qualification: lifecycle and failure matrix.** Cover cold/warm
  starts, assets/cache failures, long sessions, map/campaign/mode changes, network
  loss/reconnect, saves/demos, device/surface/audio loss, resize/high DPI, pause/
  slow motion, background/suspend, shutdown and renderer/module recovery. Verify
  bounded resources, fallback and user-visible error behavior without lowering
  gates to turn historical failures green.
- [ ] **REL-04 — P1, documentation and promotion: close only proven scope.** Keep
  published downloads distinct from current-source features. Record withdrawals
  in the shared release-status policy, player status page and historical notes;
  exclude them from version/changelog baselines without deleting evidence.
  Reconciliation on 23 October 2026 restores 0.13.2 as latest and marks 0.14.0
  withdrawn. Update
  this roadmap, UI acceptance registers, support/capability matrices and curated
  release notes together. State hardware/backend exclusions, upgrade/reinstall
  requirements and opt-in defaults. Use the existing renderer promotion token,
  platform evidence validators, signing/symbol/licensing/package checks. A scoped
  local implementation pass, synthetic device or archived branch is not product
  acceptance. Record a deliberate exclusion when a feature will remain deferred.

## JKX rebuild from the upstream baseline

The [Jedi Outcast offline conversion evidence](jkx-jk2-offline-conversion.md)
tracks the retail BSP inventory, native export and compiler receipts, and
remaining campaign binding gaps. Offline geometry coverage and playable
mission qualification are separate acceptance checks.
The Kejim alarm, zap, and examination-bed callbacks now have native
bindings. The normal-input Post-to-Base route and Base exit remain
runtime acceptance gates.

The `jkx` branch starts at `main` (`ef29a3c2`), not at the old feature tip.
`feature/jkx` and `codex/jkx-lighting-experiments` retain the previous port as
references. Main remains the upstream tracking branch. The separate
`feature/q3-converter` branch also starts from main and owns the reusable integrated Q3-family
converter rebuild. Shared corrections,
including the SDL Hungarian console-key fix, BSP compiler split correction and
OpenGL cull-state correction, are reviewed independently on
`feature/engine-fixes` before entering JKX. Creating the branches does not qualify
or import those fixes.

Branch ownership and port order: `feature/build-tooling` owns compiler/Python/
analysis support; `feature/engine-fixes` owns reusable engine corrections. Both
start at `ef29a3c2`. Integrate their qualified commits into `jkx`, then root
`feature/jkx-mod` at that foundation. `feature/q3-converter` starts at the common
baseline and merges required tooling/engine dependencies. Root
`feature/jkx-gameplay` at the real mod foundation once available. Port mod loading,
geometry/collision/materials/visibility, lighting/models/animation/audio, player
rules, then NPC/scripts/persistence and the complete two-map Kejim route.

Use subagents throughout the rebuild for independent audits, patch drafts and
fixture design. Keep staging, shared builds and runtime validation coordinated
so parallel work cannot replace the binaries under test.

The complete `codex/jkx-lighting-experiments` tip `2eb601cf` remains in rebuild
scope alongside `feature/jkx`; do not exclude its lighting changes. Rebuild native
grid support, authored static/surface/sun/ambient export, shared projector ray
trimming and plane fitting, attenuation fixes, light tags/subgroups and diagnostic
controls in their owning converter/engine/mod components. Retain source identity
and each original qualification limitation. Carry experimental choices as explicit
profiles where appropriate; no wholesale merge or unmeasured lighting reset.

The native converter can inspect Raven's original light grid with `q3Convert
grid-info <BSP> <x> <y> <z>`. It reports raw time-zero ambient and direct RGB
and valid interpolation weight. The native fixture covers palette indirection,
light styles, sparse cells, and resource limits. Source-grid inspection is
read-only and independent of native rebakes. Release probes at the retail
Kejim spawn points matched independent BSP decoding. Post ambient RGB was
`(0.035418, 0.035418, 0.039114)` and Base was
`(0.202390, 0.202788, 0.206970)`, both at full valid interpolation weight.
The opt-in `q3Convert grid-write` command publishes loose native v8 ambient
atlases for matching converted maps with populated renderer area bounds.
It uses neutral visibility and relocation data and keeps the original direct
lighting separate. A Release fixture verified the two-area output bytes and
that a repeated import leaves them intact. A separate Release diagnostic
imported retail Kejim Post into an existing inline scene. Within an
8,192-probe budget, the import wrote 1,720 valid probes out of 7,547 slots
across 15 native areas, including 111 black-floor probes. A fresh OpenGL
launch preloaded all 15 areas from loose metadata and images. The original
native bake was restored after the diagnostic. Static-world exports with
empty area meshes remain outside this path. Visual quality, other backends
and a packed source-grid writer remain open.

- [x] **JKX-R01 - P1, formatting foundation.** Derive a clang-format profile
  from legacy id/Raven code, record explicit-type and expanded-statement rules
  in AGENTS.md, and supply a small before/after specimen. Qualified with
  clang-format 22.1.3: configuration, fixed-point formatting, C++20 syntax and
  token equivalence. No upstream source or gameplay code has been restyled.
  The supporting contract is [C/C++ style](cpp-style.md).
- [x] **JKX-R02 - P1, analysis baseline.** Connect the warm `jkx` resolverator
  service to a fresh Meson compile_commands.json. Windows clang-cl 22.1.3 Release
  builds passed for client/server, GL renderer and both game DLLs. Four selected
  engine/game/tool files have zero fresh diagnostic errors; existing warnings
  and 35 unbuilt generated test inputs remain explicitly outside this gate.
  Meson discovery and versioned diagnostic refresh are tested in resolverator.
  The portable Python build entry point passes focused dispatch/failure tests
  and the Windows incremental build; legacy shell/editor callers remain intact
  for incremental migration. Native Linux/macOS builds remain outside this gate.
  See [build and checker evidence](clangd-workflow.md). This does not qualify
  every translation unit, other render backends or the rebuilt JKX runtime.
- [ ] **JKX-R03 - P1, shared engine fixes.** Rebuild independently justified
  engine changes from the reference branches with scoped regression evidence;
  keep converter/game-specific changes on JKX. Initial scoped ports landed as
  `4727c9d4` (SDL console layout), `2e5532c0` (GL cull state) and `a9c011f2`
  (BSP crossing tolerance), integrated at `26627188`. Their native fixtures and
  the Windows Clang Release build pass. The integrated engine branch also owns
  linear grid atlases, CPU grid sampling, transient bake filtering, light roles
  and groups, projector diagnostics and the desktop OpenGL counters. Its
  renderer tree matches the integrated `jkx` renderer. Full-map performance and
  additional renderer/platform coverage remain open.
  Shared image tools now provide bounded native JPEG memory decoding, progressive/
  grayscale loading and recoverable malformed-input handling. The production
  allocator selection, four native test targets, Windows Release client/dedicated/
  GL builds and hidden image-upload/recovery controls pass. This supplies a
  converter dependency; cubemap normalization/orientation and broader platform
  coverage remain open. See [image evidence](bounded-jpeg-decoding.md).
- [ ] **JKX-R04 - P1, native mod separation.** Supply a real JKX game DLL built
  from canonical SDK sources, selected with fs_game jkx, and mod-owned content.
  Use the existing native module loader; no wrapper or placeholder game runtime.
  `feature/jkx-mod` now separately links the complete canonical SDK core and
  stages its native module/manifest under `builddir/jkx`. The Windows Release
  build and real native API-export probe pass. A hidden tool session exposed
  missing required manifest metadata; the template and six packaging fixtures
  now validate all loader-required fields. Base-game fallback cannot qualify JKX.
  Windows Release selected the JKX DLL and reached player spawn on both Kejim
  structural scenes. Normal gameplay and mod-content packaging remain open.
  See [mod evidence](jkx-mod-separation.md).
- [ ] **JKX-R05 - P1, incremental port rebuild.** Reintroduce converter,
  gameplay and presentation in bounded reviewed components with explicit types,
  consistent formatting, diagnostics, builds and relevant behavior evidence.
  The rebuilt game module must contain no STL use in game-owned code; use the
  existing idTech/SDK abstractions and extend their classes when an operation is
  missing. The rebuilt converter has the same no-STL requirement. Audit
  carried-forward sources and preserve ownership, ordering, allocation and bounds
  behavior. Keep generic library extensions independently reviewable; the old
  standalone converter remains a reference until replaced.
  The remaining SP subtitle containers now use `idList` and `idStr`, and the
  script variable checks use native float classification. The shared SP/MP
  subtitle fixtures passed cue selection, wrapping, timing, UTF-8 handling and
  the text and page limits with Windows Clang.
  Audit the historical deltas from `ef29a3c2b` to `036c5cb2a` and from
  `036c5cb2a` to `2eb601cf8`. The first range contains 231 commits (190
  touching files outside documentation). The second contains 47 (40 touching
  files outside documentation, six documentation-only and one merge). Track
  replacement behavior and superseded changes before counting outstanding ports.
  The non-activating Windows launch option from `53c672a3e` is rebuilt in
  `ec7d74f6a`. The Windows Clang Release client compiled and linked. The
  original staging run stopped on an unresolved OpenAL package. Subsequent
  Release builds resolved the dependency and staged matching binaries under
  `builddir`; quiet native Kejim runs have used the non-activating option.
  The native `q3Convert light-overlap` command reimplements the map generator
  from `c18ea1ef3`, `8c5c3930e` and `0c08fff9f`. It writes one variant per call
  with 0–25 identical lights and the historical shadow and radius choices.
  The fixture map supplies spawn origin and yaw, emitter origin and material.
  A Windows Release run verified zero and 25 lights, one-third radii,
  shadowless output, mover freezing, repeatability and rejection of invalid
  counts and existing output paths. The source fixture remained byte-identical.
  The existing Artus Mine area 10 prefab also generated the 0-, 12- and
  25-light controls in an isolated profile. In a console CFG the command is
  `q3Convert "light-overlap" <fixture> <output> <count> <on|off> "<fraction>"`.
  Native `dmap savePath shadowOpt 1 noAAS` compiled all three controls.
  Their PROC hashes match (`f4ad60f2c4801a3e3766d8eb5d9be63731b01adcbb99c9ba4b339fc14cc0f7db`),
  and their collision hashes match (`d5062009ca546476758dafb98c94ba73cf14e03b533721ce199e6cf975764bcb`).
  The source prefab was preserved. The Python `tools/tests/jkx_overlap_sweep.py`
  runner prepares and verifies a fixed-camera CPU timing sweep. One Windows
  Release session at actual 1920×1080, 8× MSAA and SMAA medium submitted 0,
  12 and 25 lights at the expected pose. Across 128 samples per case, mean
  CPU frame time was 1.137, 1.800 and 3.391 ms, with P95 of 1.481, 2.367 and
  4.396 ms. External PresentMon timing remains open. A five-second zero-light
  display-only retry lost 204,010 ETW events, so it yielded no valid timing.
  The native OpenGL capture in `c74baa0bd` passed at the same 25-light pose and
  framebuffer settings. Each of three samples per mode reported 25 receiver
  batches and 3,003,800 fragment invocations with or without shadows. Stencil
  work went from 25 batches and 5,820,800 fragment invocations to zero when
  shadows were off. Whole-frame capture with shadows reported 24,370,488
  fragment invocations per sample. These are driver counters from separate
  diagnostic frames. They do not measure elapsed GPU time.
  A later single 25-light PresentMon transport probe also failed: display-only
  tracking lost 50,397 ETW events and produced no usable timing result. The
  installed present-event ring option does not configure ETW transport buffers.
  No further matrix was run and external timing remains unqualified.
  `tools/tests/jkx_bespin_layout_benchmark.py` restores the historical Bespin
  baseline, screen, validation and qualification schedules. It compiles each
  candidate's shadows in an isolated profile, checks the source geometry and
  frozen grid, and uses the shared PresentMon capture checks. The command-line
  and native PROC checks passed. A live Bespin result still requires a matching
  bake-only baseline and a capture without event loss.
  A pinned local PresentMon 2.5.1 build with larger ETW transport capacity also
  remains unqualified. One-second profiler-only diagnostics lost 1,152 events
  with 64 KiB buffers and 4,563 with 128 KiB buffers at the same 64–256 MiB pool
  capacity. These are failure diagnostics, not performance comparisons. No
  subsequent game probe or loss-tolerant acceptance was used.
  In-map area isolation superseded the lighting experiment's prefab extraction,
  catalogue and assembly work (`e7ff4e941`, `7f485feac`, `da68f9640`).
  The rebuilt gameplay ownership branch and its packaging and qualification
  tools are integrated into `jkx`. Retail droid encounters and the normal
  two-map campaign route remain open. The external
  overlap timing tool is integrated. Its run with lost events remains unqualified.
  A fresh native conversion of both hash-verified retail BSPs exported all
  23 ceiling turrets, including the eight previously omitted placements.
  The roster check verified six Post turrets, 17 Base turrets, the three
  Post Easy-mode exclusions and eight separate lens recipients. The original
  published campaign maps remained byte-identical during the check.
  Historical combat-point selection (`a30a1ee6b`) is now rebuilt with source
  marker export, floor projection, reachable clear-shot selection and exclusive
  actor claims. The turret controller also restores the per-instance interval,
  100 ms firing-attempt schedule, movement and alert cues, and destruction splash.
  A sealed native fixture rejected an obstructed marker, moved two actors to
  distinct clear authored points, and released the first actor's claim when
  selection was disabled. The sound exporter produced all four native PCM
  cues, with movement audio matching the retail PCM exactly and only that cue
  looping. A second sealed fixture verified native movement and alert audio,
  alert expiration, destruction splash and exclusion of the attacking player.
  Smooth native aiming remains a deliberate difference from the old controller.
  Turret death EFX remains an unresolved dependency in the historical implementation.
  The rebuilt default-cadence fixture passed 224 ms shot gaps at 16 ms game
  ticks, blocked-line-of-sight rejection, five-point projectile damage,
  deactivation and native save/load restoration. The authored 320 ms override
  produced 336 ms gaps on the same ticks. The complete retail mission routes
  remain open. The DUCK fixture measured a
  24-unit hull reduction on a converted guard, kept the hull lowered under a
  ceiling, and restored standing after clearance. The authored NAVGOAL fixture
  recorded an E-11 hit during movement and subsequent arrival. DONTFIRE,
  inactive, cinematic, wait and ordinary scripted movement controls stayed quiet.
  Native RBSP fixtures also passed actor-local ICARUS readback across all four
  numeric comparisons, deterministic output and rejection of a string GET.
  A fresh retail export compiled Base with all 80 combat points and 17 ceiling
  turrets. Post initially exhausted the script candidate limit because combat
  points shared that count. With separate bounds, Post prepared all 271 combat
  points and 210 script runners, verified the first walkway callback closure,
  and linked the authored exit to the compiled Base. Five script runners were
  deferred. Post compiled with all six source ceiling turrets. Both maps passed
  the isolated `dmap savePath shadowOpt 1` checks and published map, script,
  entity, render, collision and navigation artifacts. The receipt preserves
  separate Base and Post producer hashes and the common JKX module hash.
  The corrected Release build passed the BSP, archive and material fixtures
  and exported a distinct fixed tripmine beam material. Clangd reported zero
  source diagnostics and 367 failures from its `ExtractFunction` check mode.
  The interactive follow-up used the retained-light export, which contained
  no surface emitters, subgroup tags or packed grid. A fresh grouped export
  published grids for every native area, with 2,071 valid probes across 16
  Post areas and 2,286 across 21 Base areas. The source roster matches both
  maps for fixed trip mines and explosive crates. Both opening ROQs are present
  and the Post map equips gameplay Jan. No gameplay check was run for this
  export. The rack-room capture showed missing panels that survived in the
  converted world mesh. A compiler trace found a three-sided brush fragment
  marking an open leaf opaque. With split halves independently capped and
  validated, the leaf stayed open and two foreground panel rays matched retail
  at 167.1 and 205.9 units. The repaired Post compiled with 14 areas and no
  leak. The new topology requires fresh grid files.
  In the published two-map profile, normal input from Base spawn killed the
  security officer, collected key 1, unlocked and crossed door 315, and then
  crossed coolant door 316 alive at 29 health. All six coolant actors spawned
  after the approach. The original observer rejected the approach at 16.45
  units off its nominal centerline. Rechecking the same log with the crossing's
  24-unit tolerance confirmed continuous movement and the actual door crossing.
  Normal input from Post spawn cleared ten navigation checkpoints, killed both
  shuttle guards, and reduced the tower counter from seven to four. Kyle died
  at checkpoint eleven under guard fire. The tower door and the rest of both
  missions still need continuous gameplay evidence.
  In a sealed Release fixture, Kyle and Jan played their retail cockpit voice
  cues through separate emitters while holding their authored torso and leg
  poses. Each actor matched all four authored jaw poses within 0.00005 units
  and returned to its pre-dialogue jaw position with zero measured drift.
  This qualifies the facial animation mechanism for those cues. The full
  opening scene remains part of campaign qualification.

  The native saber combat fixture now passes the three authored stance clips,
  40/60/100 sweep damage, strong-stance locking during a swing, guarded incoming
  damage and the 250 ms stagger window. This closes the bounded historical saber
  rebuild stage; it does not establish full campaign combat qualification.
  Bowcaster charge/release and native ricochets are ported from `1b7f5a605`,
  with opt-in retail view/world assets and the shared powercell reserve. Its
  Release fixture passed one through five charged bolts, correct reserve debit,
  insufficient-ammo refusal and five travelling ricochets. Fresh controller and
  converter diagnostics reported no errors; native BSP and saber tests passed.
  The overlay now inherits the previously converted Thermal roster, and image
  output slots are checked before transaction writes. Disruptor primary fire,
  toggle zoom, charged release and bounded full-charge penetration are ported
  with native hitscan and retail asset conversion. Native player
  deployment, one-second arming, mine beam/proximity checks, remote pack
  detonation and retail asset export are now ported. The historical ten-item
  reserves remain an explicit approximation of retail's five-item cap. These
  slices passed rebuilt native fixtures. Laser and proximity mines damaged
  exposed targets while covered actors remained unharmed. Remote detonation
  counted two owned packs, then zero on an empty press, with no additional
  ammo spent. The combined Give fixture selected all 13 weapons, refilled
  seven ammo pools, preserved spent ammo for weapons-only grants, restored
  resources without unlocking Force powers, and capped usable Bacta at five.
  The arsenal audit also found that the qualified saber fixture had no
  production weapon declaration or blade presentation. The native converter
  now exports the source hilt/tags and a standalone optional saber loadout;
  the native weapon restores the historical dual-beam blade, ignition, solid
  clipping and source sound cues. The production fixture measured a 40-unit
  blade shortening to 11.56 units against solid geometry, with two area-referenced
  beams that cleared on weapon switch and death. The toggle fixture also passed.
  The first combined export exposed a tagged-view budget failure: the retail
  Trip Mine image exceeds 1 MiB by 44 bytes. Its aggregate output budget is now
  4 MiB with the existing memory/work limits retained. Thermal runtime verified
  charging, reserve debits and fuse/contact damage, but inherited SDK speed 700
  overrode velocity 900. The generated Thermal and mine/pack definitions now
  set native speed explicitly. Source-backed follow-ups restore mine/pack ammo
  pickups, world-model animation lookup, Saber toggling and non-player bolt
  muzzle illumination. Fresh diagnostics passed. Independent world-model
  animation and NPC bolt illumination still need campaign qualification.
  Native source-pickup acquisition now has explicit slot registration, bounded
  shared ammunition, duplicate/full refusal, difficulty filtering and ammo-only
  isolation. Its native policy fixtures and Release build pass. Converter mapping,
  asset closure and ordinary-touch qualification are delivered separately.
  The converter now retains the 14 historical source weapon/ammo classes through
  source-only native aliases, preserving IDs, count, difficulty and activation
  metadata. A dependency-checked pickup bundle adds the missing item declarations
  and actual rocket-ammo model/icon. Native writer and malformed-input fixtures
  pass. The campaign driver now exports the ten historical advanced-weapon
  bundles before the source-pickup aliases and verifies the native rocket-ammo
  model. Three offline dependency-order/publication/failure checks pass.
  Both retail maps compiled. The native gameplay fixture acquired all 14 source
  pickup classes by touching them.
  Static-model material identity now compares terminated names rather than
  unused bytes in fixed buffers. A five-surface fixture checks duplicate-name
  elimination, per-face ownership and repeated exports after allocation churn.
  Canonicalizing existing generated assets remains a separate verified refresh.
  Actual arsenal export exposed DetPack's visible unlit panel referencing
  an extensionless authored shader through a `.tga` model name. Model shader
  resolution now prefers exact declarations, then known image-suffix aliases,
  before attempting an implicit image. Both MD3 and skeletal bindings share
  this rule; no missing-image placeholder or surface deletion is introduced.
  Opt-in developer receipts now expose actual corpse/item impact impulses,
  per-body blast falloff and AF impulse-threshold restoration. They require
  both developer mode and the explicit actor probe flag; ordinary gameplay
  emits none. The native combat fixture measured impulses on all 13 ragdoll
  bodies, stronger nearby than distant item motion, and no motion behind cover.

  The DEMP2 fixture passes primary damage and short/full alternate release,
  canonical reserve debits and silence while charging. The Thermal fixture
  exposed a missing retail weapon-number 10 grant: it remained on Bryar. The
  native Give mapping now resolves 10 to Thermal, and the combined Release
  fixture selected it with the other 12 weapons.
  The Disruptor runtime fixture separately exposed charge units being lost
  at the native hitscan boundary: full charge spent 30 ammo and penetrated the
  correct three targets but dealt 12 instead of 120 damage. JK2 Disruptor
  shots now forward their charge factor while ordinary SDK hitscans retain
  their existing scale and owner powerups remain applied once. Release build
  and fresh diagnostics passed. The rebuilt fixture measured 14 primary damage,
  12 short-charge damage and 120 full-charge damage, with three penetrations
  and no damage through the solid blocker.

  The dynamic-score port from `4d884ee7e` passed a muted runtime fixture.
  It verified exploration, hostile action, the authored transition and a
  350 ms mixer entry offset, cinematic override and restart, and death cue
  retirement. Uninterrupted campaign cue timing and save/load remain open.
  `aa5b0b81a` ports inert placed MD3s and authored solid bounds. Native RBSP
  fixtures, both retail map compiles and a representative native solid trace
  passed. NPC routing stays in campaign-route qualification. The E-11 muzzle
  fixture passed after `f2e04b258`. Standing
  and crouched shots launched from the animated muzzle and damaged Kyle.
  The crouched shot used firing torso and crouch-idle leg clips together.
  Standing up removed the spine correction.
  The voice fixture for `0801420f7` and `6a25733bb` exported 120 retail
  samples across five profiles. A native guard played its battle cue on
  acquiring Kyle and its pain and death cues on taking damage. The native
  exporter for `e55252e87` verified all eight retail footstep samples and
  emitted the authored walk frames 7/21 and run frames 9/21 for guards
  and officers. The live fixture played both clips on each grounded actor.
  Each clip started exactly two sounds from its assigned clank or boot family,
  and idle played none. Campaign chatter coverage remains part of the route test.
  The `976eb771c` rack fixtures passed native BSP tests for stationary
  supplies, no-fill flags and difficulty-specific quantities. Cargo and
  hidden supply drops landed in `40fc5c74e`. A fresh retail conversion
  compiled both Kejim maps. The offline verifier matched the original BSPs
  to 67 inert models, 27 racks, 13 cargo props and 83 emitted solid hulls,
  and verified the emitted drops and native compile artifacts. An isolated
  Kejim Base run collected the rack #73 medpac, verified cargo #1664 rejected
  light damage and broke under native heavy damage, and collected its revealed
  medpac by ordinary movement. The test used explicit diagnostic approach
  offsets and native damage commands. Rack slots use the centers of the source
  jitter ranges. Ammo racks use a native solid hull that can block Use traces.
  The `ffd90df7a` `give` fixture passed in Kejim Post. It verified explicit
  health, armor and battery values, health clamping and invalid battery
  input, and selection of the E-11 after `give weaponnum 3`. Ammo reserves and
  five usable bacta canisters also passed. The historical seven-pool test
  still requires the rest of the arsenal. The timing fixture for `66ae84cf6`
  passed the restored saber damage-window boundaries. The isolated guard test
  for `f5fb2abac` verified one front deflection at the original 1,150 units
  per second. Kyle stayed at 100 health and the returned bolt damaged the
  shooter. Rank-zero and rear shots damaged Kyle. The directional fixture for
  `f8c60624a` selected all seven retail fast-stance attacks through normal
  input and alternated consecutive neutral swings. Melee parry and the other
  two stances subsequently passed the bounded combat fixture described above.
  The opt-in anatomical model and native rig exports passed a retail asset
  comparison. Across 73 joints and 250 frames from 11 clips, maximum world
  translation drift was 0.00000432 units and maximum basis drift was 0.0000115.
  The two-body runtime fixture transferred death frame 40 across all 73 joints
  with 0.000063 units maximum position error and 0.000004 maximum basis error.
  Settling and hinge behavior on the full retail rig remain open.
  The full retail rig fixture completed 101 samples over ten seconds after
  one impulse. Its limb-length and settling checks passed, but elbow/knee
  articulation failed. This result leaves the full-rig gate open.
  A later calibrated trace articulated and settled, with segment error below
  0.000033 units, but its joints were below the fixture floor. It cannot qualify
  support. The opt-in model now uses Raven's 24-unit feet-origin adapter; exact
  AF pose caching normalizes that visual offset once for joints and bounds.
  Ordinary AF pose behavior is unchanged. A supported native fixture checks
  final-frame continuity, floor support and articulation. Its rebuilt runtime
  result remains open; no visual twisting claim is made.
  The subsequent Release supported-rig fixture passed 201 samples: original
  floor Z was 0.25, minimum joint Z was 1.335235 and final minimum was 2.061585.
  All 73 joints transferred with 0.000095-unit maximum position error, segment
  lengths stayed within 0.000032 units and native physics reached rest with no
  final drift. This qualifies the offset/manual-calibration fixture, not the
  still-open production guard binding and automatic per-death calibration.
  Production source now binds base Stormtroopers to the separate anatomical
  model/rig, with automatic captured-frame hinge axes. The original normal
  model hierarchy and three legacy death clips remain intact for derived
  callers. Versioned anatomical bundles require all 25 standing deaths and the
  crouched death; generated definitions are checked with idLexer. Selection is
  scoped to the matching model, and authored script kills retain their bypass.
  The historical blast falloff/body-count impulse handling and advanced-weapon
  corpse/item impulse metadata are also restored. Fresh export, real combat
  death and impulse checks remain open; the earlier fixture does not close them.
  The Stun Baton runtime fixture for `3f5cc1fa9` passed. Both fire inputs dealt
  20 damage up close. Out-of-range and wall-blocked targets took no damage,
  and the blaster ammo reserve stayed fixed. Campaign acquisition remains open.
  The Repeater (`6b7e988b7`) and Flechette (`f5356d451`) passed both fire modes,
  direct and splash damage, shared metal-bolt reserve and insufficient-ammo
  checks in one sealed map. Campaign acquisition and the remaining arsenal
  are open.
  The rocket launcher fixture for `257fb5203` verified 900-unit primary and
  450-unit alternate speeds, one-round debits from 25 to 22, direct damage,
  separate native splash, and a locked alternate turning toward a hostile
  actor while an unlocked shot hit its straight-line receiver. The native
  damage definition applies uniform splash damage to these breakable controls.
  In isolated fixtures, the Interrogator maintained hover behind a blocking
  wall, then delivered one contact hit and nine one-second poison ticks after
  that wall was temporarily opened. The Probe navigated with a populated
  centered flight AAS, reached its authored marker volume and delivered a
  1,600-unit bolt for five damage on Medium. Retail-map droid qualification
  remains open.
  The Force presentation port from `f692f1704` exported eight retail cues
  and the original Lightning texture. An isolated runtime fixture verified
  denied Lightning spent no energy and created no cue or beam. Accepted
  Lightning played one cue and registered one native beam, release freed it,
  and Heal played its cue and restored health. The receipts cover engine
  sound playback and renderer registration. Final pixels and audibility were
  outside this check.

  The cross-map receiver overlap audit from `85d98d4fe` landed in `c0e88a29a`.
  Four offline tests passed. The loose Artus controls and a loose Kejim Post
  versus retail Air Defense PK4 comparison reported no unresolved light
  volumes. The tool measures static geometric overlap on world receivers.
  The rebuilt transient atlas fixture from `778efd435` baked three sealed
  rooms with 18 valid probes each. The actor, bound attachment, temporary
  brush and its child and light left irradiance, visibility and relocation
  atlas bytes identical to the reference. The permanent material control
  changed only irradiance. The Windows Release test used OpenGL.
  The mounted glow port `401686d1d` passed native material fixtures and the
  Release exporter produced the retail chair's inverse-alpha mask over opaque
  diffuse with a power-controlled shader parameter. The port approximates the
  historical scrolling source with a steady tint. A sealed Release fixture
  verified the relay power transitions, ordinary Use, both next-barrel
  reticle projections and hostile damage routing. Lethal damage ejected the
  living rider synchronously before the stock vehicle destruction path ran.
  The Outcast fall-damage port `b4e92551a` passed Windows Release and fresh
  Player.cpp clangd checks. Normal movement from a 128-unit ledge caused no
  damage. A measured 255.99-unit drop cost 15 health at Force Jump rank 0
  and zero at rank 2. Armor absorbed zero and each drop logged one landing.
  Water and campaign-route validation remain separate. The external overlap
  runner `b6a829fcc` rejected its first run after ETW event loss and timeout.
  The Outcast crouch-jump port `881305a31` passed a sealed Windows Release
  fixture using ordinary jump and crouch input. Measured foot rise was 31.99
  units standing and 55.99 tucked. Standing in clear air lowered the feet.
  A standing player entered a 39-unit ledge while descending at 79.92
  units per second, stepping from 29.25 to 39.25 units of foot elevation.
  Obstructed stand-up and the retail control-booth route remain unverified.
  The Gonk port `e1441733f` passed retail asset export and the native three-point
  ICARUS fixture. After staging its actor definition and restoring the neutral
  AI team (`197f9df5e`, `fd69692c2`), a sealed Windows Release fixture verified
  ordinary Use transfers of 100 and 1,775 charge, no transfer at full charge
  or empty reserve, and an 80.14-unit native AAS movement leg. The complete
  retail patrol and equipment consumption remain outside this fixture.
  The floor-station port from `b882659d3` passed a Windows Release held-Use
  fixture with retail assets. It verified shield refill and empty state,
  loop stop after release, and a four-unit ammo packet delivering 4/2/1
  to the three pools. Using a station with full pools spent no charge.
  The retail placements and cross-map persistence remain outside the fixture.
  The security monitor runtime `261eaad84` passed a sealed two-camera Windows
  Release fixture. Held Use opened and kept the first camera, its named aim
  target updated the view, and a fresh Use selected the second camera.
  Movement exited, restored the original rendered view and controls, and left
  Kyle visible at the console. Both retail maps compiled with the camera
  converter `c69742036`. A read-only comparison against BSP entity records
  verified six camera bindings, five authored aim paths and all three monitor
  links. The installed archives lack the two referenced entry and exit cues.
  Camera destruction and retail monitor traversal remain unverified.
  The opt-in `dmap savePath` compiles full maps into the writable profile.
  A Windows Release fixture verified scoped PROC, CM, AAS and leak output,
  including stale PROC and region files in the runtime directory. Ordinary
  dmap still writes its outputs to the established runtime and development roots.
  `tools/build/convert_kejim_campaign.py --campaign kejim --title jk2`
  takes explicit Outcast and Quake 4 installation paths and a fresh
  output directory under `.tmp`. A Windows Release run exported and
  compiled both maps, bound the Post exit to the verified Base geometry,
  and published an isolated profile with binary and map hashes. This
  qualifies the conversion pipeline. Normal play and dependency closure
  remain open.
  Both compiled maps spawned a live player with the matching Release
  binaries. The Base smoke observed 100 health and 0 armor, and Post
  observed 100 health and 50 armor. Both equipped the SDK blaster
  fallback. The smoke loaded each map directly and did not exercise
  the authored inter-map transition.
  The player Bryar view exporter converts the retail pistol mesh and
  the hand model's 15 tag poses into a native rigid model and clips.
  Native fixtures verified the fixed root, animated pistol joint,
  composed flash joint and malformed-tag rejection. The retail export
  matched 359 vertices, 332 triangles and all 15 weapon and muzzle
  poses. The two-map driver selects the native Bryar in slot zero
  and unlocks the E-11 through guard drops. Both retail maps exported
  and compiled with AAS32 and `shadowOpt 1` in the same isolated
  Release profile. All 12 published artifact hashes matched after
  the route probes restored their temporary map and script edits.
  A sealed Windows Release fixture verified 14 primary
  damage for one round, 42 charged damage for three rounds, unchanged
  FOV, and save restoration without an extra shot. The full campaign
  route and authored transition remain unqualified.
  The optional `exec jkx_controls.cfg` preset binds P to the native
  third-person toggle. JK2 gameplay retains its HUD and objectives in
  third person. Cinematics and private cameras still own their views.
  A Release fixture verified the loaded binding, an 80-unit change in
  camera origin, and visible HUD output against the same third-person
  pose with the HUD disabled. The native Kyle presentation exporter
  now reuses the converted retail Kyle mesh and walk clip, adds the
  gameplay locomotion and weapon clips, and resolves the retail
  right-hand attachment. A Release model fixture resolved 19 clips
  with the same 73-joint hierarchy. The opt-in `jkx_player_kyle`
  definition now uses the SDK player and its Bryar/E-11 inventory.
  A Release fixture reported idle, crouch, run and both firing poses
  and submitted the Kyle body and E-11 world models. The fixture
  expected walk but its run setting selected the retail run clip.
  Kyle selects the retail run and saber `BOTH_RUN2` gait and has native
  directional third-person crouch rolls. Armed humanoids select separate
  rifle-ready and relaxed poses. Locomotion parity remains open for
  matched retail movement and combat captures, including roll clearance
  and crouched firing.
  The [Outcast single-player parity audit](jkx-sp-parity.md) covers all 25
  retail missions offline. Animation export coverage and Kejim NPC runtime
  evidence are tracked separately from mission completion.
  The campaign driver requests `jk2-player-kyle` for both maps, and
  the converter verifies that the compiled Base destination uses the
  same player definition as Post. The older explicit Bryar and Bryar/E-11
  conversion options remain available. Both fresh retail maps compiled
  and submitted Kyle in Release after Post returned from its opening
  cinematic. The smoke matched the published engine, module and 12 map
  artifact hashes. The native spine adjustment now uses Raven's Motion
  joint during armed play. In a separate Release fixture, 36 degrees
  of pitch moved the right hand roughly six units with the player origin
  fixed. A neutral-pose save restored the same player and hand positions
  after walking away. A fixed-camera stencil-shadow fixture showed
  74,456 changed pixels with the player shadow enabled and no measured
  drift between the two disabled captures. The same probe on the
  retained-light Post spawn was nearly black. The campaign driver now
  accepts `--lighting raycast-all-live` for an 8-unit ray grid, 64-unit
  reference depth and authored surface lights in both maps. The option
  records its selection in the manifest and leaves the retained default
  available. Both retail maps compiled in this mode and all 12
  manifest hashes matched. Post exported 301 retained and 405 surface
  lights. Base exported 385 retained and 707 surface lights. Neither
  contained bake-only entities. The campaign driver now uses the first native
  compile to fit the surface projectors to their render areas, then recompiles
  the fitted map before baking a grid. Surface-projector ray spacing is
  measured from the emitting panel, and starts in solid or exterior BSP
  space are excluded from the receiver test. The refreshed retail maps fitted
  244 Post and 480 Base surface-light volumes to their native areas. Fresh
  grids baked all 14 areas in each map, with 2,336 valid Post probes and 2,840
  valid Base probes. At the fixed shuttle camera, the rebuilt Clang Release
  averaged 320 FPS and the isolated pre-port MSVC Release averaged 294 FPS
  over 903 renderer frames each at windowed 1080p with 8× MSAA, SMAA Medium,
  stencil shadows, and VSync and the frame cap off. These short samples
  cover a single view. The earlier retained-light shuttle and interior
  were too dark to verify Kyle's shadow. The interior camera also
  settled 1.3 units after the first capture. The last two frames had
  matching poses and no pixels above the shadow comparison threshold.
  Retail visual shadow quality and full mission traversal remain open.
  The JK2 reticle projects the nominal weapon ray through the rendered
  camera view. An isolated Release run verified distinct hit depths and
  screen positions, then hid the reticle through its off setting. The
  native `jk2-reticles` export reproduced the historical opacity of all
  nine retail variants across 9,216 interior pixel samples. Fresh
  campaign exports now generate those assets from retail input.
  The player E-11 export verified five retail view surfaces, the muzzle
  joint, all 15 authored hand poses and three firing and selection cues.
  A native fixture also verified separate materials and bounds spanning
  multiple meshes. The Release module builds the rifle controller.
  The campaign converter now opts into a native E-11 drop with the
  retail world mesh and pickup sound. In a sealed Release fixture, Kyle
  started with the Bryar, walked over a scripted guard-death drop,
  selected the E-11, and spent three energy on one primary and one
  alternate shot. A second Release fixture spent three energy over
  900 ms of primary input and eight over 550 ms of alternate input.
  Simultaneous input spent two energy, matching alternate priority.
  A save taken during primary cooldown restored the equipped E-11
  and its 286 energy after a later shot had reduced it to 285. Idle
  frames after restoration spent no energy, and a fresh press spent one.
  The save check selected the already collected rifle through the native
  script event to avoid the automated impulse sequence crossing the
  load boundary. The E-11 now uses the retail core, glow and front-flash
  images. The native flight representation uses the authored range
  midpoints for two beam layers and a sprite, with a 75 ms length ramp.
  The muzzle and flight lights use the same red hue. A sealed Release
  fixture submitted two beams, one sprite and both light handles during
  a shot and released them after impact. This check covers renderer
  submissions. Guard and player E-11 projectiles now share the retail
  flight profile. A fresh guard bundle export and Release fixture
  showed the two beams, sprite and flight light during native guard
  fire that damaged Kyle. Ceiling turrets now share the red E-11 bolt profile.
  The retail `misc_turret` fires `WP_BLASTER`; the mounted gun keeps its own
  amber profile. A Kejim Post Release capture confirmed the red shot and
  showed the barrel tracking after moving pitch into model space.
  The Kejim Post regression pass restored the generator force field, thin
  breakable grates, script-controlled electrical beams, weapon charge effects,
  and clearance notice timing. The background Release run verified the force
  field switching visually, Bryar charging, saber swings after `give all`,
  and DetPack placement and remote detonation. Projectors 6811 and 6829 on
  `textures/kejim/flatwhite` reproduced the green stair tint in isolation.
  Their neutral source ramps used RGB565, which adds green at low intensity.
  Loading generated JKX ramps as RGBA8 removed the tint at the matched view.
  The encounter compile retained the 706 lights from the wider test layout.
  A Release sound-voice check confirmed that the force-field switch stops
  the hum, plays the authored shutdown cue once, and restores the hum when
  the field is re-enabled. The converter now treats the activator flag
  independently of the retail speaker's loop flags.
  The post-alarm regression was reproduced from a copy of Quicksave2 at
  capture shot00038. Trigger 320 had been consumed and its six retail
  squad 18 actors were absent. Earlier squad 2, 3 and 8 trigger diagnostics
  established the baseline for the restored numbered encounters. The
  original capture and save are retained. A fresh Release diagnostic found
  four stormtroopers (323, 819, 827, 828), the key officer (193) and the
  mouse droid (322) after triggering 320. Some actors opened fire. Using
  the generator force-field switch twice toggled the field from visible
  to hidden and back. The diagnostic used a forced trigger. The matched
  retail route, difficulty variants, mouse path, and field save/load
  still need qualification. Ten staged collision, navigation, render
  geometry and grid files retained their original hashes.
  Native demo export read the recorded 30 and 60 FPS settings and emitted
  34 and 65 sequential images respectively in short captures. Native audio
  export and audio/video synchronization remain open. Save contract checks
  passed offline. Runtime Q4 save decoding and JKX restoration while an
  inserted task owns an actor still need verification.
  Keep shared dmap brush splitting, light filtering and baked-light owner
  handling under separate lighting regression coverage.
  The player-deployed trip mine and DetPack now export static models for
  native projectiles. The trip mine uses the retail 250-unit/s launch with
  gravity. A staged Release run in Kejim Post rendered the trip mine in
  flight and after sticking. Both the tripwire and proximity throws spent
  one mine and armed after impact.
  A follow-up mounted the deployed mine and emitter on the contact normal,
  matching retail `WP_Stick`. The tripwire uses the authored blue glow and
  narrow core with a constant profile across its length. Staged Release
  captures verified the mine orientation and beam on a wall and floor.
  Full encounter save/load, inverted turret tracking, retail electricity and
  break effects, and the remaining weapon presentation combinations still
  need qualification.
  In Release fixtures the mounted shot submitted two beams and a sprite
  and dealt 150 gate damage. The ceiling turret submitted two beams and
  damaged Kyle. Mounted guns use the original native projectile if the
  converted profile is absent. The Bryar now uses the retail core and
  glow images with a normal two-beam, one-sprite profile and an
  additional beam and sprite when the alternate shot charges beyond
  one energy. A fresh Release conversion submitted both profiles with
  flight lights and removed their handles after impact. The fixture
  preserved primary damage of 14 and charged damage of 42 while
  consuming one and three energy respectively. Matched visual captures
  and the remaining weapon bolt profiles remain open.
  The native offline ICARUS reader validates the retail 1.57 block format
  and reports literal script dependencies. Windows Release decoded all 177
  scripts under the two retail Kejim directories, totaling 3,044 blocks.
  The engine command resolved the literal crystals-up callback in the
  archive. `q3Convert icarus-map-info` walks the literal closure from
  archived map entity callbacks, with edge and missing-path diagnostics.
  Retail Post has 119 unique roots and 120 reachable scripts (2,726 blocks).
  Base has 76 roots and 79 reachable scripts (1,578 blocks). Neither walk
  reported missing or invalid scripts or unresolved RUN instructions.
  The Windows Release audit checks each script with the scene translator
  and its sound resolver. Post has 13 translatable and 107 blocked scripts.
  Base has 21 translatable and 58 blocked scripts. The audit lists supported scripts and
  their sample counts, reports the file, opcode and byte offset for each
  blocker, and writes no script or sample output. A supported script still
  needs its native entities and authored activation path to work in-game.
  The closure audit also resolves literal SOUND samples through the retail
  archives, trying WAV before MP3 after stripping the authored extension.
  Post resolved 124 of 125 references and Base resolved all 73. Across
  both closures, 192 references resolve to MP3 and five to WAV. Post's
  `code_sound` requests `switch2.wav` and resolves to the shipped MP3.
  The literal `sound/chars/st3/misc/30st3047.mp3` in `all_clear` remains
  unresolved. `q3Convert sound` now exports a named retail sample to an
  isolated native WAV, using the same archive lookup as the closure audit.
  The offline MP3 decoder is [minimp3](https://github.com/lieff/minimp3)
  under CC0-1.0, pinned at `ea99364f61c14656440e8d77e9c233ccf3124633`.
  Standalone `icarus-translate` exports the samples referenced by supported
  literal `CHAN_AUTO` and `CHAN_VOICE` commands. It emits SDK sound calls,
  with a native script wait based on the returned sample duration for
  `CHAN_VOICE`. Scene export with `jk2-runners` also packages these
  samples, sharing each resolved archive member across the scene and
  removing newly written samples if scene export fails. A fresh Windows
  Release conversion of retail Post exported four runners and deferred 56.
  Native `dmap shadowOpt 1` sealed the map. In the loaded scene,
  `trigger q3_runner_1451` activated the converted `run_code_sound`
  entity and `s_showStartSound` recorded one start of its exported
  switch sample. This developer-triggered check covers dispatch through
  the sound engine. Authored puzzle activation, audible mix, broadcast
  and attenuated channels, subtitles, and interruption-driven task
  completion remain open.
  `q3Convert icarus-translate` now emits native functions for straight-line
  literal USE and PRINT, and numeric or literal randomized WAIT. It rejects
  unsupported instructions before promoting output. Windows Release translated
  retail `scenario2` and `mousie1`, and reported an unsupported opcode
  in `crystals_down`. The canonical JKX module adds a single-player JK2 USE
  event that dispatches to entities with matching source aliases. The isolated
  Windows fixture compiles retail `scenario2` into a native map script and
  verifies activation of all three SDK receivers through the selected JKX DLL.
  Literal ICARUS REMOVE schedules native removal for every matching source
  target name, including case variants, and supports `self`. Actors are
  hidden and lose collision before delayed removal. World and player entities
  are protected. Dynamic `enemy` resolution remains open.
  Point `target_activate` and `target_deactivate` now export native gates
  that change whether source-named runners and relays accept future
  activations. This covers the entity relationship from Post's `act_valve`
  to `run_shoot_valves` once its callback is supported. Gates targeting
  other source classes and gate callbacks remain open.
  Native point counters with a target preserve the authored count and
  optional intermediate `target2`, then fire their main target once.
  This covers the target-driven form of Post's `st_death` counter.
  Counters can also start a supported translated use callback at zero,
  with or without a main target. The second retail `st_death` counter
  uses `jan_fight`, which still requires AFFECT translation. Reset cycles
  and the authored combat route remain open.
  Literal ICARUS `AFFECT … FLUSH` blocks can dispatch a translated body
  to a source-named entity and replace its prior translated AFFECT thread.
  Dynamic targets, INSERT, and interruption of other native or NPC tasks
  remain open. Post's retail `switch_sound` now translates and exports
  its nested sample. Native single-player AFFECT binds the retail `kyle`
  alias to the local player. Authored trigger activation of that cue and
  the NPC SET operations in `jan_fight` remain open.
  The input command `_use` carries a held-use bit in native user commands
  and can be bound with `bind e _use`. A native JK2 single-player trigger
  marked `jkx_require_use` checks the held bit on player touch. Scene
  export converts supported player-only `trigger_once` and
  `trigger_multiple` inline brush models to native trigger volumes with
  source aliases, timing, facing, held Use and translated use callbacks.
  Activation gates can toggle those volumes. NPC, fire-button, team,
  secondary-target and nonzero-origin variants remain deferred. The
  Windows Release exported 71 retail Post brush triggers and sealed the
  scene with `dmap shadowOpt 1`. All eight `switch_sound` volumes retained
  their compiled collision models and callbacks. At the fourth tripmine
  switch (`q3_trigger_304`), developer activation at yaw 90 was rejected
  and yaw 270 started the retail button cue once. The destination
  `tripmines_door4` names two complementary `func_usable` panels and a
  separate moving door. Scene export now handles simple named, zero-origin
  `func_usable` brushes with a native LWO, original convex collision and
  start-off visibility. They use the SDK static visibility/solidity toggle.
  Occupied-volume reactivation, scripted and animated variants, physical
  held-Use activation and retail panel appearance remain open. Simple
  zero-origin sliding `func_door` brushes now use the same asset path
  and the native binary mover, with travel measured from unpadded local
  collision bounds. An authored locked door uses the SDK's
  unlock-only first activation. Raven brush-model sound sets supply start,
  looping travel and endpoint cues for these doors. Opening, fully open and
  fully closed phases dispatch their corresponding Raven target names with
  the native mover activator. Complex flags, portal repair and retail route
  qualification remain open.
  Post lift entity 384 keeps its negative lip and native crusher behavior.
  The retail scene compiled with shadowOpt 1 and explicit activation in
  the Release build moved the lift down 636 units to its authored stop.
  The translator binds a local literal ICARUS task followed by an
  adjacent matching DO and WAIT to a native function on the caller
  thread. A standalone DO also admits a single voice cue without
  blocking the caller, as used before Jan walks onto the lift.
  Literal float DECLARE, SET, signed increments and FREE now share
  a case-sensitive, per-map variable store on the native world entity.
  The world dictionary participates in SDK saves. Retail base_alerted
  uses this float form. Literal IF/ELSE now tests a float GET against
  a literal, including the equality checks on base_alerted. An undeclared
  variable stops the translated sequence. Save/reload qualification,
  and general asynchronous joins remain open. The lift approach actor
  settings now map to SDK default behavior, walk/run, awareness,
  chase, ranged-fire and health controls. Default behavior releases
  the cinematic passive hold, and chase suppression leaves authored
  navgoal movement enabled.
  The retail enter_lift callback now translates all 18 emitted
  operations. A diagnostic invocation in retail Kejim Post routed Jan
  from her authored spawn to enter_lift_start. The final leg uses a
  bounded native step when AAS cannot route onto a stationary converted
  lift. Actor clearance and floor support are checked across the segment.
  The Release probe reached (723.8, -393.89, -7.75) and Jan enabled the
  lift via her authored NPC-only trigger. The authored autosave_1 target
  converts through the SDK checkpoint command. The boarding probe used
  an older compiled scene without that target and reported the absent
  block_platform alias. The JK2 converter now preserves the heavy-weapon
  filter and target on the breakable that invokes run_enter_lift. A Release
  fixture rejected ordinary damage and dispatched the callback once after
  repeated qualifying hits. A fresh retail Post export preserved the collision
  model, 1,000 health and callback on source entity 381. Native compilation
  with shadowOpt 1 produced the render and navigation files. An isolated
  Release run applied heavy damage through the diagnostic damage command.
  Jan reached (723.8, -393.89, -7.75), enabled the upper lift trigger and
  wrote Checkpoint0. The probe seeded base_alerted because startup entity
  124 was deferred. The block_platform alias
  is absent from the retail entity lump. Normal turret damage, startup
  activation and companion riding remain open.
  The retail Post export now emits the native mounted chair for source entity
  385 with its authored activation aliases and the seat recovered from the
  retail model. A Release room fixture verified Use mounting without a
  vehicle HUD. Retail progression, aiming, firing, damage and audio remain open.
  Converted animation stages now support per-entity frame selection alongside
  their automatic clock. The Release renderer fixture verified 75 manual
  stage evaluations across looping, frozen, one-shot and diffuse materials.
  The retail startup commands address gen_pipe (source usable 116), whose
  coolant stage uses a two-frame animMap. Converted usable brushes now retain
  script-only aliases and the authored end frame. The Release scene fixture
  reached a script-only usable through AFFECT, switched its shader to automatic
  mode and clamped the requested frame to its authored limit. Both retail
  generator callbacks translated. The retail campaign preparation now reports
  14 prepared runners and 70 deferred. Guard sight and hearing ranges,
  alert suppression and combat chatter now translate into native actor
  controls. The Release fixture checked the values on a native actor.
  Retail guard placement and combat still need validation. The native
  SET_FUNC_USABLE_VISIBLE event changes rendering while keeping collision.
  A Release fixture confirmed that the hidden brush still blocks a trace
  and can be shown again. SET_AIM now sets the SDK projectile spread for
  the affected actor. The Release fixture verified that Jan's authored aim
  value of 4 selects 4 degrees of spread. Retail shot behavior remains
  unverified. The Release fixture ran Kyle's authored SET_SKILL and SET_ARMOR
  conditions. It verified zero armor on fresh entry, 100 on easy, 50 on
  medium and preservation of 17 existing armor on hard. SET_FORCE_JUMP_LEVEL
  now selects the native jump height for ranks zero through three. The Release
  fixture confirmed a rank-two jump spends ten energy once and the authored
  zero reset restores ordinary takeoff speed. The SDK uses a fixed ballistic
  boost. Raven can extend ascent by holding jump. Rank and energy use the SDK
  save and level-transition paths, which still need live verification. Push
  and Pull now share that energy pool and affect visible native moveable
  props. The Release fixture verified blocked targets consume no energy,
  both impulse directions spend energy, and authored rank resets apply.
  The current input path uses impulses 54 and 55. Default binds, character
  and projectile interactions, and authored Force targets remain open.
  Force Speed and Heal now consume shared energy through native inputs
  56 and 57. The Release probe measured a higher peak player speed, a
  50-point activation cost, and healing ticks that stopped after the
  authored reset. Speed affects player movement while world clocks remain
  on SDK time. Force Grip now acquires eligible hostile native AI through
  held input and applies bounded, collision-checked lift and damage. The
  Release fixture confirmed rank-two lift, damage, shared energy use and
  release on the authored rank-zero reset while input remained held.
  Retail actor eligibility and save/transition behavior still need live
  checks. A focused Release probe verified that Mind Trick suppresses an
  eligible actor's targeting of Kyle and spends 20 energy. Lightning dealt
  damage, consumed shared energy and broke the trick. Both authored rank-zero
  resets applied. Retail eligibility, audiovisual effects and save/transition
  checks remain open. Kejim Post's complete retail startup script now
  translates after adding the authored zero-rank saber throw and defense
  resets. A Release fixture verified both resets and rejection of positive
  ranks. Kejim Base's coolant_power SET_ENDFRAME now updates the usable's
  stored frame limit. A Release scene fixture verified that a subsequent
  frame request clamps to the new limit. The converter now emits scripted
  brush movers and reference tags for position-only ICARUS MOVE commands.
  A Release fixture verified intermediate movement, arrival and missing-tag
  rejection. Retail Base startup now translates all 83 instructions.
  The converter restores the original Kejim objective text and clearance
  pictures, and maps objective show, hide, success and clearing to the
  native panel. Save and transition data retain objective IDs, visibility
  and completion even while an entry is hidden. Tab and M open the panel.
  JK2 scene conversion pairs scripted audio with the retail caption package.
  Kejim Post's refresh includes the intercepted Fyyar transmission and uses
  the existing Subtitles setting.
  The isolated Release Base map ran startup from its authored spawn.
  Both bridges reached their authored destinations, coolant_power reached
  frame limit 7 and the resulting save contained the three localized
  Base objectives. Startup reported unresolved generator models and
  the nextmouse NPC spawn. Animated script-named brush models now export
  as frame receivers, covering the previously missing gen_pipes brush.
  Post also launched and saved from its authored spawn in Release. Its
  startup log reported missing Jan, two guards, the cinematic relay and
  gen_pipe. The latter has 20 render surfaces and zero collision brushes.
  The exporter now preserves render-only frame receivers as non-solid
  entities, without a generated clip model. A fresh Post export with Jan's
  converted mesh and clips verified the authored aim update and the
  non-solid generator pipe's initial frame in a Release map.
  The opening emplaced gun was present and inactive as authored. The
  process originally failed with Windows heap corruption during map
  shutdown. The Windows Clang build dispatched seat-array deletion to a
  scalar deleting destructor. Single-player seats are now non-polymorphic
  values, and the same Release map exited cleanly with the chair present.
  The mounted JK2 player now drives the camera and turret swivel from the
  same rate-limited aim. An isolated Release fixture verified Use mounting,
  a fixed pedestal under movement input, the downward pitch limit, and
  jump exit. Camera and muzzle samples agreed within one simulation tick
  while turning. The converter now exports the seat and both authored muzzle
  transforms as joint-local data. The native vehicle weapon alternates
  projectiles between those muzzles with finite ammunition. An isolated
  Release fixture left the heavy gate at 100 health after six hits, fired
  its callback once on hit seven, and blocked the eighth shot with no ammo.
  Driver health stayed at 100. Retail-route and firing-effect validation
  remain open.
  Raven's bare polygonOffset now maps to native decal depth bias without
  changing stage blending. The Release material fixture verified the bias
  is written for the decal and does not carry into the next material.
  The guards and cinematic
  relay still do not resolve. The cinematic's 74 blocks and 17 nested
  scopes fit the revised bounded translator. The Release translator
  accepted 128 blocks and 24 nested scopes and rejected one above
  each limit. SET_LOOK_TARGET now maps source aliases and clear tokens to
  the native AI gaze target. A Release Post probe exercised the native
  event on Jan and verified rejection of missing and self targets.
  SET_ANIM_BOTH now plays a named full-body clip on a configured native
  AI actor and waits for its scripted completion. A Release fixture
  played the 10-frame retail BOTH_COCKPIT_TALKR1START clip and rejected
  a missing clip. The opening cinematic's indefinite full-body hold
  retains the final pose until another clip replaces it. The Release
  fixture verified a stable head joint and a subsequent clip completion.
  Camera disable now restores the player's view through the SDK. The
  translator maps explicit RGBA fade endpoints to native fades and rejects
  invalid channels. A Release fixture used commands from the retail skip
  script and verified the camera-to-player view transition. The retail
  translator now runs the single-clip DO and immediate indefinite hold
  pattern on a separate native script thread. A Release fixture verified
  that the caller continued during playback and the final pose held.
  The translator combines adjacent instantaneous MOVE and PAN commands
  that reference the same tag into a native camera cut, in either order.
  Exported camera tags face their source focus entities. A Release
  fixture verified both command orders and the resulting view origin
  and yaw. Authored zoom now uses native FOV interpolation and survives
  tagged cuts. A Release fixture verified 70-degree FOV at both tags
  and a fresh 90-degree view after returning to the player.
  Detached voice-only tasks now retain their playback deadline in the
  native script frame. A Release fixture verified that early WAIT joins
  consume the remaining playback time and late joins return immediately.
  SET_LOOPSOUND now exports its retail sample through the existing sound
  resolver and starts or clears the actor's ambient channel. A Release
  fixture saw a 200 ms sample still playing after one second and verified
  that clearing it left dialogue playing. SET_ANIM_UPPER now uses the
  native torso channel on split-channel actors. The Release fixture played
  the retail left-turn clip and verified that the head moved while the
  pelvis held its pose. Timed camera moves now linearly interpolate to
  authored tags while leaving orientation and zoom intact. A Release fixture
  ran the retail 20-second move, verified the caller continued immediately,
  and sampled the camera in transit and at the destination. Retail translation
  now handles detached DO HOLOSTART (byte 4147). An isolated Release fixture
  verified the parent continued immediately, the cue played first and the
  ambient loop began after it ended. Detached single-clip tasks such as
  CONSOLE1 now start in a native thread. An isolated Release fixture used
  the retail cockpit clip and confirmed caller continuation, actor motion
  and clip completion. The delayed CONSOLE1 wait now joins the native
  animation thread. The Release fixture verified that the actor was still
  moving before the join returned and that the clip had completed afterward.
  SET_MORELIGHT now drives opt-in actor materials with an additive fill that
  approximates Raven's extra ambient contribution. A Release fixture used
  retail Jan's instruction and verified actor isolation and clearing the fill.
  SET_WEAPON WP_NONE removes marked weapon attachments and blocks native
  ranged attacks independently of SET_DONTFIRE. The Release fixture verified
  a 20-point armed hit, retention of the utility attachment, and no damage
  from the same shot after disarm. The standalone translator now shares the
  scene export's 256-cue limit and bounds aggregate audio output and work.
  The Release fixture exported the retail cockpit loop byte for byte as cue
  17 and rejected 257 cues without leaving partial files.
  The skip script's AFFECT INSERT can clear the addressed ambient channel
  without replacing its running callback. A Release fixture used the retail
  INSERT bytes, verified the voice stopped while a pending armor update still
  ran, and rejected INSERT blocks that try to start a new loop.
  Native skip registration now resolves the authored cleanup runner and
  cancels only threads owned by the active tagged-camera cinematic. The
  Release fixture restored an armed callback and then restored its pending
  cleanup without replaying it. An unrelated thread continued normally.
  The full retail cleanup script translates. The native bridge camera entry
  applies the authored fade and 75° lens before activating its tagged shot.
  The Release fixture verified the lens on the activation tick, preservation
  across a cut, restoration of the player view and one scoped automatic skip.
  All 306 translated instructions of the retail opening now emit native
  script. A split-channel Jan model now accepts both full-body and upper-body
  playback. The Release fixture verified leg movement during a full-body clip,
  a held final leg pose, and upper-body motion without changing that pose.
  The bridge actor exporter packages both retail skins and all 25 required
  cockpit clips. It publishes the shared declaration only after the assets
  are present. The Release fixture spawned both generated actors and played
  Jan's console clip and Kyle's upper-body clip. Post conversion now binds
  both cockpit actors from their authored aliases, positions and yaw when the
  shared asset bundle is available. Gameplay Jan retains her own spawn path.
  The converter exports the four cockpit focus markers as hidden, nonsolid
  entities with their authored target aliases and origins. A native map
  fixture covers the marker serialization. The two cockpit loops export as
  native positional speakers with their original samples, origins and cleanup
  aliases. The first loop's randomized callback is reported as deferred.
  A Release conversion of retail Post verified both actor aliases and authored
  positions, then compiled the resulting map with `shadowOpt 1` without a
  leak. A quiet runtime probe reached the player spawn and executed skip
  cleanup. That export preceded the speaker bindings. The skip runner reached
  its `run_start_level` use, but the converter had deferred that runner at
  `SET_LOCKYAW "off"`. The startup script also reported unresolved `st_guard1`
  and `st_guard2` actors. The converter now exports the six hologram panels as
  non-solid scripted movers and binds their three additive looping materials.
  A Release converter probe verified byte-identical retail RoQ dependencies
  and successful native material loading. A fresh retail scene verified all
  six movers, both speakers and all four focus markers. It compiled without
  a leak and reached the authored bridge camera in the normal opening path.
  The handoff script passed the former yaw failure and was then deferred on
  `CHAN_VOICE_ATTEN` at byte 267. The translator now lowers that channel with
  the original cue and task duration, using native spatial falloff between
  Raven's distance endpoints. The native fixture covers the timed join, and
  a fresh retail export advanced to Jan's `SET_LEADER NULL` at byte 539.
  The two shuttle guards now have a native skeletal asset export and map
  bindings for their authored aliases. Both spawned as native AI in the quiet
  retail replay after the missing view-pitch lookup was fixed. That probe used
  no AAS. Patrol, combat, and the authored anger and death callbacks remain
  open. The Release converter also exported Jan's three retail crouch clips.
  A native translation fixture verifies that a named navigation task starts
  at `DO`, permits intervening actions, and waits for native completion at
  `WAIT` without launching the movement a second time.
  The retail Post handoff translated all 57 instructions, compiled with
  `aas32`, and reached player control. A timed AI probe showed Jan moving to
  cover and reporting `MOVE_STATUS_DONE`. Both guards entered scripted
  movement but stayed at their spawn positions. Their exported walk/run
  clips now use the retail StormTrooper definition's 55/200 unit speeds.
  After regenerating those two clips in the isolated profile, both guards
  reported `MOVE_STATUS_DONE` within the SDK arrival tolerance of their
  final return waypoints. Jan still reached cover in the same replay.
  The combat transition, normal cinematic completion and save/load during
  active patrol remain open.
  A focused Release probe invoked Jan's authored follow commands after the
  cover move. She followed Kyle from 365 to 46 units away. The converter
  also translates authored enemy assignment and clearing through native AI.
  Retail export verifies both guards' anger and death callbacks and their
  shared encounter runner. A focused Release fixture verified that a guard's
  authored firing clip launches a native E-11 projectile that damages Kyle
  after travel. The projectile uses SDK visuals with retail normal-difficulty
  speed and damage. The guard bundle now exports the retail E-11 mesh and
  attaches it at the authored hand tag. A Release fixture confirmed the
  attachment spawned during firing and disappeared on disarm. In-game grip
  alignment remains open. A focused Release probe resolved the retail guard
  pain and death cues, played an authored fall and held its final frame with
  the rifle removed. Ragdoll handoff remains open. In an isolated
  retail Post probe, a scripted enemy assignment seeded guard aggression.
  The authored callback removed the patrol runner, both guards targeted
  Kyle, and Jan acquired him as leader with the expected 266-unit outer
  follow range. Natural player-triggered combat remains unqualified.
  An extended normal opening replay returned to first person and Jan reached
  cover. The source cleanup alias `run_cinematic_skip1` logged an empty match
  before the handoff continued.
  For Base, the native converter exported the first security officer, panel,
  key, and their retail cues. The panel and key use native static meshes. The
  officer drops a persistent pickup as an SDK approximation of corpse
  looting. The native fixture covers the source binding. A Release interaction
  fixture verified E gating, one drop, save/reload, native pickup, consumption,
  and one-shot unlock. The retail ambush and remaining Base encounter stay open.
  Base keys 2–4 preserve distinct inventory identities and their authored
  activation gates. The second and third officers enter play on their source
  aliases and use native death drops. The fourth key uses a pickup released by
  the explosion alias at the corpse location. Retail conversion and offline
  gates passed. An isolated Release diagnostic verified all three were gated
  at map start and released through the authored aliases. It activated those
  aliases directly. The converter binds the key 2 and 3 officers' original
  spawn scripts when their retail gates wake them. The key 3 script retains
  its authored two-second delay before targeting Kyle. An isolated Release
  diagnostic woke the officers through their aliases and verified key 3's
  pending enemy assignment resumed after save/load. Normal-route acquisition
  and consumption, corpse presentation and the upstream machine sequence
  remain open.
  The crystal mover preserves its retail collision bounds and both authored
  movement tags in the native map fixture. The Release translator decoded
  `machine2` and emitted both parameter-selected moves. The retail model now
  exports with its premultiplied containment glass and additive overlay.
  Native ambient shading approximates Raven's vertex lighting on that stage.
  A Release retail-map diagnostic activated `machine2` directly and verified
  both authored endpoint positions. Normal interaction, beam effects and
  machine-break progression remain open.
  Fixed-endpoint Raven beam groups now export as native pulsed beams with
  the retail core texture. A Release fixture verified damage, deactivation
  and resumed pulses after loading an enabled save. The retail group count
  and machine interaction are pending. Moving endpoints, glow and impact
  effects remain outside this fixed-beam slice.
  A Release fixture for the ambush's held-fire command verified native
  projectile damage without enemy acquisition and confirmed that firing stops
  on release. Movement-facing translation is covered offline. The authored
  Base ambush now exports all three retail actors and the crouched guard's
  starting pose using converted Stormtrooper clips. The retail conversion
  compiled with unique script aliases for all three guards. Base's first
  ambush pane now exports through the native breakable path with its solid
  hull, one-hit clearance and authored break cue. A Release diagnostic hit
  the solid pane with a native projectile, traced through the cleared opening,
  and confirmed it stayed cleared after save/load. Shards remain open.
  The converter translates the crouched guard's five-instruction spawn callback
  to native SDK script. The Release retail-map diagnostic confirmed the
  callback ran at spawn and set no-flee, ignore-alerts, no-combat-talk and
  no-chase state. The offline translation fixture also passed.
  The native tripmine fixture verified mounting, projectile-only collision,
  arming and a crossing detonation after save/load. The converter exports Base
  `trip1` with its retail model and cues, and uses a native approximation for
  its beam and flash. An isolated Release run mounted retail `trip1` and
  confirmed that the authored `lab_enemies` relay created its native beam.
  The diagnostic activated the relay directly. Native watch targets preserve
  identity across save/load. With `trip1` present, the retail converter bound
  the first officer and two standing guards to their original watch callback.
  A Release retail-map diagnostic confirmed all three actors acquired the
  same mine and set all four behavior flags. A separate Release fixture
  confirmed the detonation starts the retail explosion cue once and its
  native flash survives mine removal. Full encounter playback remains open.
  Flagless JK2 brush triggers preserve player and NPC touch eligibility,
  optional actor aliases and one-shot dispatch. The native export fixture
  covers the Base cinematic entrance trigger. Its downstream cinematic
  runners and gameplay replay remain open.
  Literal ICARUS `RUN` links canonical archive dependencies within bounded
  depth, count and work limits. Missing or cyclic dependencies publish no
  callback. A Release fixture loaded a child from a PK3 and verified that
  its wait completes before the parent resumes on the same owner. The
  retail final cinematics now pass loop structure validation. Bounded literal
  loops yield between iterations, and persistent loops require an affected
  entity owner. The Release translator emitted both retail skip scripts.
  The native torso-only hold retains the upper pose without cancelling
  scripted movement. A Release fixture confirmed the held hand pose, continued
  movement after a torso hold, and replacement by a new upper animation.
  A Release camera fixture verified group-center aim, the authored Z offset,
  retargeting after subject movement and clearing on a cut. The SDK rejected
  a save during the active cinematic. Retail tracking and motion inputs are
  documented in [Kejim Base cinematic motion references](jkx-base-cinematic-motion-reference.md).
  The native camera-track fixture reproduced the retail corner offset, moved
  at approximately four units per second, followed a moving aim subject, and
  stopped within the authored 16-unit arrival radius. The fixture uses an
  isolated test room.
  The full cinematics and their runtime presentation remain open.
  A Release conversion of retail Base exported 10 `lasers_good` and 11
  `lasers_bad` fixed beams. A diagnostic placed the player at the two authored
  crystal switches and used the normal Use input at each. Key 4 began hidden,
  the first switch moved the crystal out, and the second released key 4 through
  `machine_break`. This checks the switch sequence without qualifying the walking
  route. Missing workers, effect targets and moving-beam aliases still produce
  diagnostics during the sequence.
  The native moving-beam fixture checked eased movement, beam damage at the
  moving endpoint, breakable collision removal on a departure target, safe
  handling of a removed endpoint and save/load without replaying that target.
  Base's five trigger-only laser breakables export as solid, weapon-immune
  brushes. The retail diagnostic hit each brush before and after arming the
  machine. The second normal Use input moved both authored trains, released
  key 4 and cleared a previously blocked trace through each of the five
  brushes. The diagnostic placed Kyle at the switches directly.
  The authored `shakey` callback plays a nonblocking 400 ms view impulse.
  A Release fixture observed the effect in gameplay and on a tagged camera,
  with the underlying pose and field of view unchanged in both cases.
  A Release diagnostic in retail Base placed Kyle at the mouse station and
  used the normal controls to take over the spawned droid, drive it through
  trigger 645, open door 241 and return to Kyle with jump. The station was
  reached by diagnostic teleport, so this covers the puzzle interaction and
  door wiring within the retail map. The cyclical `mousezaps` electricity and
  sound remain deferred. Their authored targets do not deal damage or control
  the station or door.
  A separate sealed fixture checked rejection of player contact, droid wall
  collision, save/load in remote view, and one replacement after lethal damage.
  The five Base coolant volumes share the authored `c_hurt` alias. A Release
  fixture verified three health damage per tick, the one-second cooldown,
  relay deactivation and reactivation, and removal on shutdown.
  The four Base elevator runners translate their authored zero-angle moves.
  A retail Release diagnostic boarded the coolant elevator at a clear point
  in the upper touch volume and carried Kyle down 216 units and back. The
  measured descent took 2.99 seconds against the authored 2 seconds. Timing,
  the other three rides, and normal-route qualification remain open.
  In the retail coolant passage, a Release diagnostic used the authored switch
  and moved both native door halves 48 units in opposite directions. The closed
  and open indicators swapped and the doors stayed open. A second diagnostic
  placed Kyle at the switch, then used ordinary movement around the alcove
  and through the opened doorway. The full campaign route remains open.
  The danger-room export binds the three scenario runners and 90 floor movers
  to their source parameters. Native fixtures cover the generated bindings.
  A retail Release diagnostic reached each switch by teleport and used the
  normal interaction command. All 90 blocks reached the authored heights in
  each preset, and a native trace hit a moved block in each configuration.
  A separate isolated Release save captured preset 1 in motion. After reload,
  the sampled block continued moving, the switch stayed consumed, and all 90
  blocks reached their intended positions. A second retail Release check used
  all three switches and observed 0, 4, and 6 open shutters respectively. Each
  open shutter traveled 56 units in its authored direction. The ceiling turret
  runtime and converter bindings are in place. An isolated Release room
  verified that the turret waits and holds fire behind a wall, deals damage
  when the bolt clears the wall, stops launching when disabled, and resumes
  its saved wind-up after reload. One bolt already in flight landed after
  disabling. On the combined retail Base export, all ten turrets matched their
  authored activation states after each of the three switches. The same check
  confirmed the shutter endpoints and all 90 floor positions. Retail combat
  and normal-route progression remain open.
  Kejim Base's separate passage turrets (source 631 and 634) also use the
  native ceiling turret. The retail BSP gives them an 825-unit radius,
  opposing headings and the `turret2` alias. Both start disabled and receive
  activation through the existing one-second `td2` relay. The native export
  fixture checks the alias, range, orientation and disabled state. A Release
  export verified both rows and relay 72 against the retail Base scene, and
  `dmap noAAS shadowOpt 1` compiled it without leaks. In the isolated map,
  diagnostic activation of relay 72 left both turrets off at 0.4 seconds
  and enabled both by 1.2 seconds. A second Release check reused the compiled
  scene, placed Kyle just west of trigger 254, then walked him east from
  X=-2344 to X=-2294.5 at Y=-2048. Both turrets were still off on entry and
  subsequently enabled through the authored trigger and relay without a
  developer activation. Neither fired from that pose. A Release combat
  diagnostic repeated the trigger approach and positioned Kyle in the two
  opened firing lanes at (-2496, -2056, 4.4) and (-2496, -1528, 4.4).
  Turrets 631 and 634 fired five bolts each at their respective positions.
  Kyle took five points per hit, dropping from 100 to 75 and then 50 health.
  The diagnostic used position commands between lanes. The full approach
  from mission spawn and a continuous fight through the passage remain open.
  A later Release run started at the authored Base spawn with 100 health
  and the native starting blaster. Ordinary forward input crossed the
  ambush trigger and reached X 215.8 without repositioning or inventory
  grants. The scripted encounter broke the pane in a no-fire run. In a
  separate run, automated aim and blaster input killed guards 230 and 1003
  while Kyle retained 99 health. The straight walk through the broken
  pane stopped at Y 736.25. A standing-hull trace hit the world at that
  same boundary, which aligns with the retail sill at Y 720. The pane
  was hidden and the trace did not hit its entity. The traversal and
  first keyed gate remain unqualified.
  After diagnostic pane removal, a centered standing hull at X 216
  cleared the sill with its feet at Z 8.5. The same sweep still hit the
  side wedges at X 210 and X 220, requiring test heights of Z 24 and Z 18,
  respectively. Crouching produced the same first contacts. One jump
  under fire reached Z 30.75 and got Kyle to Y 714.13, but follow-up fire
  pushed him back to Y 719.25. The run-input attempt also failed to clear
  the sill. A later run killed both nearby guards and saved at the
  opening. Restoring that isolated save put Kyle at X 216, Y 727.75
  with 2 health, both guards dead, and the pane still broken. Normal
  forward run input took him to Y 637.74 with the same health and no
  repositioning. This verifies the crossing across a save/load boundary.
  The uninterrupted combat route and first keyed gate remain open.
  In that compiled scene's map source, officer 229 at (132, 148, 0) drops
  the key used by panel 228 at (64, 80, 40). The panel targets `keydoor1`,
  bound to locked mover 315. The retail gate check needs to cover defeating
  the officer, picking up the key, using the panel and walking through the
  unlocked mover from the south side of the pane.
  A follow-up Release probe reused the existing compiled scene and restored
  the isolated checkpoint with its original diagnostic script. Normal run
  input crossed the pane from (216, 727.75, 0.25) to (216, 635.8, 0.25),
  with health dropping from 14 to 2. Continuing south ended at
  (233.21, 588.51, 26.45) with −10 health, before reaching the officer or
  panel. The process then exited with `OPENQ4_ABORT` (`0xE0000003`); the log
  did not identify the cause. An earlier attempt with a different observer
  restarted at spawn after the script checksum changed and is excluded.
  A follow-up cleared synthetic input at −10 health, waited 120 frames, and
  recorded the dead player at (224.56, 624.16, 11.02) before quitting. The
  Release process exited normally. This verifies that the dead-player update
  and delayed shutdown can complete in the restored scene. The immediate
  quit abort remains unexplained and the key gate remains unqualified.
  A subsequent cover-fire probe returned the same abort code during save
  loading, before the first input or pose sample. The last log messages were
  collision models loaded during restore. A debugger replay exceeded its
  120-second timeout during startup and restore and yielded no stack.
  Keep save loading and delayed shutdown as separate reproduction cases.
  With the debugger's debug heap disabled, the save restore completed and a
  first-chance C++ exception was captured during level finalization. The
  stack enters Intel's OpenGL driver (`igxe2hpgicd64`, Arc B580 driver
  `32.0.101.9150`) from the renderer upload-fence retirement path. A separate
  Release run with `r_rendererUploadPersistent 0` confirmed `map-range` with
  `sync=no`, restored the same checkpoint, and exited cleanly after combat.
  Kyle still died before the key gate. This is one successful workaround
  trial and leaves the other aborts unattributed.
  The Windows Arc B580 driver rule from `3f5b6853f` automatically selected
  `map-range` with `sync=no` while persistent uploads were requested. The
  first Release run hit host memory pressure during image loading. With the
  workspace clangd instance stopped, the retry restored the original pose
  and 14 health, passed the renderer compatibility self-test (five fallback
  cases and 19 driver cases), and quit normally. The preserved install was
  kept separate from the Release renderer tested in `builddir`.
  With that renderer, a fresh full-health spawn reached the pane at
  (215.76, 739.57, 0.25) and killed the two nearest guards using ordinary
  blaster input. The remaining crouched guard was still alive. Under fire,
  Kyle drifted east of the clear center line and ended at Y 736.25 with 26
  health. A separate diagnostic used the Outcast step height (18 units
  instead of the SDK default 16) and again stopped at Y 736.25, this time
  with 14 health. Combat varied between runs, so the trials establish only
  that the step-height override alone did not clear the sill. Both runs
  exited normally. The route and the keyed gate remain unqualified.
  After diagnostically breaking the pane, 60 swept-hull traces tested 40-,
  64- and 77-unit heights at 20 shared X/Z poses. Every pose had identical
  first contact at all three heights. A separate fresh-spawn run fired at
  the pane from (215.76, 739.57, 0.25) and immediately used normal run-jump
  input. Kyle crossed to (216, 692.25, 0.25) with 100 health, with no
  teleport or inventory grant. A subsequent exchange left him alive at
  40 health with all three guards still active. This qualifies the pane
  crossing from spawn; the remaining combat and keyed gate stay open.
  In a follow-up from spawn, shooting guards 230 and 1003 after the jump
  killed both, but Kyle fell from 100 to 3 health before advancing and died
  with guard 1002 still active. Defeating the first two from the north side
  left Kyle at 62 health, but the short recentering input moved him only
  from X 220.53 to 219.99. He hit the sill again at Y 736.25. Neither attempt
  used relocation, a health grant or a difficulty override.
  Outcast's guard blaster defers knockback until death. An isolated diagnostic
  suppressed the SDK guard bolt's live-hit knockback and impulse without
  changing damage. Kyle killed the two nearest guards, stayed centered at
  X 215.76 under fire, and jumped to Y 651.18 with 37 health. The third guard
  remained active. The converter now opts guard bolts into a native policy
  that defers player impact impulse until a lethal hit and preserves ordinary
  impacts on corpses and props. A rebuilt Release converter emitted the new
  policy and the same 12 damage from the retail guard bundle. With the matching
  native game module, Kyle defeated the two nearest guards, stayed at X 215.76
  as health fell from 85 to 49, and jumped to (216, 651.18, 0.25) with 49 health.
  He reached Y 642.63 with 37 health and the process quit normally. This
  verifies live-hit behavior in the retail scene. Lethal and corpse impulse
  behavior and the remaining guard and keyed gate still need runtime checks.
  A follow-up continued south from the pane to Y 552.25, then strafed west
  from X 216 to X 151.73. From that turn, ordinary blaster input killed guard
  1002. All three guards were defeated and Kyle had 38 health. A second
  uninterrupted run repeated that route, advanced to Y 287.92, and killed
  security officer 229 with ordinary blaster input. Kyle survived at 1
  health and reached the panel at (88.25, 84.4, 0.25). The door remained
  locked after Use. The probe did not establish that Kyle collected the
  dropped key, so the panel and door traversal remain unqualified.
  The next fresh run killed the same officer and saved the isolated test
  checkpoint before pickup. The key was visible at (132, 148, 0.25) after
  restore. Running over it hid the pickup at the expected contact point.
  Kyle then approached (88.25, 92.52, 0.25), aimed before pressing Use, and
  unlocked mover 315, changing its native lock state from 2 to 0. This
  verifies pickup and panel use across the checkpoint without granting a
  key or activating the panel directly. Walking through the door and an
  uninterrupted spawn-to-door route remain open.
  The next Release run completed that route from a fresh spawn without a
  reload. Kyle defeated all three corridor guards and officer 229, collected
  the dropped key, and used panel 228 with 26 health. Mover 315 changed from
  locked and closed to unlocked and open. Normal run input crossed its
  Y 24–40 doorway from (103.87, 92.52, 0.25) to (106.42, −64.67, 0.25),
  with health unchanged. This verifies the first keyed gate from the authored
  spawn. The remainder of Kejim Base and the continuous two-map route
  remain unqualified.
  Beyond the gate, retail runner 561 (`turret1_off`) targets the ceiling
  turret at (64, −688, 128). The retail entity is source 301, starts enabled,
  and uses an 825-unit radius. The converter now binds it to the existing
  native ceiling-turret class with alias `turret1`. A Release retail export
  verified the source identity, position, yaw, radius and enabled state and
  compiled with `shadowOpt 1` and `noAAS` without a leak. Diagnostic placement
  at (−72, −256, 0.25) followed by ordinary Use fired the authored switch
  trigger and turned the turret off. At (64, −760, −51.5) the turret recorded
  zero shots both before and after the switch. This verifies the switch
  binding. Active fire and normal traversal still need qualification.
  A follow-up opened the authored `td1` relay diagnostically and placed Kyle
  in the north lane at (64, −614, 0.36). The turret fired eight shots and
  Kyle's health fell from 100 to 60 with god mode off. Ordinary Use on the
  authored switch disabled the turret, and its shot count stayed at eight.
  This verifies native firing, damage, and switch behavior. The relay and
  lane were reached by diagnostic commands, so normal traversal stays open.
  A navigation-only Release pass generated all five AAS variants for the
  rebuilt scene. Two fresh-spawn runs then cleared the keyed door and showed
  that its opening also opened the authored `td1` doors. The direct route
  stopped on the east face of the switch wall at (−7.75, −265.26, 0.25).
  A north-side attempt drifted back to the same side and reached
  (1.38, −265.87, 0.25). Neither reached the Use trigger on the west face.
  The direct run also confirmed that the live turret fires on this approach.
  An offline brush scan found the raised switch-side floor at Z 32. The
  earlier switch diagnostic put Kyle below that floor and proves the callback
  only. The same scan found a candidate main corridor near X 104 to Y −616.
  A fresh Release run entered that corridor from the keyed door with 1 health
  and died from a single turret shot near (126.83, −398.86, 9.21). The route
  to the switch and survival through the main corridor remain open.
  JK2 single-player now uses Outcast's 32-unit-wide rectangular player
  hull, 64 units tall when standing and 40 while crouched. The matching
  eye heights are 60 and 36 units from the feet. A Release fixture used
  normal movement to cross a 70-unit lintel standing, stop at a 52-unit
  ceiling, and pass underneath while crouched. Releasing crouch kept the
  40-unit hull until Kyle cleared the ceiling, then restored the 64-unit
  hull. The retail route has yet to be rerun with these bounds.
  Firing while advancing from the keyed door left the turret at full health
  and Kyle died near Y −530. From a verified clear lane at (64, −614, 0.36),
  ordinary blaster fire reduced turret health from 100 to 60. A body-mask
  trace hit the turret while the render-model mask did not, but the player
  weapon already hit it, so the collision flags were left alone. Continuing
  south stopped at Y −623.75 by the raised `td1` shutters. Their source
  panels occupy Z 64–128 and differ from the full-height `sec1` passage
  door farther west. The open shutters alone do not verify a player route.
  The retail walkthrough points to a left turn into the coolant section
  after the turret room. Retail BSP door 316 at (416, −576, 68) binds
  `coolant_enemies`. An offline standing-hull scan found a candidate route
  south to Y −576 and then east to this door. The first fresh-spawn attempt
  died in the officer fight, so it did not exercise the coolant entrance.
  See the [retail Kejim walkthrough](https://www.tweaktown.com/gaming/1803/jedi_outcast_walkthrough_kejim/index.html).
  In a focused Release check at medium difficulty, Kyle started at
  (264, −576, 0.36) with door 316 closed and the sampled enemies absent.
  Normal run input opened the door, spawned all four guards and sentry 224,
  and crossed to (536.01, −576, 0.25). Health fell to 88 after settling.
  This qualifies the local entrance and encounter activation after diagnostic
  placement. The source audit also found that the glass behind the coolant
  shutter, entity 296 and BSP model 115, was missing. The converter now
  exports it through the native breakable-glass path after checking its
  authored bounds, brush count and material. A Release retail export
  compiled without leaks and retained both this window and the opening pane.
  From diagnostic placement, ordinary Use opened shutter 300. A collision
  trace then hit pane 296. Blaster fire broke the pane, and the same trace
  passed through. Normal traversal into the chamber remains unverified.
  The generalized plain-glass rule passed a Release fixture that exported a
  valid pane and deferred an invincible pane and a world-model reference.
  Independent retail BSP inspection matched the Release scene output for
  all eight plain Kejim Base panes and all thirteen plain Kejim Post panes.
  That pass deferred five Base and thirteen Post glass entities with other
  materials or behavior. The four invincible Base panes named `tube_glass`
  now use zero damageable health and retain their native script target.
  Runner 263 already dispatches the authored break through that alias.
  A Release export verified all four pane bindings and compiled without a
  leak. From diagnostic positions, the first pane remained visible and solid
  after blaster fire. The power switch alone left the panes intact. After
  ordinary Use on the raise switch, the first two power settings still left
  the panes intact and the third broke all four through runner 263. Its
  `tube_level*`, `sound_level*` and `tubes_explode` targets still reported
  empty matches. The presentation and normal approach remain unqualified.
  Retail speakers 56 and 1618 now export as local, initially silent loops
  under `sound_level1` and `sound_level2`. The BSP has no speaker bound to
  `sound_level3`, although the retail archive contains a similarly named
  sample. A Release fixture exported both retail records and samples with
  their authored origins and aliases. The synthetic room relocated the
  speakers for playback. Neither loop started on load. Activating level 1
  started only its loop, the level 2 sequence stopped level 1 and started
  level 2, and the next activation restarted level 1.
  Export `q3Convert jk2-base-tube-effects <retail base directory>` before
  converting Base to bind all twelve `tube_level*` runners. A Release
  conversion fixture checked the three native declarations and preserved
  each source ID, origin, alias and initially off looping state. Native
  lines and flares approximate Raven's wave animation. Each effect now has
  its own declaration file so all four effects resolve after a fresh launch.
  The converter also binds the two `tubes_explode` emitters (1627 and 1628)
  to the original `t362` and `t363` aim points. A Release gameplay fixture
  verified both axes and four starts in two pairs 208 ms apart, with no
  early stop or free. The native sparks share the stage flare image and
  omit Raven's particle bounce. A Release diagnostic reused the compiled
  retail chamber and temporarily added the sixteen generated point entities
  at their authored positions. Normal Use after diagnostic placement raised
  the assembly and advanced the three power stages. Each stage started
  and stopped its four loops in order, and the two authored sound loops
  followed their respective stages. All four panes remained visible through
  the second press and broke after the third. Both spark pairs started,
  208 ms apart. The only unmatched power-script target was the absent
  retail `sound_level3`. Visual comparison and the uninterrupted route
  into and out of the chamber remain unqualified.
  In the key 2 corridor, a Release run with the Outcast hull walked through
  door 417 from a diagnostic start south of it. Proximity raised the door
  144 units and spawned officer 216 through `corridor_enemies`. After one
  further placement at the firing line, normal blaster fire killed the
  officer, walking over the drop collected key 2, and Kyle walked south
  to panel 215. Normal aim and Use changed door 418's lock state from 2
  to 0. Kyle walked through to Y -1104.46 with 87 health. The segment from
  door 417 to the firing line and the five additional authored corridor
  enemies remain open. Officer 1018's optional supply key is separate
  from the progression key.
  A separate Release diagnostic placed Kyle at panel 195 and provisioned
  key 3 through a normal pickup. Use unlocked door 456, and movement
  through it enabled both danger elevator triggers via relay 44. Facing
  east and walking onto the upper trigger started the descent. Kyle rode
  from Z -64 to -248 and stepped off east at X -1671.44. Live fire killed
  him after disembarking in the first run. With damage disabled in the
  follow-up, westward contact recalled the lift from the lower side.
  He boarded again and rode back to the upper stop without repositioning.
  The converter now includes elevator guards 1037 and 1038 on the authored
  `evelator_enemies` alias. A Release fixture verified their positions,
  facing and `standshootnoflee` callback, with guard 1037 excluded on Easy
  and Medium. The earlier lift traversal predates these combat bindings.
  Normal acquisition from officer 208 and survival through the lower
  encounter remain open. In a subsequent Release run, Kyle entered the
  mine-placement trigger by diagnostic placement, then walked through
  door 436, releasing officer 208. Mine damage left 39 health. The route
  south to Y -2839, west to X -3061, then north climbed onto the officer's
  platform. Blaster fire killed him and spawned the key. Kyle passed the
  drop with 1 health. The run did not sample inventory or return to the
  security panel, so acquisition remains unverified. The tripmine now
  exports the original rigid GLM bind pose as static LWO. A fresh asset
  export and the retail encounter confirmed mounting without the prior
  missing-joints render failure. Older generated tripmine bundles need
  regeneration. A follow-up moved the approach farther west to X -3075
  before turning north. Kyle killed the officer, walked over the drop,
  and survived with 15 health. The dropped item became hidden on pickup.
  After diagnostic placement at panel 195, normal Use changed door 456's
  lock from 2 to 0 using the collected key. The continuous return walk
  from the officer to the panel remains unverified.
  Export `q3Convert jk2-shield-pickups <retail base directory>` before
  converting either Kejim map. A Release fixture exported all nine
  authored shield records with their original models and acquisition cue.
  The isolated room verified +25 and +50 armor, the 100-point cap,
  availability at full armor, and the release of Post shield 22 through
  `spawn_radar_probes`. It used relocated items and diagnostic placement.
  The shields beyond the Base elevator still need retail-route testing.
  Export `q3Convert jk2-bacta <retail base directory>` before converting
  either Kejim map. The converter retains all 19 canisters, including
  Post's radar-probe release and its two Easy-only placements. The
  authored scrolling coolant and alpha shell keep their stage order.
  The shell uses ambient shading to preserve the blend.
  `use_bacta` restores up to 25 health and consumes one carried canister
  only when healing succeeds. A Release fixture verified pickup, the
  medium-skill exclusions, the release trigger, no consumption at full
  health, the health cap and the original use cues. Saving with one
  canister and reloading restored both health and the unused canister.
  The fixture used relocated items and diagnostic health. A separate
  Release diagnostic temporarily added converted Post canister 1757 at
  its authored origin to the compiled transition scene. Pickup left health
  at 71. Entering Post's authored exit loaded Base and wrote its arrival
  autosave. Kyle arrived with 71 health and 37 armor. One use raised health
  to 96, and a second use after resetting health left it at 71. The test
  used diagnostic placement at the canister and exit. Multiple-canister
  carryover and uninterrupted retail traversal remain open.
  A follow-up with the rebuilt Release DLL reinitialized Kyle twice in Base
  using `playerModel model_player_marine`. Before each reinitialization the
  probe set health to 69. Both restores returned him to 71 health and 37
  armor. The carried canister healed him to 96 once. After the probe reset
  health to 71, a second use left it there. This checks the item count across
  repeated restores. A separate Release probe registered one native level
  trigger in Post and attached an unlimited script runner to its receiver
  in Base. It recorded one receiver call on arrival, before the autosave,
  and none during either `playerModel` reinitialization. This verifies
  dispatch for the injected fixture through the authored transition.
  The converter also maps the pod encounter's `target_delay` (Base source
  38) to a native relay from `podenemies` to `trig_field2`. A Release fixture
  using the retail entity record confirmed a four-second activation delay
  with no cooldown. The two touch-operated pod door halves (308 and 309)
  now export as one native mover team. A Release fixture using their retail
  entity records confirmed opposite travel directions and a single opening
  output to `podenemies` on the leading half. In the compiled retail scene,
  Kyle walked east from X=-384 to X=-247.8 at Y=-1264. Both halves opened
  by 44 units in opposite directions while the field retained its initial
  state. After the delay, both doors had closed, the original field was
  hidden, and its two alternate pieces were visible. The approach began at
  a diagnostic position, and the actor chain remains incomplete. Relays 1042
  and 1043 reached their outputs but found no `ffield_runner1` or
  `ffield_runner2` receivers.
  The retail `common/runnoshoot_guard` script now translates its string
  `SET_PARM1` navgoal read into a native movement task. Release translation
  confirmed that the joined task resolves the actor parameter and gates
  continuation on arrival. Retail source actors 218 and 1016 now export as
  native combat spawners on `podenemies`. A Release fixture verified their
  distinct initial callbacks, `ffield_runner1` and `ffield_runner2` actor
  aliases, and `nav_cells2` and `nav_cells1` use-script parameters. The
  rebuilt JKX game module forwards the parameters to the spawned actors.
  In a Release retail conversion compiled with `shadowOpt 1` and AAS,
  Kyle walked into the pod door's touch volume from a diagnostic position.
  The authored relay chain spawned both guards and started their use
  scripts. Runner 218 reached the `nav_cells2` touch goal at
  (-835, -470.87, -127.97), and runner 1016 reached `nav_cells1` at
  (-507.94, -476.69, -127.75). Both native tasks reported arrival. The
  test covers these two runners and leaves the rest of the pod encounter,
  combat and the full mission route unqualified.
  The converter also binds the three unscripted stormtroopers (219, 223,
  1015) and Imperial officer (220) to the `podenemies` combat spawner chain.
  A Release fixture using the retail entity records verified their native
  actor definitions, headings and difficulty exclusions. The officer reuses
  the existing Base security officer model and combat setup without a key
  drop. Their retail combat, the two scripted guards and the sentry droids
  remain open.
  `q3Convert jk2-sentry-model` exports the retail sentry mesh, embedded
  material bindings and six authored clips into a native model declaration.
  The Release converter produced all six clips with matching joints, frame
  counts and rates. The shield clip's six exported poses match the power-up
  poses in reverse order. The native renderer loaded the MD5 mesh. The
  bundle also resolves retail muzzle tags `*flash1`, `*flash2` and
  `*flash03` to the three `Bone_muzzel` joints and their local offsets.
  The Release export verified all three joints against the MD5 mesh.
  `q3Convert jk2-sentry-sounds` exports nine retail cues with two native
  hover loops and one three-sample chatter declaration. The three 8-bit
  chatter clips are expanded to signed 16-bit PCM for OpenAL. Release
  checks verified exact expanded sample values, unchanged frame counts
  and rates, and rejection of an overwrite.
  The native sentry now uses the SDK flying AI with a saved power-up, burst,
  exposed and recharge cycle. It uses the authored muzzle joints and hover
  and shield cues. In a sealed Release room at medium difficulty it spawned
  with 187 health and fired two seven-shot bursts. Player health dropped from
  100 to 61 by the final sample. The sentry now uses a foot-based physics
  origin and a 24-unit model offset, preserving the retail hull and model
  placement. The Release fixture compiled and loaded `aas48` and repeated
  both bursts. The five retail Base sentry records exported with their
  `podenemies` or `coolant_enemies` aliases and authored skill exclusions.
  The scene converter requires the sentry model and sound bundles for these
  spawns. Tagged light-energy bolts now reflect from the shield without
  applying damage, retaining native ownership and lifetime. In a Release
  fixture a sentry reflected ten tagged bolts and stayed at 187 health.
  With the shield opened diagnostically, the reflection count held at ten
  and health fell to 175. The generated guard and ceiling-turret bundles
  need regeneration to pick up their tags. A surviving DEMP-tagged hit now
  interrupts the burst and closes the shield for 9–12 seconds. In the
  Release fixture, a two-point diagnostic hit stopped firing after four
  shots. The sentry later completed a fresh seven-shot burst. Lethal damage
  hid the body, cleared its shield and removed it. Destruction uses a native
  explosion effect as a proxy for the Raven effect. A Release save during
  shot five restored the burst in progress. Both the uninterrupted and
  restored runs finished at seven shots and 79 player health. A second save
  preserved a DEMP-interrupted sentry at 185 health with its shield closed
  and five shots fired. It fired its next seven-shot burst after the restored
  cooldown. These checks used the isolated sentry fixture. The AAS compiler
  now seeds navigation from each combat spawner whose actor uses that AAS
  type. Retail Kejim Base produced and loaded a populated `aas48`. At medium
  difficulty, walking into the pod and coolant doors spawned sentries 222,
  1564, 224 and 1011 at 187 health and excluded sentry 1565. At a diagnostic
  pose in the coolant encounter, both sentries moved and fired seven bolts.
  Continuous retail flight routes, a playable DEMP2 weapon and visual effect
  qualification remain open.
  The coolant encounter binds retail stormtroopers 1008, 1009, 1010 and
  1046 to `coolant_enemies`. The catwalk pair retains its crouched and
  standing spawn scripts and the relay-driven `madatkyle` callback. The
  standalone actor FLUSH translation retires older native callbacks for
  the same actor and scope while the current callback continues. Pending
  callbacks and in-flight game actions are retained. This covers the
  coolant callback's use of FLUSH. The native fixtures verified translation
  order and rejected malformed FLUSH flags. An isolated Release conversion
  using the four retail records and three retail scripts verified the
  generated spawners and catwalk callbacks. A sealed Release test room
  exercised those four spawners and both converted relays. Dispatching
  `coolant_enemies` spawned all four guards. Dispatching `catwalk_killaz`
  interrupted a waiting callback on the crouched guard, and both catwalk
  guards selected Kyle as their enemy. The test used relocated entities
  and explicit dispatch. The retail approach, trigger timing, combat
  route and general ICARUS sequence semantics remain open.
  The converter binds coolant runner 1563 to the same encounter target.
  It translates the retail timed USE loop as a single native script
  thread. The damage brushes start active, receive `c_on` at three seconds,
  receive `c_off` at six seconds, then alternate every three seconds.
  The authored shutdown disables further dispatch before removing the
  damage brushes. An isolated Release fixture exported both retail
  scripts and confirmed active, inactive and active relay states at
  three, six and nine seconds after dispatch. A second dispatch did
  not start another thread, and shutdown removed the test receiver and
  stopped later dispatch. The fixture used a stand-in hazard receiver.
  Export `q3Convert jk2-base-coolant-steam` before the Base scene to
  provide the retail steam sprite and two native BSE declarations. The
  converter binds all five source emitters with their original aim markers
  and mixed starting states. BSE approximates the randomized spawn delays
  with continuous emission over the authored ranges. The Release export
  verified all five retail aim directions. In an isolated room, the single
  pressurized jet started on, all five toggled at three and six seconds,
  and the retail shutdown removed all five. A Release save at 6.77 seconds
  restored the inactive hazard state and the single running pressurized
  jet. The pending script resumed into the same next phase as the
  uninterrupted run, with the hazard active and all four coolant emitters
  running. This used the isolated fixture and its stand-in hazard. The
  retail crossing and appearance comparison remain open. Fog and jet now
  export to separate effect files because startup loads one declaration
  per file. A fresh Release launch of the compiled retail map resolved
  both effects and started the pressurized jet on the first game frame.
  Regenerate older combined steam bundles in a clean conversion output.
  The scripted guards' retail `nav_turret_death` callback now translates.
  The Release output clears the actor's use and pain callbacks before the
  authored wait and parameterized movement. The native actor supports
  clearing its use binding without changing the script-runner switch
  behavior. Source guards 1012 and 1013 now spawn on `podenemies` and
  receive the callback on use or surviving damage. The game module clears
  both bindings before queuing their shared callback to prevent duplicate
  threads in the same frame. A Release fixture verified the `deadman1` and
  `deadman2` aliases, the initial no-fire script and the distinct authored
  waypoints. The adjacent neutral turrets (1511 and 1512) now export
  enabled with the authored origin, heading and 1,024-unit range. The
  native neutral policy protects neither combat team. Native and retail
  export fixtures passed. In the AAS-enabled Release retail scene, Kyle
  opened the pod doors and then walked north into trigger 201 from a
  diagnostic position. `deadmenrunning` started each guard callback once.
  Guards 1012 and 1013 reached `nav_turret_death1` and `nav_turret_death2`.
  Both neutral turrets started enabled. Turret 1511 fired 13 bolts during
  the probe, and guard health fell from 30/30 to 5/0. The log did not
  identify individual damage sources. Turret 1512 did not fire at the
  sampled positions. A follow-up reused the compiled scene and applied a
  two-point diagnostic hit to guard 1012 before Kyle reached trigger 201.
  The guard survived at 28 health, both callback bindings cleared in the
  damage frame, and the script started once. Walking into trigger 201 then
  started only guard 1013's script. Both reached their goals again. At the
  separate diagnostic position (-1208, -2416, -187.6), turret 1512 fired 11
  bolts and Kyle took repeated five-point hits. The continuous route through
  the encounter remains open.
  The installed crystal scripts translate their authored -128 and -64 unit
  offsets and switch the runner from disabled to its alternate callback.
  An isolated Release fixture verified disabled input, delayed rearming and
  alternate selection across save and reload. The scene exporter binds the
  14 solid pods at their authored bounds, speed, health and splash settings.
  A Release diagnostic on the compiled retail map placed Kyle at the authored
  triggers and used the generator normally. All 14 pods reached both endpoints
  and blocked solid-only traces there. The one-shot trigger stayed spent.
  Normal-route traversal remains open. Export the pod break assets with
  `q3Convert jk2-base-crystal-break`. A Release diagnostic lowered the retail
  pods through the authored sequence, damaged one with the native radius
  damage path, and verified that both byte-identical retail WAVs started
  once after the lethal hit. The unbound glass flash outlived the removed
  pod. Distributed bursts and bouncing metal debris remain unported.
  The cutter shutdown now has a nonsolid native model-switch target for source
  entity 146. Export both retail states with `q3Convert jk2-base-cutter-machine`
  before converting Base. A Release diagnostic added the emitted point entity
  to the existing compiled retail scene. Placing Kyle inside the authored
  touch brush switched to the used model. After saving, a diagnostic use
  switched back to the original model, and loading restored the used model.
  The cutter's `gunfield` relay now dispatches all seven authored
  stormtrooper spawners with their source difficulty masks. The Release
  export verified all seven source rows and their shared `madatkyle`
  spawn callback, which is also used by the coolant catwalk guards. In an
  isolated Release room on Medium, dispatch spawned guards 1047 through
  1051 and each selected Kyle. The two Hard-only guards stayed absent.
  The normal route through the cutter room remains unqualified.
  The second force field also has a retail shot-only switch at entity
  189. The converter validates its six axial planes and invisible
  `shotonlyclip` material, then emits the same bounds as a one-health
  native breakable with shot collision. Its first damaging hit dispatches
  `trig_field2`, and the existing pod-door relay still provides the other
  route to that field. Release export verified the bounds using the
  original retail planes. In an isolated test room, Kyle walked through
  the brush without activating it. Pressing Use had no effect, and a
  blaster burst dispatched the test relay exactly once. The test used a
  relocated switch and a stand-in relay receiver.
  A fresh full retail export compiled with `shadowOpt 1` without a leak
  and produced populated `aas32` and `aas48` files. In that map, Kyle was
  placed north of the shot-only brush, outside the touch trigger, and
  fired the blaster. The switch broke, original field piece 103 hid, and
  alternate pieces 588 and 1496 appeared. Both pod runner actors stayed
  absent, and the field stayed in its new state after firing stopped.
  The run used diagnostic positioning and weapon provisioning. The
  uninterrupted approach from mission start remains open.
  The mouse-station switch at source entity 81 now exports with its
  original `poot1` alias and player Use behavior. It dispatches
  `mousie1` when hidden so the authored runner can show the alternate
  switch, open the mouse door, and reset all three after six seconds.
  The full retail Release map compiled with `shadowOpt 1`. Diagnostic
  activation swapped the switches, raised door 242 by 24 units, and
  restored both switches and the door. The native JK2 focus path now
  checks the visible face of a player-use brush when a world trace
  lands at the same boundary. It caps the check at 64 units and allows
  at most half a unit past the world hit. In a Release run, normal Use
  stayed blocked from the west. From the east, normal Use swapped the
  switches and raised door 242 by 24 units before the six-second reset.
  The two test positions were placed diagnostically.
  The post-crystal trigger now has native one-shot Stormtrooper spawners that
  retain their source positions, facing and difficulty exclusions. The Release
  converter fixture covers the emitted spawn fields. A fresh retail export
  compiled with `shadowOpt 1`. In one Release diagnostic, the authored
  `hurtbrushes_off` target enabled trigger 1574 and diagnostic placement
  moved Kyle inside it. There were no guards before contact and the exact
  eligible sets of four, six and eight spawned on Easy, Medium and Hard,
  respectively. Repeated dispatch added no actors. Normal-route activation
  and guard combat remain open.
  The converter now retains Raven difficulty exclusions on script runners,
  including the flags on Base's Easy-only `run_kyle_conv2` hint. A Release
  fixture verified that an excluded runner is absent on Medium and Hard and
  that its callback runs on Easy. Retail hint playback remains open.
  ICARUS global voice now exports as nonlooping native global sound.
  The Release converter translated the retail mine-placement script and
  exported both miner lines. The translated sequence waits for the first
  line, starts the second, delays 100 ms, opens the lab door and calls the
  upper-body grip animation. Native global playback approximates Raven's
  stereo panning. Export `q3Convert jk2-base-lab-miners` after the shuttle
  guard bundle to add the lab miner model and grip clip. Kejim Base binds
  source actors 210 and 1031 with their authored aliases and crouch/stand
  callbacks. A fresh Release retail export contained both spawners and
  the authored lab-door runner. The Release map compiled with 22 native
  areas and 488 world surfaces. Diagnostic placement put Kyle within
  trigger range of door 431, which opened and spawned both miners. Touch trigger 110
  played both lines in order and unlocked door 436 while it stayed shut.
  Player proximity then moved door 436 to its authored 144-unit endpoint.
  This verifies the lab gate independently of full-route traversal.
  The bridge crate now exports as a native breakable with the retail bounds,
  health, explosion cue and splash damage. Its `t360` brush relay dispatches
  `od` to swap the paired brushes and start the authored bridge runner.
  Native RBSP fixtures verify the crate and relay spawn arguments. The Release
  retail export compiled with `shadowOpt 1` without a leak. After diagnostic
  placement and weapon provisioning, blaster fire destroyed the crate and
  cleared its collision. The paired brushes swapped, the bridge reached `mb1`,
  and the officer door unlocked while remaining shut. A normal forward approach
  then moved it up 112 units. The retail `bridge.ibi` calls
  `deac_locked_trigger2` at byte 38, but the installed retail BSP has no
  receiver by that name. Raven's target lookup skips unmatched calls. JKX
  reports the missing receiver and continues the authored sequence. The
  separate `deac_locked_trigger` relay serves the coolant-door sequence.
  The diagnostic does not qualify the full route.
  At the separate machine-door switch, Release accepted normal Use after
  diagnostic placement. It swapped both indicators, moved the coolant bridge
  to `cb1` and unlocked door 273 while it stayed shut. Initial short inputs
  ended before the landing. Native standing-hull traces found the mover deck
  at Z −91.75 and the two world steps at Z −79.75 and −63.75, matching the
  retail brush elevations within the collision margin. After diagnostic
  placement on the lower deck, sustained forward input climbed both steps
  and walked through door 273 to X −700.6. A later Release diagnostic used
  the switch, placed Kyle once on the upper coolant elevator, then rode it
  down and continued by ordinary movement. From the lower corridor, walking
  west along Y −928 to X −1000 and turning south to Y −1280 kept Kyle on the
  walkway. Turning east from there crossed the deployed bridge and door 273
  to X −683. Earlier turns too close to the inner edge dropped into coolant.
  This connects the elevator ride to the machine door. A separate Release
  run fired the blaster at the crate from a diagnostic position, then placed
  Kyle at the machine-door switch. From that switch he walked through the
  officer door, stayed on the upper bridge until its far landing, crossed
  the upper catwalk and reached the coolant elevator without another teleport.
  His feet and the platform were both at approximately Z −13.5 on the return
  leg. A joined Release diagnostic rode the elevator to its lower stop and
  stepped off as the platform started to rise. It reached the lower walkway,
  followed the southbound leg near X −1000, and crossed the bridge and door
  273 at Y −1291, reaching X −683.5. The earlier off-center approach at
  Y −1267 stopped against the door plane. The successful run used diagnostic
  placement at the crate and switch, god mode, and ordinary movement from
  the upper switch through the machine door without further repositioning.
  Sound-only brush triggers now retain their cue and source alias. This binds
  the `locked_trigger` hint to the existing machine-door relay. The native
  fixture covers the exported cue, facing angle, Use flag and cooldown.
  A Release retail conversion resolved Kyle's `02kyk007` sample and compiled
  without a leak. In the isolated diagnostic, the cue stayed silent with
  the wrong facing, without Use, and during the two-second cooldown. It
  played once on each valid Use outside cooldown. Using the original coolant
  switch disabled trigger 13 through runner 139 and relay 12. A later Use
  at the cue stayed silent. The test used diagnostic placement at both sites.
  In the same compiled Release map, diagnostic placement just outside exit
  trigger 41 followed by forward movement entered its brush and ran the
  cinematic chain. The quiet mechanics profile used the authored skip path
  and reached the `artus_mine` completion boundary. The full unskipped finale
  and uninterrupted mission route remain unqualified. The run reported
  missing generator aliases (`gen1`–`gen11`, `real_gen1`–`real_gen3`). All
  14 resolve to retail `misc_model_breakable` props using the same single-frame
  generator MD3 and a shader with animated stages. The startup script sets
  their frame range to 0–1. `q3Convert jk2-base-generator` exports the shared
  model and its material before scene conversion. The converter binds each
  authored alias, yaw and solid bounds to the native frame event. The material
  preserves the three lightning layers and the final alpha-masked shell in
  source order. The shell uses an ambient pass as an approximation of Raven's
  model lighting. Release exported the retail MD3 with 260 vertices and 217
  triangles, and the native parser accepted all seven material stages. Native
  fixtures passed for frame selection and map emission. The Release retail
  scene exported all 14 entities with their source aliases and bounds and
  compiled with `shadowOpt 1` without leaking. In the isolated gameplay run,
  startup set all 14 generators to manual frame 0. After diagnostic placement,
  normal Use on source switch 234 set `gen1`–`gen11` to frame 1 and left the
  three `real_gen` models on frame 0. Matched 1080p captures show the blue
  lighting detail dimming while the metal housings stay visible. This checks
  the switch and its presentation without qualifying the approach route.
  Two other reported references,
  `cinematic_officer6` and `between_kyle_jan_focus`, have no retail receivers.
  Only officers 1–5 are placed, and the missing focus marker's camera group is
  never followed by the retail finale script.
  The generator's three player-only hazard volumes retain their authored damage
  and intervals. In a Release retail diagnostic, brush 238 removed 20 health.
  Attack left the switch alone, normal Use ran its authored shutdown, and the
  same position caused no damage after all three volumes were removed. The
  diagnostic placed Kyle at both positions. The short retail switch cue also
  exports with its trailing ID3v1 metadata excluded from audio decoding.
  Post's authored exit can opt into a named, compiled Base conversion via
  `jk2-next-base`. The converter checks Base's retail provenance and map/PROC
  identity before binding the native session transition. A Release diagnostic
  entered the retail trigger volume directly and verified Base startup, its
  arrival autosave, and carryover of 71 health and 37 armor. The normal route
  and the broader cross-map persistence checks remain open.
  For an inline Base destination, the converter also requires draw geometry
  in the compiled area models. A Release test added only inline flags to an
  isolated copy of the retail Base MAP and paired it with the same-CRC
  static PROC. The converter rejected the empty-area pair and accepted the
  original static destination.
  Full-map panel motion and audio playback remain open.
  The native converter now validates and exports the opening RoQs. The
  Release fixture verified byte-identical 512×512 exports with 341 crawl
  frames and 436 bridge frames at 30 fps. Truncated and invalid headers
  left no output. The crawl exporter copies five installed language overlays
  byte for byte, decodes the external score to 81.14 seconds of stereo PCM,
  and generates native material and sound declarations. The Release fixture
  verified rollback after a malformed overlay and preservation of an existing
  bundle. Native RoQ material stages can now hold the final frame and restart
  after EOF. The Release OpenGL decoder fixture verified all 341 and 436
  retail frames, including the audio-first bridge stream, and checked that
  ordinary one-shot playback releases its image. The session can play a
  bounded full-screen movie sequence with a separate sound world. The
  Release fixture used shortened clips to verify that game time stayed at
  480 ms across both movies, saving was blocked during playback, and play
  resumed after completion or the quiet-test bypass. Authored play and fade
  commands now feed the native session. An isolated Release fixture used the
  retail instruction sequence with shortened playback and verified both fade
  pairs, the authored inter-clip wait and bridge continuation after playback.
  Generated playback declarations now bind both retail clips to their native
  materials and audio. An isolated Release run completed the 81-second crawl
  and 14.534-second bridge movie at their authored durations. OpenAL reported
  the external crawl score and embedded bridge audio playing. Visual crawl
  comparison, interactive dismissal and the full opening route remain open.
  Cinematic actor binding, timed holds, general task joins,
  mid-move restoration and skip behavior remain open, as do
  full Post startup, bridge audio and mid-move saves.
  The saber offense code now accepts a native hilt pose,
  limits damage to the attack window, traces the moving blade and tracks
  contacts for one hit per target per swing. The Release sweep fixture
  passed. The native JKX weapon class now drives the sweep from the hilt
  socket during its attack state and accepts literal offense ranks zero
  and one from translated scripts. The Windows Release module builds and
  the isolated test room compiles. An opt-in torso slash now uses Kyle's
  retail BOTH_A1_T__B_ clip and drives the native hilt socket through the
  converted hand transform. The isolated Release room verified hand motion,
  zero damage at rank zero and one 40-point hit during a rank-one slash.
  Campaign loadout, windup and recovery, pickup, defense, throw and
  mid-swing save qualification remain open.
  Frame-enabled usable brushes now run
  translated activation callbacks and dispatch their linked output. The
  Release fixture activated a panel twice and verified callback counts,
  frame advance and wrap on the panel and display, and unchanged visibility.
  The Post preparation pass admitted all nine retail code panels and counted
  136 converted toggled brushes. Release translation now exports all three
  retail code-combination callbacks, 16 instructions each. Their
  `CHAN_ANNOUNCER` cue uses a global sound shader without blocking the
  callback. The native fixture verifies both properties. The three retail
  confirmation panels now export as invisible solid Use hulls with their
  authored 300 ms cooldown. In a compiled Release scene, player Use at
  the red panel rejected a wrong code, ignored a second press during the
  cooldown, and removed the panel and incremented the puzzle counter when
  given the correct code. The check used diagnostic positioning and set
  the digits directly. The retail exit field brush 281 and its looping
  speaker 1845 now share the authored `exit_force_field` alias. In a
  compiled Release scene, the field initially blocked a solid trace and
  its positional loop started. Player Use at the red panel with one
  prior success advanced the counter to two, hid the field, cleared the
  trace and stopped the same audio loop. The prior success and digit
  values were set directly. Full puzzle traversal and the linked
  Post-to-Base route remain open.
  The exporter carries the authored
  player-start target in JK2 campaign scenes. Post source start 413 targets
  level_start and Base start 313 targets introscript. The native player
  start dispatches the converted alias through its normal queued spawn event,
  once per map instance. The one-shot marker uses the SDK's saved entity
  state. Retail startup still needs the actor, panel and cinematic callbacks.
  A fresh Post export with jk2-runners compiled with shadowOpt 1 and
  bound both retail lift trigger scripts. In an isolated Release smoke,
  Kyle was positioned at (728, -480, 4) on the platform and the test
  enabled the upper trigger through the authored relay (entity 178).
  Player contact with trigger 383 ran the authored two-second delay,
  started mover 384, and disabled the lift trigger during travel. Kyle
  rode the platform to its 636-unit lower stop. The endpoint reported
  run_leave_lift unresolved. The approach and relay activation were
  diagnostic setup, so Jan and the normal mission route remain open.
  The retail `leave_lift` callback checks `SET_LOCATION == bottom_ele`
  before the dialogue. The converter now preserves rectangular
  `trigger_location` brushes as non-solid markers and translates literal
  location comparisons to a native actor-bounds query. The lower lift
  marker comes from Post entity 49, brush model 21, with bounds
  (616, -752, -696) to (1024, -208, -512). The native fixture checks
  equality translation and rejects ordering comparisons. An isolated
  Release probe injected the retail bounds into a compiled Post scene.
  The query returned no match at spawn and matched at the lower lift
  after diagnostic placement. Location labels currently use native
  case-sensitive comparison. The translator now accepts the callback's
  presentation-only `AFFECT INSERT` at byte 984 and resolves voice tasks
  declared outside its location conditional. Release translated all 25
  emitted instructions. A native runtime fixture confirmed that the
  inserted callback ran before the existing callback finished, without
  cancelling it. The native implementation runs these presentation
  callbacks concurrently. It does not suspend and resume general Raven
  sequences. A fresh Release Post export bound runner 330 to lift 384's
  opened event, wrote the `bottom_ele` marker, and exported all three
  dialogue cues. The map compiled with `shadowOpt 1 noAAS` without leaking.
  After diagnostic positioning and trigger enablement, Kyle rode to the
  lower stop. The endpoint dispatched runner 330, the location condition
  passed, and OpenAL started Kyle's first authored cue. The test profile
  lacked Jan's skeletal bundle, and `patroling1` was unresolved. Jan's ride,
  the remaining dialogue and the uninterrupted route remain open.
  `q3Convert jk2-jan-lift <retail base directory>` extends an existing
  Jan locomotion and crouch bundle with `BOTH_HEADNOD` (31 frames at
  20 fps). The lift model explicitly separates torso and leg joints and
  keeps the existing locomotion clips. A Release probe temporarily assigned
  the generated model to Jan in compiled Post. With Kyle positioned near
  Jan, the native upper-body command started and completed the nod.
  The booth callbacks now translate `SET_IGNOREPAIN` and
  `SET_INVINCIBLE` separately. An isolated Release NPC probe verified
  that invincibility blocked health loss and that clearing it restored
  damage and the authored pain callback while pain reactions remained
  suppressed. Retail `jan_control_booth2` translated all 22 emitted
  instructions. Adjacent full-body animation and positive hold commands
  now start the native animation and set its deadline without stalling
  the source script. A Release actor fixture held a short retail clip's
  last pose and released at 1.504 seconds for a 1.500-second hold.
  Retail `jan_control_booth1` now translates all 66 emitted instructions,
  including the affected officer's entry flush and Jan's dynamic use
  callback. The converter links the authored `jan_busy` dependency into
  the scene. In a Release actor fixture, the translated callback selected
  one retail reply, ignored a second Use while disarmed, and restored
  its binding after the voice task and authored delay. A separate Release
  player-input fixture dispatched one NPC callback through the 64-unit
  Use trace when enabled and none before enablement or after disablement.
  Full retail booth traversal remains unverified. `jan_open_doors` now
  translates all 55 emitted instructions. Its camera enable and immediate
  move and pan to `room_camera` use the Raven default 90° opening FOV.
  A Release diagnostic with automatic cinematic skipping enabled started
  the room camera, unlocked both retail monitor-room doors (505 and 506)
  and returned to player view. The complete Jan sequence still needs
  route validation.
  `q3Convert jk2-jan-booth <retail base directory>` extends the existing
  armed Jan bundle with `BOTH_CONSOLE1`, `BOTH_TALKGESTURE1` and
  `BOTH_TALKGESTURE4`. The scene exporter selects the extension for Jan
  only when the declaration and all three clips exist. Release exported
  the clips at their authored 20 FPS and ran each to completion on Jan
  in a compiled Post scene with a diagnostic model override.
  A fresh retail Post export selected the booth model directly, linked
  `jan_busy` and both booth callbacks, and compiled a classic PROC and
  `aas32`. In the integrated Release probe, runner 319 started after
  placing Jan by `outside_elevator`. Native navigation could not start
  a route from area 4273 to `control_booth1`, so the booth interaction
  never armed. This profile lacked the booth officer assets, and the
  probe did not establish the route's prior door state. The converter
  now translates `need_jan`'s tagged actor placement through the exported
  `jan_in_trouble` marker, with the same feet-origin adjustment as NPC
  placement. The zero-duration animation hold now releases an active
  scripted pose and allows an already idle actor to continue. The native
  fixtures pass, and Release translates all 25 instructions of retail
  `need_jan.ibi`. Its downstream `jan_in_trouble` runner uses native
  death dispatch for ICARUS `KILL` on all three difficulty paths.
  Jan's authored death target dispatches from the native actor death
  path, and the translated failure uses the localized native objective
  failure screen after the retail script's two-second delay. A Release
  probe on the compiled Post scene used a temporary runner for the
  translated retail script. Two kill calls produced one failure at
  2.032 seconds, and the HUD displayed "Jan Ors has died." The normal
  encounter and Restart path still need qualification. The later follow
  sequence now exports the seven `block_jan` brushes as native AAS
  obstacles. They start disabled, toggle by their shared source alias,
  and clear their routing state before scripted removal. This covers
  routing and keeps the brushes non-solid to the player. Raven's direct
  NPC bot-clip traces remain a separate parity gap. A sealed Release
  fixture verified that the route starts open, closes on toggle and
  reopens on removal. A retail export exposed a cinematic actor
  classification that consumed Post brush 1702 by entity number.
  Both cinematic actor groups now require their source class before
  claiming an entity. The corrected Release export matched all 42
  planes across the seven brushes and compiled fresh PROC and AAS32.
  Jan's self-targeted
  goal now stops the current movement and completes immediately. A
  regular waypoint keeps precedence, and checking the self goal later
  leaves any newer move intact. A Release movement fixture verified
  the stop and the subsequent move through arrival.
  The Post booth marker `control_booth1` sits outside walkable AAS
  space. A nearby standing position overlaps the authored goal bounds
  and has a walking route around the east corridor. JK2 scripted
  movement now searches for a nearby reachable overlap when it cannot
  route to a marker's center. Arrival still checks the original bounds.
  A Release probe started the route and Jan reached the east corridor.
  She stopped at the closed door tied to switch 860. That probe invoked
  the booth runner directly, bypassing the switch that also opens the
  door. A follow-up Release probe used switch 860 from a diagnostic
  placement. Jan opened the unlocked door, crossed the east corridor,
  overlapped the original booth marker and reached her authored
  `jan_busy` interaction state. The normal approach from the lift
  remains open.
  The monitor-room spawn target now exports seven Stormtroopers and one
  E-11 Imperial officer as one-shot native spawners. It preserves the
  retail masks for three Easy, five Medium and eight Hard spawns. The
  officer carries no security key. This encounter uses the shared guard
  and Base security asset bundles. A fresh Release retail export verified
  all eight source IDs, actor definitions, placements and masks. The
  generated scene also contains the monitor spawn call and Jan's
  `need_jan`, `jan_in_trouble` and `jan_death` runners. Live encounter
  qualification remains open.
  Jan's rescue trigger now binds all three source Stormtrooper spawns.
  Two retain Jan as their assigned enemy while she remains valid. The
  third is excluded from enemy acquisition and keeps its authored
  `troop_death1` alias for scripted death. The retail entity lump has
  no receiver for the two pursuers' `jan_st_counter` death target.
  Release translated all six instructions in each of the two retail
  spawn callbacks. A sealed gameplay fixture verified enemy locking,
  unlock, `NOTARGET`, retargeting and one death callback when a spawned
  actor was killed twice by its alias. The retail rescue remains open.
  The opening perimeter power callback now translates its initial
  blackout and tagged cut at Raven's default field of view. Release
  translated all 43 instructions of `perimeter_defense_on.ibi`, including
  the turret activation and camera release. The turret chair mesh and
  animation were exported in the isolated opening profile. The refreshed
  retail scene compiled with the turret and power runner. A Release probe
  confirmed that separate Use inputs powered and mounted the turret from
  diagnostic positions. Spawn-to-switch traversal remains open. The
  converter now also exports the authored perimeter alarm as a positional
  loop that starts silent. The existing camera callback toggles it on
  and off. Playback still needs a check with the cinematic enabled.
  The upper guard callback uses a wait duration from its source
  parameter. The translator now reads bounded numeric wait parameters,
  and native actor spawners forward them even without a Use callback.
  The converter now admits all three authored upper guard spawners with
  their original difficulty exclusions, destinations and delays. Release
  translated all 17 instructions in the retail callback. A native fixture
  verified that a named movement captures its destination at `DO` and
  joins that same movement at `WAIT`. The game applies the authored
  nearest-combat-point preference to valid native cover candidates.
  A sealed Release fixture found two valid cover candidates and moved
  toward the farther one with stock scoring and the nearer one with
  the authored preference. The retail Post navigation bake has no
  tactical cover features, so the upper encounter still needs retail
  runtime qualification.
  The seven-kill tower encounter has two retail counters on `st_death`,
  for Jan's reaction at two kills and the door sequence at seven. Native
  combat spawners now forward the death target to their actors, so a
  single native death can reach both counters. A sealed Release fixture
  verified `2/7` to `1/6` on death and no second decrement after a
  duplicate kill. The converter now binds the seven retail donor
  records and their actor callbacks when the required assets are
  installed. Three start with the map and four wait for the authored
  `outside_troops` trigger. A sealed Release fixture verified that
  FLUSH cancels a queued or waiting patrol without cancelling another
  actor's patrol or a queued ordinary callback. A fresh retail export
  confirmed all seven spawn records and their three patrol bindings.
  In the isolated retail Post scene, fresh AAS32 loaded and Kyle walked
  south across trigger #1768. The one-shot brush was consumed near
  (700, -2377.30, 32.25), and actors #350, #790, #801 and #857 spawned.
  The parallel relay stayed untouched. The fixture placed Kyle on the
  upper deck before the walk. In the fresh linked campaign a separate
  normal-input run cleared the two opening guards, picked up the E-11,
  and reached the ramp. Ground trigger #112 released all four
  reinforcements, then officer #350 killed Kyle during the initial
  unattended approach. With earlier return fire on the next run, Kyle
  cleared all eight checked walking segments, killed officer #350 with
  the collected E-11 and reached the next ramp waypoint with 42 health.
  The tower counter advanced from 7 to 6. The next normal-input
  run returned fire from the first exposed ramp position, killing
  donors #783 and #784 with the collected E-11. The counter reached
  4 and Kyle had 42 health before dying on the next approach near
  (-242, -833, 3). A later raycast all-live run killed #349, #783 and
  #784 and saved at the ramp with 78 health, an equipped E-11 and four
  kills remaining. The native save restored that state. In isolated
  checkpoint runs, movement and E-11 fire killed #348, #790 and #857,
  leaving 66 health and one kill remaining. The next approach stopped
  near (-274, -459, 0). Fire from there left the upper guard #801 at
  (188, -252, 320) at full health. These segmented checks establish six
  counted kills. The upper guard, tower door crossing and continuous
  floor-two route stay open.
  Separate Release fixtures verified that `SET_INACTIVE` blocks player
  touches until the brush trigger is reactivated, that the hidden door
  aim alias can be removed, and that NPC fire can be suppressed and
  restored while Jan remains the selected enemy.
  Release translated all 46 instructions of the retail door check and
  all 22 instructions of its fallback. The check preserves Kyle's two
  voice waits before removing the fallback, opening the door, spawning
  the wave, restoring Jan and reactivating the trigger. A sealed Release
  fixture ran the original callback and observed all three voice cues,
  both dispatches, Jan's restore and reactivation 1.024 seconds after
  door dispatch. The full encounter still needs a playthrough.
  The tower wave now preserves all four retail spawn identities and
  their scripted destinations and delays. The E-11 officer drops the
  authored supply key on death. Release translated both wave scripts,
  and a fresh retail export verified all four spawners alongside both
  door callbacks and the removable aim marker. Runtime qualification
  of the refreshed scene remains open.
  The Post hallway collapse maps the six authored ROFF clips to their
  native movers. It also keeps the walkway's collision until scripted
  removal and exports the visual breakaway without collision. Native
  fixtures verified alias selection, malformed binding rejection and
  export of both supports. Sealed Release tests observed all six clips
  completing at their retail displacement and the walkway losing
  collision only after Use. The visual support stayed non-solid, and
  repeat Use left both cleared. An isolated Release build compiled both
  retail Kejim maps with navigation. Grounded local movement into Post
  trigger #18 started the authored camera and player safety lock. The
  `hall2b` motion completed before breakage, four solid floor traces
  cleared in order, and the translucent-only #1785 receiver retired
  with the first floor group. The camera and controls returned. Local
  movement into timer trigger #316 toggled the pipe collision and
  started both jets. The delayed jets retired 9.52 seconds later.
  These diagnostics used starting poses near the triggers. Rider
  collision, transient effects, cinematic skip and the normal campaign
  route remain open. This build also exposed the missing gameplay Jan
  export. The driver now requires her retail mesh, three movement clips
  and native Post actor before publishing the campaign.
  The core-lowering wave now binds its five retail actors with their
  authored routes, delays, difficulty exclusions and the officer's
  supply-key drop. Native fixtures verified the one- and two-goal
  parameter layouts. Retail export and gameplay remain open.
  The Post core-control shield starts visible and solid and uses the
  authored shared toggle alias. The native fixture verified its
  separate collision hull and initial visibility. After removing two
  redundant bevel planes, a Release fixture on refreshed retail Post
  with fresh AAS32 verified that the central trace hit at 0.243452,
  cleared on the first source-alias activation and returned to the same
  fraction on the second. Normal switch input remains open.
  The Post chamber core now exports its positional retail loop and
  both primary beam layers. Native fixtures verified the start-off
  shared toggle and non-damaging trace export. The native layers use
  fixed widths and omit the retail secondary particles and lights.
  Live beam and sound behavior remain open.
  Release translated all 16 instructions in Base's arm rotation callback
  and all 8 in its extension callback. Native fixtures verified mover
  dispatch order, Kyle's delayed switch activation, and triggered spatial
  one-shot speaker export. A sealed Release run observed the extension
  switch enable 2.080 seconds into rotation, both rotations finish,
  and the claw extend 128 units. It used synthetic panel and speaker
  receivers. Retail panel visuals, sound playback and normal switch
  input remain open.
  Patrol movement can now read any of the 16 authored string parameter
  slots, including the second goal used by the two-point patrol. The
  translator preserves the selected slot for direct navigation and
  captures its value at `DO` for named tasks joined by `WAIT`.
  Release exported the default Imperial's Bryar bundle from retail
  assets. The attack, idle and shared walk animations match all 73
  joints of the default-skin mesh. The native projectile uses the
  authored speed and damage with SDK muzzle and impact effects. A
  sealed Release fixture verified 20 health, the held weapon, one
  firing cue and 14 points of live projectile damage.
  The spawn-to-switch route depends on the tower elevator (source 378)
  and the upper pedestal (86). The converter now validates both retail
  models and exports them as solid native scripted movers, linked to the
  existing runner aliases and floor tags. The compiled Release scene
  carried Kyle through the full 320-unit elevator ascent and 136-unit
  pedestal ascent after Use from diagnostic placements. The elevator
  stopped when the rider was positioned beneath the authored upper
  overhang and completed the ride from a clear position within the
  same Use trigger. The full walk from spawn remains open. The converter
  now maps both platforms' retail start, loop and stop cues to native
  mover audio. The tower movers use their authored crush damage of 8
  and 25 with zero knockback. Release playback logs confirmed both
  platforms started and stopped their travel loops on their own sound
  emitters and played the start and stop cues. The first blocked elevator
  hit dealt 8 health and 17 armor damage and stopped the platform. The
  pedestal's blocked damage path still needs a live check.
  A Release probe completed seven consecutive route segments from the
  authored spawn. Kyle killed both tower guards with ordinary blaster
  inputs and reached the final ramp approach at approximately
  (-156, -1708, -64) with 18 health. Walking the ramp and operating
  the tower switch in the same run still need qualification.
  The probe invoked the clip directly without running the lift dialogue.
  The warehouse spawn target now exports source guards 325, 814 and 815
  as one-shot native spawners. Guards 814 and 815 retain their authored
  anger callbacks. The receiver's `anger_warehouse.ibi` now translates all
  49 emitted instructions, including Jan's `SET_WEAPON WP_BLASTER`.
  `q3Convert jk2-jan-armed` combines the Jan lift and shuttle guard
  bundles. Gameplay Jan starts with an E-11, matching Raven's default
  loadout for Jan. The script command can reattach it and enable native
  ranged attack. Jan uses the
  shared humanoid firing clip. A Release probe issued equip twice, then
  disarm and re-equip in a compiled Post map. A follow-up isolated probe
  verified that the existing scripted fire lock prevented damage. After
  clearing it and invoking the native upper-body firing animation, Jan's
  E-11 shot reduced the relocated guard's health from 200 to 188. The
  authored alarm sequence and autonomous combat remain unqualified.
  The `patroling1` target now exports the retail Stormtrooper (source 97)
  with alias `hall_patrol1`, spawn callback `all_clear`, and anger callback
  `anger_booth`. The installed PK3s omit the single `30st3047` recording
  referenced at byte 107. Conversion warns and gives that voice task a
  zero-duration completion. The patrol's navigation and actor commands
  still translate. The second `patroling1` member is the retail Imperial
  officer (source 335). `q3Convert jk2-post-booth` extends the Base security
  bundle with his Supply Key drop. It reuses the retail key model and cue
  but keeps a distinct inventory name. A fresh Release Post export
  verified both actors on `patroling1` and the officer's spawn and anger
  callbacks. In an isolated Release fixture,
  the native spawner created the officer and his death spawned one key.
  The fixture used a relocated spawner and diagnostic damage. Post supply
  doors 1605, 1611, 1617 and 1623 retain their authored travel and opening
  targets. The native Use path requires one Supply Key, consumes it on
  success, and plays the retail fail or pass cue. It stores the one-time
  opening and failed-use delay with the mover. The Release export checked
  all four doors. An isolated probe used diagnostic activation on a
  repurposed mover. It stayed closed without the key, opened after pickup,
  and stayed at its endpoint on repeat activation. The crate lid and shelf
  callbacks now export from the four retail scripts. The isolated Release
  conversion verified four runner and door pairs, eight native scripted
  movers with source pivots and collision models, and four shelf destination
  tags. With native shadows compiled at `shadowOpt 1`, diagnostic activation
  of crate runner 1604 rolled its lid from 0° to −90° and moved its shelf
  from Y −692 to −664 without a crate callback error. The map still reports
  missing unrelated actor aliases in this diagnostic profile. The focused
  translator fixture checks the signed roll, half-second duration and
  malformed operand reporting. A separate Release check drove the regular
  player Use input at crate 1617. The door rejected the first attempt, then
  accepted a picked-up Supply Key. The lid rolled −90° and the shelf extended
  28 units. A second door, 1605, rejected Use after the first crate consumed
  the key. The check used diagnostic positioning and a spawned retail-key
  equivalent. The route from the booth officer to the crates and live patrol
  traversal remain open. A separate Release run saved during crate 1617's
  lid rotation at −16.88°, before the shelf moved. A fresh process loaded
  that save and reached the authored endpoints of −90° and Y 144. A second
  crate rejected Use after restore, confirming that the consumed Supply Key
  stayed consumed. The check reused the diagnostic player position and key.
  The converter now admits the authored NPC-only touch volumes. Post
  entities 55 and 177 filter on Jan's script name, while Post 117 and
  Base 645 accept any native AI actor. Jan's actor and scripted movement
  are still needed for the unaided route.
  Named waypoint_navgoal variants now export as hidden, non-solid native
  markers with source IDs, origins, touch widths, explicit radii and
  SOLID_OK metadata. Retail Post entity 803 names leave_lift at
  (944, -444, -608). The native AI script events resolve named markers,
  request SDK movement and distinguish pending, arrived and failed.
  Touch goals check actor bounds, and explicit-radius goals check
  distance from the actor origin. A literal ICARUS SET_NAVGOAL waits
  on the native result. Failure stops the current translated sequence,
  including the caller of a joined task. A sealed native fixture now
  compiles AAS and verifies that an SDK actor walks from its spawn into
  the authored touch goal. The routed retail run with Jan remains open.
  The native skeletal reader validates GLA bone tables, hierarchy and
  packed local poses without copying the frame pool. Format and
  packing references are Raven/OpenJK mdx_format.h and matcomp.cpp
  at 260c59c2907187af555a676fe0cc798893bf7757. The retail humanoid bank
  referenced by Jan passed all 72 bones and 17,278 frames. Her GLM also
  passed 83 surfaces across four LODs, including hierarchy, vertex,
  triangle and bone-reference checks. The reader exposes LOD0 for
  native export. The skeletal-mesh command wrote Jan's default-visible
  surfaces as MD5, retaining source shader names. The Release renderer
  loaded 73 joints, 2,672 vertices, 3,371 triangles and 5,613 weights.
  Reconstructed bind vertices matched the rotated GLM positions within
  0.000003 units. The skeletal-anim command exported Jan's BOTH_RUN1
  range at 40 fps. The Release animator played all 26 frames on the
  converted mesh. The maximum global transform component difference
  against independently decoded, normalized GLA poses was below
  0.00004. Named skeletal-clip export now resolves animation.cfg beside
  the referenced GLA. Retail BOTH_RUN1 matched the numeric export
  byte for byte. BOTH_B2_BL___ emitted its three source frames in
  reverse order at 10 fps. The authored loop count is reported for
  future model-definition binding. The skeletal-skin command applies
  authored skin overrides and publishes native materials and images
  with the weighted mesh. Jan's retail default skin produced eight
  unique native material bindings, all resolved by the Release model
  loader. Named clip export can also add forward native root motion
  at a supplied speed, leaving the source joint poses in place.
  A Release fixture routed a native AI using Jan's retail mesh, skin,
  idle, walk and run. The model bound the synthetic root to the legs
  channel and used the authored Jan walk/run speeds of 55/200 units per
  second. The actor reached the fixture navgoal. Kejim Post gameplay
  entity 347 now binds the packaged SDK actor when all four converted
  assets are available. The retail scene compiled with shadowOpt 1 and
  Jan spawned at her authored location in the Release runtime. After
  diagnostic placement inside trigger 177, her contact enabled the
  lift. The normal approach, Jan's exit script, death-target dispatch,
  cinematic duplicate and visual qualification remain open.
  The updated retail Post scene compiled 182 bound materials and all
  three tripmine-switch destination collision models. In the loaded
  scene, developer activation of `q3_trigger_304` switched both panels
  and unlocked `q3_door_464` while it stayed closed. A subsequent explicit
  activation moved the door 144 units upward and it returned to its
  original position. The authored held-Use and doorway approach still
  need qualification.
  Retail brush export exposed a replace animation on Kejim's
  `flashscreen_base` material. A full-coverage opaque animation now
  replaces its preceding lightmap-filtered base while retaining later
  glow passes. The native fixture checks all five animation frames.
  Reproduce it with `tools/tests/jkx_icarus_use.py` after the native scene
  fixture. The hidden client may need to be stopped after the activation
  and map-load markers. The native script-runner target also schedules that
  fixture callback after a delay and executes it once despite repeated
  activation. The SDK saves its count, cooldown and pending flag.
  The asset-bound scene option `jk2-runners` emits supported retail runner
  entities and their callbacks as an adjacent native map script. The engine
  fixture verifies the alias, delay, count and activation flags, and checks
  that an unsupported callback is deferred. Retail Kejim Base exported five
  runners, including the source `scenario2` runner, and reported 49 deferred.
  The scene compiled without leaks, and the native JKX DLL compiled its map
  script and finished loading the map. The same scene option now also
  exports simple point relays with source aliases, targets, delays and
  waits. The SDK fixture verifies that a delayed relay reaches the
  translated one-shot runner and all three receivers. Random relay
  selection, team filters, and relay script callbacks remain open.
  The Windows Release fixture's `--persistence` check captures a pending
  runner in an isolated map-start autosave. Reload resumes the callback
  and a waiting native script thread, activates all receivers, and leaves
  the runner exhausted after one execution without rerunning map main.
  The same autosave captures the retail `mousie1` translation during its
  six-second wait. Reload preserves the early target activations, resumes
  the script once, and reaches the late target after the wait.
  The same fixture disables a relay before saving. After reload, the
  disabled relay rejects activation and delivers its target only after
  an explicit enable gate fires. A two-use counter consumes its first
  activation before that save and delivers its main target on the next
  activation after reload.
  The remaining gameplay targets and translation operations are open.
  Preserve the working reference runtime, local retail installations and saves.
  Keep layout-only and semantic changes distinguishable. No full rebuild,
  mod-runtime or campaign qualification is implied by the formatting foundation.

- [ ] **JKX-R06 - P1, reusable Q3-family converter.** On feature/q3-converter, rebuild
  conversion under src/tools/q3converter/ as a native engine tool, using idTech library
  classes and the existing tool-command registration pattern. Proposed command:
  q3Convert. Separate shared conversion from explicit game/format adapters;
  initial reference scope is Raven JK2/JK3. Qualify each additional title or BSP
  variant independently instead of assuming all Q3 derivatives are compatible.
  Share native compiler functionality with dmap directly; do not put
  conversion in the game DLL or load a campaign to perform offline conversion.
  Keep retail inputs read-only, outputs explicit and owned, processing bounded,
  progress/cancellation supported and diagnostics actionable. Integrate through
  jkx after converter operations and native output are qualified; no standalone
  executable, placeholder console command or UI shell alone closes this gate.
  The bounded world and native-prop triangle index now has a shared
  foundation on `feature/q3-converter`. Its standalone native fixtures
  passed there, and integration retains JKX's existing scene consumers and
  broader tests. The reusable branch now also exposes
  `trim-world-triangles` for point and projector trimming in full scene
  export. Its native fixture verified a triangle depth cap and emitter
  exclusion. The Release compiler accepted the scene-command translation
  unit. A retail runtime launch from that branch remains unverified.
  The first native RBSP component is implemented with actual idList scratch
  storage and no STL/inferred types. Native malformed-input/lighting-preservation
  fixtures pass, and all 45 JK2/57 JK3 installed BSPs validate against their
  recorded identities. Geometry/native scene export remains open. See
  [reader evidence](q3-converter-native-reader.md).
  Native surface/patch and collision-hull decoding now preserves source IDs,
  winding, lighting attributes and distinct Raven collision/opacity policies.
  Fixtures and all 102 installed-map decode checks pass. Native scene-file
  serialization and dmap/runtime qualification remain open; see
  [geometry evidence](q3-converter-native-geometry.md).
  The native `q3Convert model` command now serializes bounded LWO2 output through
  the engine filesystem. Writer fixtures and a hidden engine export/load check
  pass with accepted JKX metadata and quiet CFG. Scene/collision serialization,
  materials and converted-map gameplay remain open; see
  [native export evidence](q3-converter-native-export.md).
  Native `collision`/diagnostic `scene` export now emits brushDef3 collision,
  explicitly separated helper-material policies and optional model references.
  Fixtures and a closed-room native dmap/flood/collision check pass. Source
  portals, entities, patch collision, materials and retail-map qualification
  remain open; see [native map evidence](q3-converter-native-map.md).
  Immutable entity indexing now retains every ordered pair and emits a
  source-SHA-bound provenance report. Native player-start markers preserve
  authored poses; all 102 installed maps pass entity/start decoding, including
  Kejim's 3,596 source entities. A source-start-only room compiles through native
  dmap. Campaign entity behavior remains deferred; see
  [entity evidence](q3-converter-native-entities.md).
  Scoped PK3 access now reuses native unzip without mounting source archives.
  Generated integrity/failure fixtures and all eight retail archives pass;
  native buffer/stream reads match 100 shader-file identities. Engine extraction
  feeds the native scene/dmap fixture. Ordered source collections, shader
  interpretation, images and native material generation remain open; see
  [archive evidence](q3-converter-native-archives.md).
  Native shader records now preserve source lines/tokens, stages, duplicates
  and authored lighting metadata without flattening extended sunlight. Fixtures,
  all 100 retail shader files and an engine tool check pass. Library precedence,
  operation semantics, images and native material/light generation remain open;
  see [shader evidence](q3-converter-native-shaders.md).
  Ordered PK3 image resolution and strict native material planning/export now
  support opaque receivers, cutouts, selected overlays and native vertex color.
  All three converter test targets pass; a real Imperial panel passes native
  declaration parsing and independent image identity checks. The retail planning
  sweep supports 841 of 4,668 definition records; unsupported operations fail
  explicitly. Map-wide binding, remaining shader semantics, lighting export and
  rendered qualification remain open; see
  [material evidence](q3-converter-native-materials.md).
  The bounded native shader library now owns effective source bytes, preserves
  duplicate records and supplies automatic material lookup across ordered PK3s.
  Both retail libraries and 11 archive fixture cases pass; native client/server
  builds and fresh clangd checks are clean. Map-wide material binding and rendered
  qualification remain open; see
  [library evidence](q3-converter-native-library.md).
  Native scene export can now resolve used shaders and bind generated Q4
  materials by source shader ID, sharing material aliases. Unit fixtures preserve
  geometry/attribute bytes, and a hidden engine fixture loads the expected bound
  model and compiles its sealed room with native dmap. Failure checks preserve
  existing outputs and remove invocation-owned dependencies. Implicit materials,
  remaining shader operations, scene-wide image deduplication, retail scene and
  rendered qualification remain open; see
  [scene material evidence](q3-converter-native-scene-materials.md).
  Image-only materials now become explicit native diffuse plans when no authored
  definition exists. Scene aliases share their material, and `.image` provenance
  avoids inventing source shaders. Native fixtures, mixed-scene engine loading
  and two real Kejim image identity/parse checks pass. Full Kejim scene conversion
  now reaches unsupported authored `surfaceparm`/`q3map_nolightmap` operations;
  those fail without partial output. Remaining shader semantics and rendered
  retail qualification remain open; see
  [implicit-material evidence](q3-converter-native-implicit.md).
  Native render and per-side collision materials now share compiled surface
  feedback profiles. Authored material names, metal-step fallback and selected
  bake intent are retained without disabling native relighting. Fixtures cover
  distinct-profile aliases and helper opacity; native parsing/model loading/dmap
  checks pass. The retail planning sweep supports 1,492 definition records.
  Kejim probes now reach unsupported glass blend/detail operations; full scenes
  and rendered qualification remain open. See
  [surface metadata evidence](q3-converter-native-surfaces.md).
  Native material conversion now retains supported explicit blends and constant
  channels, enables detail stages and folds supported environment overlays into
  one native specular profile. Unit/engine fixtures and real security-glass/floor
  parser checks pass; retail planning supports 1,699 definition records. Kejim
  probes now reach unsupported texture modifiers and tessellation metadata;
  rendered/full-scene qualification remains open. See
  [material effects evidence](q3-converter-native-effects.md).
  Native material motion now supports bounded ordered scale/scroll/rotate and
  a reported temporal turbulence approximation, with source tessellation hints
  preserved. Native matrix evaluation and scene/compiler fixtures pass; the
  retail planning sweep supports 1,990 records. Kejim probes advance to further
  unsupported surface semantics. Full scenes, rendered appearance and campaign
  qualification remain open; see [UV evidence](q3-converter-native-uv.md).
  Native water surface flags and a temporal normal-expansion proxy now preserve
  coolant material intent; forcefield and baked vertex-shadow policies remain
  explicit metadata. Native fixtures/parser/compiler checks pass, and planning
  supports 2,075 retail shader records. Fluid volumes/gameplay, reflection,
  rendered deformation and further sky/stretch semantics remain open; see
  [fluid material evidence](q3-converter-native-fluid-materials.md).
  Retained-light decoding now preserves stable IDs, signed brightness, zero
  contribution, scale-independent ranges, style snapshots and authored targets.
  Native fixtures and engine inspection pass. Both Kejim maps retain all 301/385
  lights and resolve 22 spotlights each. The 102-map audit identifies two JK2
  target cases requiring an explicit policy. Asset-bound world scenes now emit
  native point lights and projectors with stable source IDs and time-zero
  states and honor explicit worldspawn ambient and used sky shader sunlight.
  The bounded Raven BSP ray query now supplies nearest opaque world-brush
  hits for opt-in offline point-light trimming. Escaped faces keep their
  original extent, and native emitter offsets preserve authored positions.
  Point-only conversion can also opt into the world-triangle index. Each ray
  uses the nearer brush or triangle hit. Escapes retain the corresponding
  original bounds, and trimming preserves the emitter and RGB values.
  A matched retail Kejim Post export reduced the bounds of 150 of 279 point
  lights relative to brush-only tracing. The other 129 bounds, all RGB values,
  all spot and surface lights and the world mesh matched. The maximum emitter
  displacement from output rounding was below 0.00001 units. This checks
  conversion geometry. Runtime lighting and performance still need comparison.
  An opt-in spotlight depth pass fits axial or single-plane oblique caps
  through the same world query while retaining the authored aperture and aim.
  Opt-in world surface projectors use authored shader emission and image
  color, with shared depth trimming. Moving and sky emitters remain open.
  Surface projectors now bind generated XY and depth attenuation images
  with black borders and stable JKX material names for runtime grouping.
  The legacy OpenGL material pass invalidates its scissor cache before the
  first receiver. The renderer contract checks the reset. A matched Kejim
  capture is still needed to verify the effect on clipped world pixels.
  Live surface, untagged and subgroup switches bypass their filters during
  grid probe captures.
  World scene export can opt into largest-first overlap grouping for authored
  static point lights and spotlights. Projected pairs use convex intersection.
  A matched Kejim Post export tagged 229 point lights and 17 spotlights while
  preserving world geometry, light parameters and projected depth falloff.
  The subgroup's visual and performance effects still need runtime comparison.
  The Kejim Post booth comparison remains open. The preport scene at
  `2eb601cf8` grouped red lights 379, 699 and 700, and kept 701 live. The old
  grouping tool centered its trimmed point-light radii on the authored
  emitter, so 701's tested X range started at 116. The renderer's trimmed
  box started at −20. The rebuilt converter tests the trimmed volume center
  and finds a 0.38% overlap with neutral light 1024, expressed as a share of
  the parent volume. With sublights disabled, all four red lights are now
  filtered. The exports preserve the four source RGB values. The comparison
  used the staged maps and the two implementations. Grouping policy remains
  an open lighting issue.
  Native scene export emits authored world areaportal brushes for dmap.
  Opt-in side fitting uses the matching native PROC to constrain both
  spotlight and surface projector apertures. The Release fixture verifies
  asymmetric fitting, transverse side-ray insets and rejection of stale geometry. Switch behavior,
  additional emitters and retail visual qualification remain open. The
  renderer now writes linear native probe atlases (metadata v8, pack v2)
  and retains the legacy layout for older grids. Probe capture snapshots
  game-owned render handles so actors, personal lights and temporary
  effects cannot contribute. The isolated JKX Release fixture verified
  entity and light exclusion and a successful six-probe bake. Full retail bake coverage
  and Vulkan runtime checks remain open.
  The CPU grid diagnostic samples the active packed or loose atlas in the
  owning area. The OpenGL bake-role fixture returned the same RGB
  (0.0176471, 0.0333333, 0.0176471) and 0.9375 valid weight for both paths.
  Cross-portal diagnostic blending remains open.
  The native retained-light writer can emit light entities independently of
  world geometry. Release fixtures verify byte-identical light output with and
  without bake-only points. `q3Convert light-refresh` checks the source BSP
  hash and replaces retained lights by source entity ID in a separate
  candidate MAP. A Release fixture verified byte preservation around
  retained entities and rejected duplicate, missing and foreign IDs,
  malformed entity boundaries and a mismatched source hash. The command
  regenerates retained lights with default authored settings or optional
  ray trimming. `group-points` recomputes subgroup overlap and
  `bake-only-points` reapplies source eligibility using the original map's
  light materials. A Release fixture verified byte-identical output with
  both flags and rejection when the flags were omitted. On the existing
  retail Kejim Base export, a default refresh reproduced the entire MAP
  byte for byte. A 32-unit ray grid at a 64-unit reference depth changed
  306 point lights and 11 projected lights, kept all 385 source IDs, and
  preserved every byte outside the retained-light entities. The candidates
  were compared offline. On retail Kejim Post, the historical 8-unit ray
  spacing at a 64-unit reference depth changed 251 point-light radii and
  all 22 spotlight caps. The comparison preserved 301 retained IDs,
  emitter positions, RGB values and the map text outside those lights.
  No point-light axis grew. Among the 251 changed point volumes, the
  median retained fraction of the authored volume was 40%.
  Dense ray tracing has a separate reference-work cap and keeps the
  existing memory limit. The converter now shares surface-light entity
  and material emission between full-map and standalone output, including
  mover bindings and the paths to both attenuation textures. A separate
  Kejim Post surface-lit map compiled before the 8/64 refresh. The refresh
  preserved all 405 projector IDs, including two mover-bound lights, and
  kept the remaining map text byte-identical. The two ray passes changed
  139 volumes, including 107 trimmed by the native-area pass. After the
  combined scene compiled, OpenGL portal flow assigned no area references
  to projector 6988 because its prelit apex was in solid space. Falling
  back to BSP volume insertion restored two global receiver interactions.
  At the matched area 11 view, the renderer submitted 28 lights with both
  groups enabled, 11 with surfaces alone, 17 with untagged lights alone,
  and zero with both disabled. The initial 1080p test used direct lighting.
  A subsequent bake of the same combined scene produced 2,064 valid probes
  from 4,105 positions in 15 areas. The Release runtime loaded all 45 packed
  chunks and preloaded all 15 areas. The requested 64 × 64 × 128 grid became
  160 × 144 × 208 in area 11 under the per-area limit. Two area 11 samples
  returned nonzero irradiance, and toggling the grid changed the frozen
  1080p view. The bake stays in the isolated test profile. Map-wide lighting
  quality remains open. The point diagnostic `q3Convert "grid-sample"`
  accepts an optional `neighbors` argument after the coordinates and
  normal. It reports the owner sample and the nearest eligible open
  portal blend. Kejim startup queries at the tested portal positions
  retained the packed owner samples because no portal was eligible.
  A sealed two-area Release fixture with a packed bake reported a
  neighbor weight of 0.5 at the open portal and 0.421875 16 units away
  on either side with a 64-unit blend range. Setting the range to zero
  preserved the owner sample. This camera-independent diagnostic does
  not qualify view-dependent GPU blending. The Python runner
  `tools/tests/jkx_all_live_bake.py` now qualifies an existing compiled
  scene under a fresh alias in an isolated profile. It verifies source,
  runtime and grid hashes and rejects existing output grids. The
  8/64 Kejim scene passed with all 706 authored lights on before, after
  and across a fresh packed reload. The bake produced 2,064 valid of
  4,105 probes across 15 areas and reloaded all 45 atlas chunks.
  The renderer
  recognizes the experimental `jkx_live_direct` material role. These lights
  obey the untagged-light control during play, appear in diagnostic sweeps,
  and are excluded from grid capture even during a sweep. The native policy
  fixture passed. `q3Convert light-layout-check` reads explicit historical
  Bespin profiles with `idLexer` and checks them against the installed retail
  BSP hash and its 370 retained lights. A Release invocation accepted a
  grouped row with two source IDs, independent radii and an emitter offset.
  It rejected a duplicate source ID, a mismatched hash, an invalid number,
  a trailing comment and a recipe. The explicit-profile check writes no map.
  `q3Convert light-layout-recipe-check` validates historical grouping, budget,
  coverage and shadowless settings separately. Release accepted all 12
  historical recipes against the installed BSP and rejected duplicate and
  unknown fields, invalid budget and coverage, and a mismatched hash.
  An optional receiver count samples model 0 by triangle area and retains
  interpolated authored normals and source surface IDs. The native fixture
  verifies repeatable positions, eligibility and resource limits. Two Release
  passes over retail Bespin each produced 4,096 samples and consumed 186,713
  geometry references. The recipe diagnostic also groups nearby lights only
  when every pair is color-compatible and clear in both directions through
  opaque BSP brushes. It retains stable source IDs, encloses the contributing
  volumes and preserves radius-cubed weighted RGB. The native fixture covers
  blocked pairs, transitive chains, energy and work-limit failure. Release
  produced 370 candidates without grouping, 368 at 64 units, and 326 at 128
  units on two runs. The ranking diagnostic scores the grouped lights against
  the sampled receivers, using a triangle BVH filtered by Raven opaque flags.
  It keeps key lights shadowed and selects remaining lights by marginal
  receiver coverage with deterministic source-ID tie breaks. The native
  fixture verifies occlusion, tie order and protected shadows. On retail
  Bespin, 4,096 samples and 18,853 opaque triangles produced 48 selected
  lights, including 32 keys. The 50% shadowless recipe removed shadows from
  8 of 16 selected fill lights on both runs. Grouping now also checks the
  opaque world triangle index used by ranking. The native fixture verifies
  that an opaque triangle blocks grouping across a brush-clear path and a
  non-opaque triangle leaves the pair eligible. Retail grouping counts above
  describe the earlier brush-only pass.
  `q3Convert light-layout-recipe-refresh` publishes grouped, ranked and shaped
  candidates. The retail 128-unit grouping and 48-light recipe with 97% sample
  coverage produced 48 independent XYZ volumes and 48 emitter offsets while
  preserving the original MAP bytes and all 370 bake contributors. Release
  `dmap noAAS shadowOpt 1` compiled the candidate in 26 seconds without a leak.
  The selected samples retained 97% of the original contribution before
  reshaping. After rescoring the new attenuation, the candidate retained about
  59% of the original predicted contribution. Visual quality and frame time
  remain unqualified.
  `q3Convert light-layout-refresh` requires a matching baseline built with
  `bake-only-points`. It validates the original light roles, preserves the
  source MAP bytes, and appends replacements using a separate direct-only
  material. The Release export kept all 370 retail bake lights and added a
  grouped replacement with independent radii and an emitter offset. It
  rejected an existing output and refused to stack a second layout on an
  existing candidate. The exporter registers and checks the direct material
  before publishing the map, so an immediate `dmap` sees its attenuation.
  A one-light retail diagnostic near spawn 439 compiled with `shadowOpt 1`
  without a leak or missing direct-light image. At the same camera pose,
  the direct light submitted 11 interaction surfaces and 20 shadow surfaces.
  The untagged-light toggle removed and restored it. No bake-only source was
  reported in that gameplay view. This establishes the gameplay role for
  the sampled light. A Release OpenGL comparison then baked three otherwise
  identical sealed rooms at six probes each. The direct-only ambient atlas
  matched the unlit control byte for byte after RGB decoding. A bake-only
  light at the same origin and intensity changed the atlas. The retail
  gameplay toggle also passed with that same rebuilt renderer DLL. Earlier
  client-only builds had loaded a stale DLL, which admitted the direct light
  into the capture. A retail full-map bake, matched visual
  comparison and the Bespin performance target remain open.
  `q3Convert surface-refresh` regenerates world projectors and attenuation
  textures by BSP surface ID in a separate candidate namespace. A Release
  fixture verified unchanged geometry and source assets, matching no-trim
  attenuation bytes, and rollback on an unknown surface ID. The command
  can trim depth against source brushes. On the retail Kejim Post ramp
  export, a 32-unit ray grid at a 64-unit reference depth regenerated 403
  world projectors and changed 63 beyond the material namespace. Both
  mover-bound projectors and their four attenuation textures matched the
  source byte for byte, as did the rest of the MAP outside world projector
  entities. A chained retail refresh also regenerated all 403 world projectors while
  retaining both mover-bound projectors and their original four textures.
  It verifies the actual inherited material names, which can predate the
  input map's current stem. With `trim-area-sides`, refresh validates the
  input MAP geometry CRC against its sibling classic PROC. The existing retail Kejim Post PROC
  trimmed 123 of the 403 world projectors during a combined depth and side
  refresh. Both ramp bindings and non-light bytes were preserved. A miniature
  fixture with a mismatched CRC published no outputs. Its matching PROC passed
  the identity check, but its source geometry could not exercise the fitter.
  Adding `trim-world-triangles` uses the same material classification as
  full conversion. The retail Kejim Post refresh indexed the same 70,252
  opaque triangles as full conversion, regenerated 403 world projectors,
  and side-trimmed 109 of them. Both ramp projectors and all other map bytes
  were preserved. Classification reads retail material plans and does not
  account for local edits to generated native materials. A separate Release
  build of the candidate loaded at 1080p and reached area 11. With the grid
  and other light groups disabled, projector 6988 reported two local and one
  global lit surfaces. Matched surface-on/off captures showed a visible
  response on the held rifle, while most of the view stayed dark. This
  verifies runtime interaction, with map-wide lighting quality still open.
  The opt-in `refresh-movers` pass regenerated both verified retail Kejim
  Post ramp projectors alongside 403 world projectors. Release confirmed
  unchanged non-light map bytes, mover identity, projector placement,
  binding and attenuation. The default pass still preserves the two
  complete bound-light records byte-for-byte.
  Surface and retained-light refresh can include opaque native static LWO
  placements in the shared light trace via `trim-static-models` on verified
  MAP/PROC inputs. The Release retained-light fixture kept all 301 Kejim
  lights and preserved the rest of the MAP byte for byte. Retained refresh
  also accepts `trim-world-triangles <retail base directory>` to classify
  world occluders using the same shader policy as surface refresh. Append
  `trim-static-models` to include both triangle sources in one trace.
  Full scene conversion can also take `trim-static-models <reference map stem>`
  after `trim-world-triangles`. The reference must be a converted MAP with
  matching source BSP provenance and a matching classic PROC. Hidden and
  scripted entities remain excluded. The reference placements inform ray
  occlusion only. The converter still emits the scene from the source BSP.
  The Release Kejim Post export admitted 113 opaque triangles from a
  rotated native prop and excluded its hidden copy. The same run rejected an
  absent provenance sidecar before publishing any scene for that request.
  Both refresh commands now copy the source map's optional script verbatim
  under the candidate name before publishing the MAP. The script can still
  reference the original scene's assets. A Release fixture verified rollback
  and destination protection, then loaded both renamed maps and observed the
  copied script running. Both refresh commands also copy the verified
  source BSP provenance sidecar byte for byte. A Release fixture checked
  destination conflicts and rollback, then verified that `grid-write`
  accepted both candidate sidecars and reached its compiled-geometry
  check. Compiled geometry and grids are built separately. Layout overrides and rebake
  integration remain open. A bounded native bake of the refreshed Kejim
  Post candidate wrote a three-chunk pack. A fresh Release process loaded
  all three chunks with matching settings and preloaded the single usable
  area. Both trial spacings yielded one relocated valid probe and 14
  invalid probes across 15 render areas. The candidate's classic PROC has
  zero draw surfaces in all 15 area models because the visible world is
  a separate static model. Use inline world geometry for the coverage
  qualification. The sparse pack verifies bake and reload only. A separate
  diagnostic copy added the converter's existing `inline-world` keys to
  the refreshed world entity and compiled with `shadowOpt 1`. Its 15
  compiled area meshes were populated. The native bake used size 64,
  64 samples, one blend and bounce, and a 32-probe area cap. It recorded
  212 valid probes (103 relocated, 29 near solid) and 101 invalid probes
  across all 15 areas. A fresh Release renderer loaded all 45 chunks and
  preloaded 15/15 areas with settings hash `0x5a853174`. Grid lighting
  quality and campaign-route qualification remain open.
  New `jk2-runners` exports default to inline world geometry. Explicit
  `inline-world` is equivalent, while `static-world` reproduces the separate
  world model. Generic exports retain their static default. A Release
  fixture compiled all four modes and verified matching area geometry
  for the two inline cases. To migrate a static scene, use a fresh output
  stem and rebuild its PROC and grid. Both modes can share a geometry CRC.
  Area-side fitting now checks for compiled draw geometry for inline worlds.
  Both full export and surface refresh rejected the empty-area Kejim Post
  PROC before writing outputs. A matching populated inline PROC passed
  surface refresh and trimmed 103 of 403 projectors.
  `tools/tests/jkx_area_sweep.py` prepares a single-load rotating camera
  CFG and summarizes the engine timing traces. The manifest records
  `map`, `area_count`, `proc_sha256`, and one `{area, eye, angles}` view
  for each native area. Use `--proc` with `--write-cfg` to prepare the CFG
  in the isolated profile, then use `--read-log` with the same manifest and
  PROC to read the results. The driver checks the observed area, camera
  position, rotation, and consecutive timing samples. An area 11 Release
  smoke collected 40 consecutive frames and reported 34 visible lights
  before rotation. This uses internal CPU timing with renderer metrics
  enabled. The [rebuilt 15-area pose manifest](jkx-kejim-inline-area-sweep-views.json)
  now has runtime evidence for every area. The first windowed sweep
  completed areas 0–9 and aborted during area 10 warm-up. A fresh process
  completed areas 10–14 with the same settings. A later windowed Release
  run completed all 15 poses uninterrupted, with the packed grid resident
  and 128 consecutive CPU samples per pose. Area 10 was slowest at
  20.15 ms mean and 21.88 ms P95. Five areas exceeded the 8.33 ms mean
  CPU budget. PresentMon produced no usable CSV, so external presentation
  timing and GPU-active measurements remain open.
  A separate Release startup confirmed 45/45 packed chunks and 15/15 resident
  areas. The sweep's optional `--require-grid` check requires the corresponding
  receipt in the timing process before accepting its results.
  The single-view per-light diagnostic can use `jkxPrepareLightSweep`
  before `sweepRenderLights "logs/kejim-lights.csv" 4096`. Preparation
  removes NPCs, their bound attachments, projectiles and legacy or
  rebuilt JKX spawners, then freezes game time. Use it in a disposable
  session and reload afterward. A Release Kejim Base smoke removed
  nine NPCs, six attachments and 35 spawners, reported zero remaining
  NPCs, and wrote one zero-light baseline row and one per-light row.
  The smoke used a fixed diagnostic pose. The portable
  `tools/tests/jkx_light_sweep.py` prepares the fixed-camera CFG and checks
  the run log and CSV together. Use `write-cfg` with the map, output CFG,
  and `--pose X Y Z PITCH YAW ROLL`. After a quiet, isolated Release launch,
  use `verify <log> --expect-lights <count>`. The validator requires a
  preparation receipt, a zero-light baseline and one consecutive frame
  per unique handle. A Release OpenGL run on the actor-free inline Post
  scene sampled 704 handles and one baseline. From the fixed exterior
  view at (-3277, -488.2, 771.2), 529 handles submitted a light. Peak
  single-light work was 64 interactions and 4,817 shadow triangles.
  These are per-frame diagnostic counts. Use `verify` with
  `--map-file <map> --write-attribution <new.json>` to join captured renderer
  handles to their native light entities and record the inspected MAP hash.
  Unowned handles and ambiguous names stay unresolved. A fresh Release
  run preloaded all 15 grid areas before collecting the same 705 rows.
  It attributed all 704 handles, including 403 surface lights. Retained
  light `q3_light_466` submitted 64 interactions and `q3_light_582`
  submitted 4,817 shadow triangles, the respective peaks at that view.
  Rotation with frozen game time remains a separate check.
  In an interactive JKX profile, `exec jkx_lighting.cfg` installs the
  reference lighting keys. F1, F2 and F5 toggle the three light groups.
  F3 and F4 cycle light counts and volumes. F7 cycles the documented
  debug HUD pages, F8 records the view and screenshot, and F10 toggles
  portals. This is an opt-in binding change for the active profile. The
  Release direct-run config loaded in JKX gameplay, and the console
  reported all eight expected bindings. The install plan places it in
  the JKX mod directory.
  See [retained-light evidence](q3-converter-retained-lights.md).
  Stage-less authored sky cubes now export through bounded JPEG/TGA decoding to
  native Q4 camera cubemaps, with face provenance and explicit fallback/failure
  handling. Original pixel/export/compiler fixtures and the real Kejim sky upload
  pass; planning supports 2,182 retail shader records. Rendered orientation,
  clouds, stretch semantics and full scenes remain open. See
  [native sky evidence](q3-converter-native-sky.md).
  Sinusoidal reciprocal texture stretch now uses native centred scaling, with
  an explicit identity rule for undefined exact-zero frames. Native unit and
  four additional matrix-evaluation fixtures pass. Other waveform kinds and
  rendered appearance remain open; see [UV evidence](q3-converter-native-uv.md).
  Sine/noise RGB and alpha waves now convert to native Q4 expressions, with
  deterministic noise and clamping. Native fixtures/evaluation pass; planning
  supports 2,635 retail shader records. Kejim probes reach square waves and
  one-shot image animation. Other waveforms and rendered appearance remain
  open; see [colour-wave evidence](q3-converter-native-color-waves.md).
  Periodic square/triangle/saw/inverse-saw colour waves now retain all 1,024
  source table samples using native snap tables. Units and 32 additional native
  expression cases pass; retail planning supports 2,770 records. Negative-phase
  lookup differences remain explicit; complete rendered scenes remain open.
  Texture stretch now shares all supported colour-wave generators without
  applying colour clamping. Thirty additional native UV cases and mutation
  checks pass; retail planning supports 2,798 records. Complete scenes and
  rendered qualification remain open; see [UV evidence](q3-converter-native-uv.md).
  Raven random-step waves now preserve millisecond phase and threshold semantics
  using a deterministic native table. Additional colour/raw-stretch fixtures
  pass; retail planning supports 2,813 records. Random-sequence/time-domain
  approximation limits and rendered qualification remain explicit in the
  [colour-wave evidence](q3-converter-native-color-waves.md).
  Native one-shot/loop/clamped image animation now retains ordered, deduplicated
  dependencies and evaluates through ordinary conditional stages. Native fixture
  conditions and image uploads pass; planning supports 3,036 retail records.
  Kejim Base advances to surface metadata, Post still needs billboard deformation.
  Rendered and scripted playback remain open; see
  [image-animation evidence](q3-converter-native-image-animation.md).
  Raven autosprites now bind native discrete sprite materials and preserve the
  authored ambient blend and alpha test. The exporter reduces affine 3×3
  full-UV patches to one quad and rejects unsupported billboard topology.
  Kejim Post exports 143 materials and compiles with `dmap shadowOpt 1`.
  Its native model retains all 16 billboard quads. Kejim Base still needs fog
  volumes. Rendered billboard appearance and campaign play remain open.
  Fog source decoding now validates brush and visible-side references and
  retains local or global scope, axial render bounds, the outward entry plane,
  shader RGB and opaque depth. All 102 installed retail BSPs pass the stricter
  reader. The Kejim Base probe confirms brush 4103, bounds (592, -1624, -200)
  to (1328, -912, -56), entry side 5 and white fog with depth 4000. Native
  local fog uses a native fog light with the source axial bounds and an
  oriented entry face. The exporter removes the matching source boundary
  polygons from the render mesh. The sealed negative-X fixture compiles
  with the native fog light. Kejim Base now exports 155 surface materials
  and its authored fog, but dmap finds a leak from player start
  (416, 792, 24) to the outside. Structural repair and rendered fog
  qualification remain open, along with global and non-axial fog support.
  Source BSP solid-cell reconstruction closes the Base leak. Material-bound
  world export clips each solid leaf path to bounded convex planes and emits
  opaque, shadow-free compiler brushes alongside the authored collision hulls.
  The former leak path crosses source leaf 5014, and the exported brush for
  that leaf contains the sampled crossing. Kejim Base and Post compile with
  ordinary flood validation and `shadowOpt 1`, using 3,060 and 4,699
  reconstructed brushes respectively. Native portals, gameplay and rendered
  lighting still need separate qualification.

## Plan archive and traceability

The [archive index](archive/2026-10-18/README.md) and
[relocation manifest](archive/2026-10-18/manifest.json) map every superseded planning
file to its retained location and the owning roadmap sections. The manifest binds
original Git content and migrated archive bytes. Historical design constraints
used by tests and UI requirement sources remain traceable; their paths and hashes
are updated without accepting or deleting requirements.

Keep new work in this roadmap. Put implementation contracts, investigations and
validation evidence in the relevant technical reference, linked from the task.
Add newly discovered gaps here with a stable ID and acceptance condition instead
of starting another competing plan.
