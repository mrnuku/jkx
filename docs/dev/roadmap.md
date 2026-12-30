# openQ4 development roadmap

> **Development status:** This document describes the current source tree and its evidence, not the contents of the latest available 0.15.0 package. The 0.14.0 release was withdrawn. See [release status](../user/release-status.md).

This is openQ4's single active development plan: where each area stands and what is still open. Each category's full checkpoints, acceptance conditions and evidence are in its own document under [`roadmap/`](roadmap/), linked from its section below.

- [Maintaining the roadmap](roadmap/maintaining.md): how to add, update and close work items.
- [Baseline and dependencies](roadmap/baseline.md): behavior to preserve and what depends on what.
- [Report and contribution traceability](roadmap/traceability.md): GitHub issues and PRs mapped to work items.

Status reconciled on 29 November 2026 against the task checkboxes, the UI register and each category's dated checkpoints. Uncommitted work and other branches are not credited.

## Progress overview

| Measure | Result |
| --- | --- |
| Roadmap tasks closed | **85 / 207** (122 open) |
| Categories | 21: 1 complete, 19 partial, 1 not started; the nine OPT decisions are not scored |
| UI requirements | 0 / 317 verified (120 partial, 197 pending); 0 / 358 migration variants and 0 / 7 final gates accepted |
| Quality frame-time gate | Failing: p99 of 7.30-8.40 ms on Vulkan and 9.25-10.90 ms on OpenGL against 6.67 ms (28 November) |
| Preset frame rates | Every tier meets its refresh class at 2560x1440 on GL and Vulkan; Ultra runs at 136-193 fps on GL and 123-198 fps on Vulkan on the reference laptop (29 November; [performance report](performance-report.md)) |
| Release acceptance | 0 / 4 REL tasks closed; 0.15.0 is the available release |
| [1.0 gate](roadmap/version-1.md#the-10-gate) | 2 / 34 gate tasks closed (proposed, not yet approved) |

Completion estimates are engineering judgments, accurate to about ±10 points, not measured effort; do not average them. See [completion estimates](roadmap/maintaining.md#completion-estimates).

| Category | Estimate | Closed | Main remaining work |
| --- | ---: | ---: | --- |
| [Governance (GOV)](#governance-and-baseline-evidence) | 100% | 3 / 3 | None; maintenance only |
| [High refresh (HF)](#high-refresh-presentation-and-input) | 82% | 6 / 9 | Quality p99 floor, physical latency and motion review |
| [Vulkan (VK)](#vulkan-rendering) | 88% | 5 / 8 | Driver breadth, pacing, HDR display check |
| [Ray tracing (RT)](#vulkan-ray-tracing) | 92% | 13 / 14 | Linux/second-vendor RT, Awakening, remaining stock-map Rule 6 breadth |
| [Modern rendering (REN)](#modern-rendering-engine) | 61% | 15 / 30 | Lighting ownership, dual-cube/per-face point-shadow caching, G-buffer GTAO/SSR, auto-PBR, transparency overdraw capping, IES lights |
| [Frame rate (FPS)](#frame-rate-recovery-and-performance-budgets) | 80% | 7 / 10 | 0.13.2 regressions, one stall, CPU cost |
| [Virtual reality (VR)](#virtual-reality) | 74% | 4 / 9 | Real-headset gameplay, comfort and budgets |
| [Android (AND)](#android-and-mobile-rendering) | 70% | 1 / 5 | Device breadth, setup upgrades, Quest headset |
| [iOS and visionOS (IOS)](#ios-ipados-and-visionos) | 68% | 0 / 6 | macOS CI Xcode runs, author signoff, real Apple hardware qualification |
| [User interface (UI)](#new-user-interface) | 31% | 2 / 11 | Toolkit, editor, migration and seven gates |
| [Retail and campaigns (Q4)](#retail-quake-4-compatibility-and-campaigns) | 75% | 1 / 9 | Full playthroughs, effect parity, save breadth |
| [Physics (PHYS)](#rigid-body-and-ragdoll-physics) | 98% | 5 / 6 | macOS, Android and real ARM64 hardware verification |
| [Multiplayer (MP)](#multiplayer-bots-arena-and-demos) | 55% | 3 / 26 | Human play, parity items, demos, splitscreen, Horde |
| [Audio and voice (AUD)](#audio-and-voice) | 80% | 0 / 7 | Listening, device and subtitle checks |
| [Controller (PAD)](#controller-experience) | 75% | 0 / 10 | Physical runs, keyboard, setup panel, feel reviews |
| [Platforms (PLAT) and packaging (PKG)](#desktop-platforms-and-packaging) | 55% / 92% | 0 / 5, 4 / 6 | Physical signoffs; update measurements |
| [Steam (STEAM)](#steam-integration) | 0% | 0 / 6 | Identity, licence and distribution decisions first |
| [Engine (CORE) and map tools (TOOL)](#engine-loading-safety-and-developer-tools) | 80% / 67% | 12 / 17, 4 / 6 | CORE-07 macOS/human check; glTF 2.0, SIMD/jobified anim & BSE, thread-safe CM/AI vis cache, idLib hygiene; Valve 220/TrenchBroom, dev profiler/inspector |
| [Deferred decisions (OPT)](#deferred-design-decisions) | Not scored | 9 decisions | Choose scope before any implementation |
| [Release (REL)](#release-qualification-and-completion-rules) | 55% | 0 / 4 | Other platforms, human reviews, signing, promotion |

## Priorities and sequence

**P0** establishes safety and evidence, **P1** closes gaps in the intended product, **P2** adds broader functionality and measured improvements, and **P3** is optional. Each delivery increment passes through the same stages; independent workstreams run in parallel.

1. **Baseline**, complete: current ownership, clocks, inventory and evidence agree.
2. **Product gaps**, in progress: player flows through the intended UI and runtime.
3. **Motion and rendering**, in progress: correctness, latency and frame-time budgets.
4. **Tools and broader quality**: authoring and runtime workloads meet their gates.
5. **Package qualification**: exact release packages pass the platform, device and human matrix.

Which stage each task belongs to, and the dependencies between workstreams, are in [delivery sequence and dependencies](roadmap/baseline.md#delivery-sequence-and-dependencies).

## The road to 1.0

Proposed 29 November 2026, awaiting the project owner's approval. 1.0 is a complete, supported replacement for Quake 4 on Windows x64 and Linux x64 with Steam Deck, with saves, settings and network play that later 1.x releases keep working. Default-on features must pass; opt-in features may ship marked *Experimental* or *Preview*. 34 of the open tasks form the gate, each to a stated scope; every other open task continues after 1.0. Three decisions remain: the interface's 1.0 scope, The Awakening's status and Windows signing. Releases keep their 0.x numbering until the gate closes.

Gate, decisions and version-number policy: [roadmap/version-1.md](roadmap/version-1.md).

## Governance and baseline evidence

Complete. Keep evidence and defaults aligned as later changes land.

Closed: GOV-01, GOV-02, GOV-03.

Checkpoints, acceptance and evidence: [roadmap/governance.md](roadmap/governance.md).

## High refresh presentation and input

Presentation is mature within its declared exclusions. The Quality p99 floor still misses, by 0.6-1.7 ms on Vulkan and 2.6-4.2 ms on OpenGL; physical latency, a motion review and a high-polling-rate input check remain.

- **HF-07** Establish supported frame-rate behavior. *P1, partial.*
- **HF-08** Late look and alternate views in play. *P1, partial.*
- **HF-09** High-rate input devices cost per frame, not per report. *P1, partial.*

Closed: HF-01, HF-02, HF-03, HF-04, HF-05, HF-06.

Checkpoints, acceptance and evidence: [roadmap/high-refresh.md](roadmap/high-refresh.md).

## Vulkan rendering

Stable on Windows x64, experimental on Linux and macOS. Authored material parity (VK-04), internal HDR and complex view composition (VK-05), measured submission/resource-lifetime optimization (VK-06), and capture/developer-diagnostics qualification (VK-07) are closed on Windows x64 NVIDIA/Intel. Open: driver breadth, visible pacing, and HDR display output (VK-08), which awaits a physical HDR display.

- **VK-01** Extend the supported driver/platform matrix. *P1, partial.*
- **VK-02** Visible presentation pacing. *P1, partial.*
- **VK-08** HDR display output. *P2, partial.*

Closed: VK-03, VK-04, VK-05, VK-06, VK-07.

Checkpoints, acceptance and evidence: [roadmap/vulkan.md](roadmap/vulkan.md).

## Vulkan ray tracing

Implemented opt-in as **Experimental** (`r_rayTracing 0` default keeps the unchanged Vulkan path); RT-01 through RT-06 and RT-08 through RT-14 are closed and qualified on Windows x64 (RTX 4060 + Intel Iris Xe fallback, including stock translucent/decal/2-layer blend/live-GUI/mirror parity, RT-coupled volumetrics with `r_useShadowMap 0`, shared-TLAS per-eye Stereo/VR RT, native PBR linear HDR parity, and RT-14 governance). Open: Linux x64, second-vendor RT GPU, Awakening `q4xbase`, and broader stock-map Rule 6 qualification (RT-07).

- **RT-07** Availability and lighting fidelity across maps and hardware. *P2, partial.*

Closed: RT-01, RT-02, RT-03, RT-04, RT-05, RT-06, RT-08, RT-09, RT-10, RT-11, RT-12, RT-13, RT-14.

Checkpoints, acceptance and evidence: [roadmap/ray-tracing.md](roadmap/ray-tracing.md).

## Modern rendering engine

Shared classic domains, TAA and dynamic resolution, post-processing, GTAO, parallax occlusion, opt-in character mesh refinement, filmic blue-noise output dithering, blue-noise Vogel-disk shadow PCF, adaptive shadow-map resolution tiers with VRAM-aware cache budgeting, screen-space contact shadows, perforated shadow density dithering with analytical skin subsurface scattering, environment-aware lit and absorbing raster smoke, auto-synthesized emissive-surface and in-world GUI fill lights, physically reactive surface-modifying decals, and selectable filmic tone mappers with scotopic adaptation and 3D color-grading LUTs are closed. Open: aggregate lighting ownership, combined-effect and performance qualification, platform breadth, shadowed volumetrics, depth of field, outdoor/stereo occlusion culling, dual-cube and per-face point-shadow caching, G-buffer GTAO and material-aware SSR, stock-asset auto-PBR with drop-in sidecars, screen-tile transparency overdraw capping, and IES photometric light profiles.

- **REN-02** Finish aggregate modern lit-frame ownership. *P2, partial.*
- **REN-03** Shadow production scope. *P1, partial.*
- **REN-05** Remaining PBR quality and portability. *P1, partial.*
- **REN-06** Probes, baked data and advanced effects. *P2, partial.*
- **REN-07** Remove demonstrated CPU/GPU stalls. *P2, partial.*
- **REN-09** Shadowed volumetric lighting. *P2, partial.*
- **REN-12** Depth of field. *P2, partial.*
- **REN-13** Dynamic depth of field in the campaign's cinematics. *P2, partial.*
- **REN-16** Software and hierarchical-Z occlusion culling for open scenes and stereo views. *P2, not started.*
- **REN-20** Copy-free dual-cube static/dynamic point-shadow split. *P2, not started.*
- **REN-21** Per-face point-cube cache invalidation. *P2, not started.*
- **REN-23** G-buffer-backed GTAO and material-aware SSR. *P2, not started.*
- **REN-28** Stock-asset auto-PBR classification and drop-in sidecar texture maps. *P2, not started.*
- **REN-29** Screen-tile transparency overdraw capping and cross-emitter particle batching. *P2, not started.*
- **REN-30** IES photometric light profiles. *P2, not started.*

Closed: REN-01, REN-04, REN-08, REN-10, REN-11, REN-14, REN-15, REN-17, REN-18, REN-19, REN-22, REN-24, REN-25, REN-26, REN-27.

Checkpoints, acceptance and evidence: [roadmap/modern-rendering.md](roadmap/modern-rendering.md).

## Frame-rate recovery and performance budgets

Presets are re-tiered to refresh classes and every tier meets its class at 2560x1440 on GL and Vulkan; the release gate, shadow-map cost and the low tiers closed on 29 November 2026. Open: the last equal-settings gaps against 0.13.2, one unexplained event-pump stall and CPU-side cost.

- **FPS-06** Equal-settings regressions. *P1, partial.*
- **FPS-07** Hitch catalog. *P1, partial.*
- **FPS-08** CPU-side renderer and game cost. *P2, partial.*

Closed: FPS-01, FPS-02, FPS-03, FPS-04, FPS-05, FPS-09, FPS-10.

Checkpoints, acceptance and evidence: [roadmap/frame-rate.md](roadmap/frame-rate.md).

## Virtual reality

PC OpenXR on OpenGL and Vulkan is qualified on the simulated runtime. Open: real-headset gameplay, comfort and frame budgets, physical stereo displays, headset detection on real runtimes and the VR menus read in a headset. Standalone Quest is AND-05.

- **VR-02** Real headset gameplay and comfort. *P1, partial.*
- **VR-04** Stereo frame cost. *P2, partial.*
- **VR-07** Stereoscopic 3D without a headset. *P3, partial.*
- **VR-08** Headset detection and automatic VR. *P2, partial.*
- **VR-09** The VR interface. *P2, partial.*

Closed: VR-01, VR-03, VR-05, VR-06.

Checkpoints, acceptance and evidence: [roadmap/virtual-reality.md](roadmap/virtual-reality.md).

## Android and mobile rendering

An experimental ARM64 GLES client with scoped device and emulator evidence. Open: device and lifecycle breadth, setup upgrades, mobile UI qualification and Quest on a headset.

- **AND-02** Real Adreno/Mali gameplay. *P1, partial.*
- **AND-03** Player setup and upgrades. *P1, partial.*
- **AND-04** Mobile UI and defaults. *P2, partial.*
- **AND-05** Standalone Quest. *P2, partial.*

Closed: AND-01.

Checkpoints, acceptance and evidence: [roadmap/android.md](roadmap/android.md).

## iOS, iPadOS and visionOS

In-tree Apple mobile engine/renderer/shell integration, SDL3 patches, shared external stereo panel seam, 12-language localization, unsigned CI workflow, IPA/bundle verification, player guides, and IOS-05 qualification tooling are landed with Windows x64 and Linux GCC contract/unit/Vulkan verification. Open: author consultation, macOS CI Xcode lane runs, physical iPhone/iPad/Vision Pro hardware reports, and signed sideload release packaging.

- **IOS-01** Adopt the port. *P2, partial.*
- **IOS-02** Shared engine fixes first. *P2, partial.*
- **IOS-03** iOS and iPadOS client. *P2, partial.*
- **IOS-04** visionOS window and 3D mode. *P2, partial.*
- **IOS-05** Apple devices. *P2, not started (checklist tooling ready).*
- **IOS-06** Packages and player documentation. *P3, partial.*

Checkpoints, acceptance and evidence: [roadmap/ios.md](roadmap/ios.md).

## New user interface

Many retained screens and HUDs run by default, but no requirement is accepted at product level (0 / 317; 120 partial). Open: the production toolkit and editor, full source-bound migration, input and accessibility, and the seven final gates.

- **UI-01** Complete production settings and essential pages. *P1, partial.*
- **UI-02** Text, input and accessibility. *P1, partial.*
- **UI-03** Complete player and multiplayer workflows. *P1, partial.*
- **UI-04** Full GUI corpus migration. *P1, partial.*
- **UI-05** Resolve visual policy conflicts. *P1, partial.*
- **UI-06** Finish the visual authoring editor. *P1, partial.*
- **UI-07** Full UI performance. *P1, partial.*
- **UI-08** Final cutover. *P1, partial.*
- **UI-09** Production toolkit and engine integration. *P1, partial.*

Closed: UI-10, UI-11.

Checkpoints, acceptance and evidence: [roadmap/user-interface.md](roadmap/user-interface.md).

## Retail Quake 4 compatibility and campaigns

The retail gap ledger is closed and saves write portable v5. Open: full campaign playthroughs, effect parity, broader restore graphs, platform and historical-save evidence, and campaign demos.

- **Q4-02** Complete stock campaign and mode transitions. *P1, partial.*
- **Q4-03** Remaining BSE/effect parity. *P1, partial.*
- **Q4-04** Awakening campaign closure. *P1, partial.*
- **Q4-05** Save failure recovery. *P1, partial.*
- **Q4-06** Portable saves. *P3, partial.*
- **Q4-07** Genuine historical save corpus. *P1, partial.*
- **Q4-08** Save cost and durability. *P2, partial.*
- **Q4-09** Campaign demo recording and playback. *P2, partial.*

Closed: Q4-01.

Checkpoints, acceptance and evidence: [roadmap/retail-and-campaigns.md](roadmap/retail-and-campaigns.md).

## Rigid-body and ragdoll physics

Enhanced physics is **default-on** (`g_enhancedPhysics 1` for fresh profiles, promoted 21 December 2026; upgraded profiles keep saved choices and `0` runs the unchanged legacy path with bit-for-bit identical workload digests); PHYS-01 through PHYS-05 are closed across Windows x64 and Linux x64. Open: macOS, Android and real ARM64 hardware verification.

- **PHYS-06** Promotion. *P2, partial.*

Closed: PHYS-01, PHYS-02, PHYS-03, PHYS-04, PHYS-05.

Checkpoints, acceptance and evidence: [roadmap/physics.md](roadmap/physics.md).

## Multiplayer bots Arena and demos

Bot traversal, broader navigation and demo reliability are closed. Open: human play and physical workflows, the reference-parity items (match flow, pools, modifiers, HUD, spectating, identity, moderation, discovery, movement), the demo container and workflow, splitscreen and Horde.

- **MP-01** Competitive framework release closure. *P1, partial.*
- **MP-04** Arena completion. *P1, partial.*
- **MP-06** Liquid extensions. *P2, partial.*
- **MP-07** Coupled prediction and rewind. *P1, partial.*
- **MP-08** Network and content interoperability. *P1, partial.*
- **MP-09** Bot combat strength. *P1, partial.*
- **MP-10** Buying rules and the buy card. *P2, partial.*
- **MP-11** Classic multiplayer ruleset. *P2, partial.*
- **MP-12** Casual match flow and voting parity. *P1, partial.*
- **MP-13** Map pools, rotation and the player queue. *P2, partial.*
- **MP-14** Rulesets, modifiers and presets. *P2, partial.*
- **MP-15** Competitive HUD and client options. *P2, partial.*
- **MP-16** Live spectating and casting. *P2, partial.*
- **MP-17** Player identity, persistence and ranking. *P1, partial.*
- **MP-18** Server administration and moderation. *P1, partial.*
- **MP-19** Server discovery. *P1, partial.*
- **MP-20** Movement parity and a ProMode-style option. *P1, not started.*
- **MP-21** One demo container and a compatibility registry. *P1, partial.*
- **MP-22** The player's demo workflow. *P1, partial.*
- **MP-23** Demo storage efficiency. *P2, partial.*
- **MP-24** Demo robustness and platform breadth. *P1, partial.*
- **MP-25** Multiplayer splitscreen for up to four local players. *P2, not started.*
- **MP-26** Horde, a co-operative wave mode against Quake 4's Strogg. *P2, partial.*

Closed: MP-02, MP-03, MP-05.

Checkpoints, acceptance and evidence: [roadmap/multiplayer.md](roadmap/multiplayer.md).

## Audio and voice

Implementation is far along but no task is formally closed. Open: listening, microphone and device checks, mobile memory, and dialogue and subtitle coverage.

- **AUD-01** Retail distance semantics. *P1, partial.*
- **AUD-02** Physical device and timing lifecycle. *P1, partial.*
- **AUD-03** Bounded decode and compressed streaming. *P2, partial.*
- **AUD-04** Surround and mod reverb. *P2, partial.*
- **AUD-05** Functional multiplayer voice. *P1, partial.*
- **AUD-06** Independent dialogue volume. *P2, partial.*
- **AUD-07** Dialogue subtitles. *P1, partial.*

Checkpoints, acceptance and evidence: [roadmap/audio.md](roadmap/audio.md).

## Controller experience

Built and qualified with in-process virtual controllers. Open: the on-screen keyboard, the setup panel, stock-menu rows, multiplayer captures, the feel reviews and every physical run; PAD-10 is optional.

- **PAD-01** The controller in your hands is the one in charge. *P1, partial.*
- **PAD-02** Stick aim that reaches full speed and turns quickly. *P1, partial.*
- **PAD-03** Aim assistance for controllers. *P1, partial.*
- **PAD-04** Gyro aiming on its own terms. *P2, partial.*
- **PAD-05** Typing with only a controller. *P1, partial.*
- **PAD-06** A complete layout and settings. *P1, partial.*
- **PAD-07** Controller setup and test panel. *P2, partial.*
- **PAD-08** Haptics and lights. *P2, partial.*
- **PAD-09** Controller families on real hardware. *P1, partial.*
- **PAD-10** Advanced and assistive input. *P3, not started.*

Checkpoints, acceptance and evidence: [roadmap/controller.md](roadmap/controller.md).

## Desktop platforms and packaging

Windows x64 and Linux x64/Steam Deck are first-class; macOS arm64 and Linux ARM64 are previews. Open: Steam Deck, ARM64 and macOS physical signoff, the next release's update-download measurements and the first in-place update between two signed releases.

- **PLAT-01** Linux x64 and Steam Deck hardware breadth. *P1, partial.*
- **PLAT-02** Linux ARM64 promotion. *P1, partial.*
- **PLAT-03** Windows ARM64 client. *P1, partial.*
- **PLAT-04** macOS arm64 release evidence. *P1, partial.*
- **PLAT-05** Apple renderer and packaging decisions. *P2, partial.*
- **PKG-05** Delta-aware channels. *P2, implemented, measurement open.*
- **PKG-06** In-game updater and content storage. *P3, implemented, first in-place update open.*

Closed: PKG-01, PKG-02, PKG-03, PKG-04.

Checkpoints, acceptance and evidence: [roadmap/platforms-and-packaging.md](roadmap/platforms-and-packaging.md).

## Steam integration

Not started. STEAM-01's identity, licence and distribution decision comes first; with Steam absent or disabled the game always runs the unchanged path.

- **STEAM-01** Identity, licensing and distribution. *P2, decision pending.*
- **STEAM-02** Optional platform-services layer. *P2, not started.*
- **STEAM-03** Rich presence. *P2, not started.*
- **STEAM-04** Friends, invites and joining. *P2, not started.*
- **STEAM-05** Deck and client conveniences. *P2, not started.*
- **STEAM-06** Detection and lifecycle matrix. *P2, not started.*

Checkpoints, acceptance and evidence: [roadmap/steam.md](roadmap/steam.md).

## Engine loading safety and developer tools

Loading safety, compilers, core map-editor tools (TOOL-01 through TOOL-04), and the CORE-08/09/10/11/12/13 loading, I/O, single-container `.oqcb` level-load cache bundles (`com_levelLoadModernization` promoted to default `1`), upload/shader pre-warming, resident mode-switching, and mip-streaming/LRU tasks are closed across Windows x64, Linux x64, Linux ARM64, HD/PBR, Awakening, and Android emulator checks. Open: macOS and human-session qualification for the unified game module (CORE-07), glTF 2.0 model/animation loading, SIMD joint blending with jobified pose/BSE emission and compact animation caches, thread-safe collision queries with deferred AI visibility caching, and core `idLib` allocator/atlas/spatial math/diagnostic hygiene (CORE-14 through CORE-17), Valve 220/TrenchBroom map interoperability (TOOL-05), and an opt-in in-engine developer profiler and live lighting/PBR inspector (TOOL-06).

- **CORE-07** One game module. *P1, partial.*
- **CORE-14** glTF 2.0 static and skeletal model/animation pipeline. *P2, not started.*
- **CORE-15** SIMD joint blending, jobified skeletal pose/BSE emission and compact animation caches. *P2, not started.*
- **CORE-16** Thread-safe collision queries, contact manifold reduction and deferred AI visibility cache. *P2, not started.*
- **CORE-17** Core `idLib` allocators, atlas packing, spatial math and diagnostic warning hygiene. *P3, partial.*
- **TOOL-05** Valve 220 `.map` and TrenchBroom authoring interoperability. *P2, not started.*
- **TOOL-06** Interactive in-engine developer profiler and live lighting/PBR inspector. *P3, not started.*

Closed: CORE-01, CORE-02, CORE-03, CORE-04, CORE-05, CORE-06, CORE-08, CORE-09, CORE-10, CORE-11, CORE-12, CORE-13, TOOL-01, TOOL-02, TOOL-03, TOOL-04.

Checkpoints, acceptance and evidence: [roadmap/engine-and-tools.md](roadmap/engine-and-tools.md).

## Deferred design decisions

Nine deferred ambitions, not promised features: higher simulation rates, GPU skinning promotion, further GPU features, broadcast, extra gametypes, Awakening's unreachable content, authored audio mixing, other titles and further Steam services. Promote one into a task with scope and acceptance before implementing it.

Checkpoints, acceptance and evidence: [roadmap/deferred-decisions.md](roadmap/deferred-decisions.md).

## Release qualification and completion rules

One frozen package per candidate runs the [release qualification](release-qualification.md) matrix; the Windows x64 0.16.0 candidate C3 passes it. Open: the other platforms' packages, human and device reviews, hardware lifecycle cases, signing and the promotion decision.

- **REL-01** Exact final-package matrix. *P1, partial.*
- **REL-02** Visual and human evidence. *P1, partial.*
- **REL-03** Lifecycle and failure matrix. *P1, partial.*
- **REL-04** Close only proven scope. *P1, partial.*

Checkpoints, acceptance and evidence: [roadmap/release.md](roadmap/release.md).

## JKX rebuild from the upstream baseline

[ICARUS bindings IB0–IB11](roadmap/jkx.md#icarus-binding-campaign) is open under JKX-R05 for JK2SP and JK3SP. IB0 established the logical baseline. IB1 passed both cold and cached travel chains. IB2 actor profiles await the next packed refresh. IB3 and IB4 passed spawner and behavior checks in both titles. IB5 covers cinematic cast discovery.

[Classic UI rework UI0–UI7](roadmap/jkx.md#classic-ui-rework-campaign) completed under JKX-R05. The [screen inventory](jkx-classic-screens.md) records 93 live entries and one separate host. [Qualification limits](roadmap/jkx.md#ui7-evidence-and-limits) cover physical input and unavailable services.

[Enhanced Encounters E0–E8](roadmap/jkx.md#enhanced-encounters-campaign) is complete for JK2SP and JK3SP under JKX-R05. Original encounters remain the default.

The [retail map export campaign](roadmap/jkx.md#retail-map-export-campaign) passed strict conversion and sealing on all 102 BSPs. Gameplay qualification remains separate.
The [ICARUS campaign](roadmap/jkx.md#icarus-campaign) verified 61 scripted map loads on Vulkan. Missing inputs and deferred callback owners remain documented separately.

Qualify runtime title selection and Yavin alongside Outcast using the [single-player evidence](jkx-sp-sourcemap.md). The opening and all three authored cinematic skips reach Rosh in Yavin1b. Native navigation and both tree strikes run. Keep companion crossings open.

Classic selects both campaign HUDs and the [Outcast multiplayer HUD](jkx-mp-sourcemap.md#classic-outcast-multiplayer-hud). Complete the [Academy Moves page](jkx-saber-source-inventory.md#deferred-academy-moves-page) with dual and staff saber support.

The [gameplay inventory](jkx-sourcemap.md#subsystems) links fourteen four-reference crosswalks, SDK ownership and [multiplayer findings](jkx-mp-sourcemap.md).

Authored-light subgroups now admit only overlapping point lights with matching
normalized source RGB. Spotlights remain independent. Canonical material-role
recognition was also corrected after the naming refactor, restoring the
non-persistent F5 subgroup filter. Both staged Kejim maps were refreshed
without changing light bounds or rebaking their grids. See
[retained-light evidence](q3-converter-retained-lights.md).

Saber flesh contacts now add the retail smoke emission alongside the shared
sparks for player and NPC attacks. The Pit contact fixture confirms actual
damage in both directions and supplies inspected 1080p captures. Parries
remain spark-only; the native smoke material is an approximation of retail
`blood_sparks` → `blaster/flesh_impact`. See [sourcemap evidence](jkx-sp-sourcemap.md).

Kejim's stable staged campaign now uses `jk2/kejim_post` and
`jk2/kejim_base` throughout export, compilation, transition and launch.
The incremental refresh reuses shared actor/weapon assets, validates both
fresh scripts before baking, and replaces superseded scene files without
keeping backups. Both packed grids were freshly baked and loaded in the
staged runtime; this closes the stale launcher-manifest repair, not the
normal-route campaign acceptance gate. See [sourcemap evidence](jkx-sp-sourcemap.md).

The [Jedi Outcast offline conversion evidence](jkx-jk2-offline-conversion.md)
tracks the retail BSP inventory, native export and compiler receipts, and
remaining campaign binding gaps. Offline geometry coverage and playable
mission qualification are separate acceptance checks.
The Kejim alarm, zap, and examination-bed callbacks now have native
bindings. The normal-input Post-to-Base route and Base exit remain
runtime acceptance gates.

The standalone repository uses `main` for JKX development and releases.
Local `upstream/openq4` tracks `upstream/main` for openQ4 integrations.
The original rebuild began on `jkx` at openQ4 commit `ef29a3c2`.
Earlier records use `main` for openQ4 and `jkx` for the integration branch.
`feature/jkx` and `codex/jkx-lighting-experiments` retain the previous port as
references. The separate
`feature/q3-converter` branch also started from that baseline and owns the reusable integrated Q3-family
converter rebuild. Shared corrections,
including the SDL Hungarian console-key fix, BSP compiler split correction and
OpenGL cull-state correction, are reviewed independently on
`feature/engine-fixes` before entering JKX. Creating the branches does not qualify
or import those fixes.

Branch ownership and port order: `feature/build-tooling` owns compiler/Python/
analysis support; `feature/engine-fixes` owns reusable engine corrections. Both
start at `ef29a3c2`. Integrate their qualified commits into `main`, then root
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

The native converter can inspect Raven's original light grid with `jkxQ3Convert
grid-info <BSP> <x> <y> <z>`. It reports raw time-zero ambient and direct RGB
and valid interpolation weight. The native fixture covers palette indirection,
light styles, sparse cells, and resource limits. Source-grid inspection is
read-only and independent of native rebakes. Release probes at the retail
Kejim spawn points matched independent BSP decoding. Post ambient RGB was
`(0.035418, 0.035418, 0.039114)` and Base was
`(0.202390, 0.202788, 0.206970)`, both at full valid interpolation weight.
The opt-in `jkxQ3Convert grid-write` command publishes loose native v8 ambient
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
- [ ] **JKX-R05 - P1, incremental port rebuild.** [Retained Jedi interface RU0–RU11](roadmap/jkx.md#retained-jedi-interface-campaign) qualified on Windows Vulkan with documented limits. [Gameplay cleanup CL0–CL11](roadmap/jkx.md#gameplay-cleanup-campaign) reviewed with an open restart failure. L0–L7, XL0 and U0–U7 complete. [XC11 stopped](roadmap/jkx.md#completion-campaign) after grouped qualification. Retain the 60% review per variant. [Q0–Q9](roadmap/jkx.md#q9-release-qualification) passed the Windows SP gate.
  Naming/class-layout follow-up completed: `docs/dev/jkx-naming.json` records
  the 39 class extractions/renames and retail-first runtime mappings. Kejim
  Post/Pit Release checks passed with existing numerical lighting and grids.
  Package/localization identity remains unchanged; incompatible JKX saves
  were removed without migration. See the existing SP parity evidence.

  JKX release identity is independent of the engine, ABI, save and converter
  versions. The manifest uses the release tag date or, for development builds,
  the commit date with `-dev+<sha>` and a `.dirty` suffix for tracked edits.
  Without Git history, use `SOURCE_DATE_EPOCH` or the current UTC date and
  `-dev+source`. The engine compatibility field still uses the openQ4 base
  version. See [packaging](release-completion.md#jkx-windows-player-package).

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
  The native `jkxQ3Convert light-overlap` command reimplements the map generator
  from `c18ea1ef3`, `8c5c3930e` and `0c08fff9f`. It writes one variant per call
  with 0–25 identical lights and the historical shadow and radius choices.
  The fixture map supplies spawn origin and yaw, emitter origin and material.
  A Windows Release run verified zero and 25 lights, one-third radii,
  shadowless output, mover freezing, repeatability and rejection of invalid
  counts and existing output paths. The source fixture remained byte-identical.
  The existing Artus Mine area 10 prefab also generated the 0-, 12- and
  25-light controls in an isolated profile. In a console CFG the command is
  `jkxQ3Convert "light-overlap" <fixture> <output> <count> <on|off> "<fraction>"`.
  Native `dmap savePath shadowOpt 1 noAAS` compiled all three controls.
  Their PROC hashes match (`f4ad60f2c4801a3e3766d8eb5d9be63731b01adcbb99c9ba4b339fc14cc0f7db`),
  and their collision hashes match (`d5062009ca546476758dafb98c94ba73cf14e03b533721ce199e6cf975764bcb`).
  The source prefab was preserved. The Python `tools/tests/overlap_sweep.py`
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
  The optional `exec controls.cfg` preset binds P to the native
  third-person toggle. JK2 gameplay retains its HUD and objectives in
  third person. Cinematics and private cameras still own their views.
  A Release fixture verified the loaded binding, an 80-unit change in
  camera origin, and visible HUD output against the same third-person
  pose with the HUD disabled. The native Kyle presentation exporter
  now reuses the converted retail Kyle mesh and walk clip, adds the
  gameplay locomotion and weapon clips, and resolves the retail
  right-hand attachment. A Release model fixture resolved 19 clips
  with the same 73-joint hierarchy. The opt-in `player_kyle`
  definition now uses the SDK player and its Bryar/E-11 inventory.
  A Release fixture reported idle, crouch, run and both firing poses
  and submitted the Kyle body and E-11 world models. The fixture
  expected walk but its run setting selected the retail run clip.
  Kyle selects the retail run and saber `BOTH_RUN2` gait and has native
  directional third-person crouch rolls. Armed humanoids select separate
  rifle-ready and relaxed poses. Locomotion parity remains open for
  matched retail movement and combat captures, including roll clearance
  and crouched firing.
  The [Outcast single-player sourcemap audit](jkx-sp-sourcemap.md) covers all 25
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
  archive. `jkxQ3Convert icarus-map-info` walks the literal closure from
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
  unresolved. `jkxQ3Convert sound` now exports a named retail sample to an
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
  `jkxQ3Convert icarus-translate` now emits native functions for straight-line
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
  marked `require_use` checks the held bit on player touch. Scene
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
  Export `jkxQ3Convert jk2-base-tube-effects <retail base directory>` before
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
  Export `jkxQ3Convert jk2-shield-pickups <retail base directory>` before
  converting either Kejim map. A Release fixture exported all nine
  authored shield records with their original models and acquisition cue.
  The isolated room verified +25 and +50 armor, the 100-point cap,
  availability at full armor, and the release of Post shield 22 through
  `spawn_radar_probes`. It used relocated items and diagnostic placement.
  The shields beyond the Base elevator still need retail-route testing.
  Export `jkxQ3Convert jk2-bacta <retail base directory>` before converting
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
  `jkxQ3Convert jk2-sentry-model` exports the retail sentry mesh, embedded
  material bindings and six authored clips into a native model declaration.
  The Release converter produced all six clips with matching joints, frame
  counts and rates. The shield clip's six exported poses match the power-up
  poses in reverse order. The native renderer loaded the MD5 mesh. The
  bundle also resolves retail muzzle tags `*flash1`, `*flash2` and
  `*flash03` to the three `Bone_muzzel` joints and their local offsets.
  The Release export verified all three joints against the MD5 mesh.
  `jkxQ3Convert jk2-sentry-sounds` exports nine retail cues with two native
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
  Export `jkxQ3Convert jk2-base-coolant-steam` before the Base scene to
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
  `jkxQ3Convert jk2-base-crystal-break`. A Release diagnostic lowered the retail
  pods through the authored sequence, damaged one with the native radius
  damage path, and verified that both byte-identical retail WAVs started
  once after the lethal hit. The unbound glass flash outlived the removed
  pod. Distributed bursts and bouncing metal debris remain unported.
  The cutter shutdown now has a nonsolid native model-switch target for source
  entity 146. Export both retail states with `jkxQ3Convert jk2-base-cutter-machine`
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
  stereo panning. Export `jkxQ3Convert jk2-base-lab-miners` after the shuttle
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
  their frame range to 0–1. `jkxQ3Convert jk2-base-generator` exports the shared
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
  The saber presentation update uses authored windups, strike transitions
  and returns across all three styles. See the [Kejim saber qualification](jkx-sp-sourcemap.md#kejim-saber-combat-and-presentation)
  for the tested moves and remaining campaign and damage checks.
  Pit now provides a standalone native duel against Tavion. Pursuit and
  level-five strikes passed the Release check. See the [Pit duel evidence](jkx-sp-sourcemap.md#pit-and-tavion)
  for pending defense, Force, combo and save checks.
  Tavion and Luke now bind retail voice profiles, including taunts, pain and
  death samples. Windowed Pit checks confirmed both taunts and death playback;
  generic soldier chase chatter no longer starves duelist taunts. Exact Jedi
  speech-decision parity remains open; see the existing SP parity evidence.
  Player and NPC sabers now share blade, halo, flare, trail, omni-light and
  scorch presentation, including throws. Pit checks confirmed all three light
  lifecycles and both NPCs' contact marks; see the shared-presentation evidence.
  The implemented non-saber arsenal now shares firing profiles, charging/muzzle
  presentation and projectile adjustments between player and NPC controllers.
  Forty-eight native mode checks and generic animation callbacks passed; full
  campaign tactics and per-model animation fidelity remain open in SP evidence.
  Player and NPC sabers now share blade, halo, flare, trail, omni-light and
  scorch presentation, including throws. Pit checks confirmed all three light
  lifecycles and both NPCs' contact marks; see the shared-presentation evidence.
  The implemented non-saber arsenal now shares firing profiles, charging/muzzle
  presentation and projectile adjustments between player and NPC controllers.
  Forty-eight native mode checks and generic animation callbacks passed; full
  campaign tactics and per-model animation fidelity remain open in SP evidence.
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
  values were set directly. A later [terminal-room check](jkx-sp-sourcemap.md#kejim-clearance-terminals)
  entered all three retail codes through player Use, verified bridge extension
  and field shutdown, and captured the combined symbol. The normal approach
  to the terminal room and the linked Post-to-Base route remain open.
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
  `jkxQ3Convert jk2-jan-lift <retail base directory>` extends an existing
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
  `jkxQ3Convert jk2-jan-booth <retail base directory>` extends the existing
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
  `jkxQ3Convert jk2-jan-armed` combines the Jan lift and shuttle guard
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
  officer (source 335). `jkxQ3Convert jk2-post-booth` extends the Base security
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

- [ ] **JKX-R06 - P1, reusable Q3-family converter.** Qualify [on-demand setup and enhancement](jkx-on-demand.md)
  using native jkxQ3Convert under src/tools/q3converter/.
  Separate shared conversion from explicit game/format adapters;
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
  The native `jkxQ3Convert model` command now serializes bounded LWO2 output through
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
  without bake-only points. `jkxQ3Convert light-refresh` checks the source BSP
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
  quality remains open. The point diagnostic `jkxQ3Convert "grid-sample"`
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
  recognizes the experimental `live_direct` material role. These lights
  obey the untagged-light control during play, appear in diagnostic sweeps,
  and are excluded from grid capture even during a sweep. The native policy
  fixture passed. `jkxQ3Convert light-layout-check` reads explicit historical
  Bespin profiles with `idLexer` and checks them against the installed retail
  BSP hash and its 370 retained lights. A Release invocation accepted a
  grouped row with two source IDs, independent radii and an emitter offset.
  It rejected a duplicate source ID, a mismatched hash, an invalid number,
  a trailing comment and a recipe. The explicit-profile check writes no map.
  `jkxQ3Convert light-layout-recipe-check` validates historical grouping, budget,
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
  `jkxQ3Convert light-layout-recipe-refresh` publishes grouped, ranked and shaped
  candidates. The retail 128-unit grouping and 48-light recipe with 97% sample
  coverage produced 48 independent XYZ volumes and 48 emitter offsets while
  preserving the original MAP bytes and all 370 bake contributors. Release
  `dmap noAAS shadowOpt 1` compiled the candidate in 26 seconds without a leak.
  The selected samples retained 97% of the original contribution before
  reshaping. After rescoring the new attenuation, the candidate retained about
  59% of the original predicted contribution. Visual quality and frame time
  remain unqualified.
  `jkxQ3Convert light-layout-refresh` requires a matching baseline built with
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
  `jkxQ3Convert surface-refresh` regenerates world projectors and attenuation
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
  `tools/tests/area_sweep.py` prepares a single-load rotating camera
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
  `tools/tests/light_sweep.py` prepares the fixed-camera CFG and checks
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
  In an interactive JKX profile, `exec lighting.cfg` installs the
  reference lighting keys. F1, F2 and F5 toggle the three light groups.
  F3 and F4 cycle light counts and volumes. F7 cycles the documented
  debug HUD pages, F8 records the view and screenshot, and F10 toggles
  portals. This is an opt-in binding change for the active profile. The
  Release direct-run config loaded in JKX gameplay, and the console
  reported all eight expected bindings. The install plan places it in
  the JKX mod directory. The SDK debug pages require the optional original
  `debug_huds.zip`. To restore them in a fresh stage, copy the archive intact
  to `.install/jkx/debug_huds.pk4` and restart the client. The archive contains
  eleven GUI files. On Kejim Post, `g_showDebugHud 5` displayed the timing
  graphs and reported 46 visible lights, matching the ordinary light counter.
  The FX page (6) reads the BSE frame counters and shows N/A for unmeasured
  texel coverage. AI Performance (8) samples the existing AI timers while
  the page is open. Sound (10) reports active mixer channels, portal checks,
  loaded samples and CPU-resident sample memory. OpenAL can retain the
  playback buffer after the CPU copy has been released. All three pages were
  checked in the staged Kejim Post runtime with the console profilers off.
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
  The editable brush-world path now retains authored collision brushes and
  omits reconstructed solid leaves at export. Mesh worlds retain the earlier
  sealing path. Two fresh Base exports matched byte for byte with 6,409
  brushes. Normal dmap flood validation still reaches `q3_light_19` at
  (-1684, -996, -88) through a 90-point leak trace. This blocks a fresh
  two-map setup until the opening is resolved. The entity is the flood
  endpoint and does not establish where the opening is.
  Post (6,694 brushes) and Pit (150) also matched across two scene exports
  each and passed the dmap flood check with no AAS or CM generation. Post
  used the previously compiled Base destination for its exit validation.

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

JKX-02 geometry trial: [textured native brushes and patches](q3-converter-native-map.md#textured-world-brushes-in-kejim) restore the Post wall and the Base console and tube housing. Q3 texture projection recovered all 67 previously UV-rejected surfaces on the two maps. Kejim Base also shed 35 duplicate split-face fragments after compilation verified their coverage and UVs. The nonblocking brush pass recovered the Post blue code and all 29 linked Base coolant faces. The earlier trial retained 9 and 190 surfaces respectively. The strict coverage trial left 9 Post and 89 Base surfaces. The current inspection LWO collects drawable triangle soup only; leftover planar fragments remain in the surface ledger. Resolve outstanding geometry coverage differences before promoting the conversion.

JKX-02/JKX-05 lighting follow-up: configured surface projectors reuse measured
fixture-halo housing clearance for their start caps. Kejim Post refreshed 245
of 405 projector starts and native shadows, preserving other lighting parameters,
geometry, collision and navigation. Matched corridor views retain floor lighting
and remove bright housing rims. The 14-area grid was held fixed for comparison;
no new bake, performance gate or campaign qualification is claimed. See
`q3-converter-retained-lights.md` for validation. Experimental fixture work remains separate.

JKX enhancement (experimental), JKX-02/JKX-05 model-fixture lighting follow-up: native fixture refresh derives
floorlight projectors from transformed model beam shells and source-attenuation
distance. Kejim Post converts three retained point lights into six heads (28
retained spotlights, plus 405 unchanged surface projectors). Matching native
shadows and the 4729-probe grid are regenerated in the stable staging tree;
source gameplay, collision and navigation are preserved. Supporting evidence
and approximation limits are in `q3-converter-retained-lights.md`. This does not
close campaign parity or lighting/performance quality gates; changes are uncommitted.


JKX enhancement, JKX-02/JKX-05: model-fixture lighting now uses a shared per-model
profile rather than source-point exposure matching. Floorlight instances share
range, spread, color, intensity, shadows and a lens-derived 50 Hz / 1% native
material pulse. Three Post fixtures refresh to six heads with matching native
shadows; unchanged campaign geometry/scripts and direct-light captures are
checked. The prior grid is held fixed; indirect relighting and visual tuning
remain open. See `q3-converter-retained-lights.md`. Changes remain uncommitted.


JKX-02/JKX-05 first-person shadow regression: restore the SDK player-shadow
control and scope receiver suppression to dedicated view-weapon materials.
Twenty declarations refreshed in place; world/NPC materials and lighting/grid
assets unchanged. Native checks and matched first/third-person Kejim captures
pass; supporting evidence is in `q3-converter-native-materials.md`. Uncommitted.


JKX enhancement, JKX-02/JKX-05 model fixtures: emitter placement clears solid
housing, and native masks derive from the original lens image/UVs. Matched
captures 85/87 no longer show the broad housing-shadow cutoff. Three fixtures,
six heads, native tests/Release and fresh converter diagnostics checked. The
existing grid is held fixed; a matching indirect rebake remains open. See
`q3-converter-retained-lights.md`. Work remains uncommitted.


JKX model-fixture enhancement: pulse strength increased to +/-5% at 50 Hz,
with unchanged mean brightness and projection geometry. Current runtime and
converter profile match; native checks pass. Changes remain uncommitted.


JKX enhancement, JKX-02/JKX-05: wall-mounted Cairn twin-head models now share
the model-fixture mask/clearance/pulse path with their own tuning row. All five
Post instances replace their five point sources with ten heads; combined scene
has eight fixtures/sixteen heads and matching native shadows. Installed JK2
inventory records 54 wall fixtures across four maps. Only Post is refreshed;
matching indirect rebake and the separate doorway hotspot remain open. See
`q3-converter-retained-lights.md`; work remains uncommitted.


JKX-02/JKX-05 current model-fixture grid: wall/standing brightness confirmed
identical without direction changes. Fresh Post bake completed and replaced the
prior grid: 14 areas, 4729 total / 2335 valid probes, 64.76 seconds. A fresh native
load confirms 14/14 areas. The previously pending matching fixture rebake is
complete; the separate doorway hotspot persists and remains open. Evidence and
artifact hashes are in `q3-converter-retained-lights.md`. No commit requested.


JKX-02/JKX-05 fixture association finding: the doorway hotspot is isolated to
retained authored spots 942/943, which remain beside the new masked heads after
point 716 replacement. Single-light volumes and pair-off captures confirm the
cause. Correct association of existing authored head lights remains open;
geometry/bounds evidence is in `q3-converter-retained-lights.md`. No lighting
output changes were made by this investigation.


JKX-02/JKX-05 fixture association audit: all 113 installed supported JK2 fixtures
checked before changing policy. Seven of 54 wall fixtures have resolved authored
spot pairs; two further wall cases have missing BSP targets. None of 59 standing
fixtures has nearby authored spots. Post duplicates are confined to fixture 261
(942/943); the other seven Post fixtures have no equivalent pair. Supporting
source evidence is in `q3-converter-retained-lights.md`; replacement policy and
runtime assets remain unchanged by this audit.


JKX-02/JKX-05 explicit map-light removal table implemented: the user-approved
`jk2/kejim_post` entries remove source spots 942/943 only after validating the
pinned BSP, expected source targets and replacement fixture 261. Native refresh
reports exactly two removals and retains all 16 masked heads. Shadows and the
14-area grid were rebuilt; the matched doorway capture confirms the duplicate
bright patch is gone, with overall doorway lighting still dark. Native tests
and fresh converter diagnostics pass. Evidence is in
`q3-converter-retained-lights.md`; changes remain uncommitted and unstaged.


JKX-05 actor/corpse impact regression (#88/#89, 2026-11-19): the shared JK2
weapon-impact resolver now includes actors and actor attachments, so blaster
and repeater sparks replace inherited Q4 material impacts there as they already
do on world receivers. Actor hits do not project wall scorch marks. Other
converted attacks select their own base impact rather than inherited Q4 flesh
or armor overrides. The ordinary Q4 resolver remains unchanged.

Release JKX module rebuilt and incrementally staged into the existing `.install`
with matching package/manifest checks. Background quiet windowed 1080p Kejim Post
checks launched real E-11 bolts against a living stormtrooper (health 10000 to
9980) and its settled ragdoll after a Bryar kill. Both captures show sparks
without the Q4 plasma cloud. Initial frozen-actor setup did not update collision
and was rejected; the accepted run leaves AI ticking with player notarget.
Local evidence: light-sweep profile `actor-impact-check.log`,
`actor-impact-alive.png`, and `actor-impact-corpse.png`. Fresh clangd reports no
errors; existing unrelated warnings remain. No maps, lighting, saves or retail
files changed. Changes remain uncommitted and unstaged.


JKX-05 #91 rifle-ready running regression: restore retail torso ownership of
the Motion reference bone across generated humanoid declarations, and use its
live blended transform for NPC ready/firing spine compensation. Refreshed only
11 existing model declaration files. Native rushing-stormtrooper checks confirm
movement toward the player with the rifle-ready torso and corrected posture;
bright final captures and source comparison are recorded in `jkx-sp-sourcemap.md`.
Release builds, native RBSP fixtures and fresh diagnostics checked. Other actor
behaviors remain outside this targeted qualification. Uncommitted/unstaged.


JKX-02/JKX-05 rectangular ceiling fixtures (#90/#92): identify four existing
authored spotlights associated with `impdetention/deathconlight` brush panels
and replace their volumes with orientation-aware rectangular, texture-masked
projectors. Keep the light count and neighboring fills unchanged. Native tests
and Release builds pass; matching shadows/grid refreshed in `.install` and
#92 verified with `r_showLights 3`, with a readable room capture. Detailed source
mapping, settings and evidence are in `q3-converter-retained-lights.md`. This
enhancement remains uncommitted/unstaged; no performance gate is claimed.

JKX-02/JKX-05 emission-mask experiment: native C++ material profiles export a
shared mask with source-image selection, black/white levels, exponent and
seamless Gaussian smoothing (1.25 source texels for this panel). The
`impdetention/light_white` profile removes gray housing; the corridor bank was
checked with its original 16x2 UV repetition. Ordinary materials are restored
after testing. Finite composition now preserves the original XY falloff and eliminates the
triangle-boundary spill in the corridor probe. The user-requested Kejim Post
application now replaces all 146 matching projection images in the stable runtime.
Surface conversion and refresh now derive the mask UV transform from each
emitting BSP face. Kejim Post uses the ordinary projector origins with zero
extra offset. BSP-pinned per-surface tuning remains available. See
`q3-converter-retained-lights.md`.

JKX-02/JKX-05 native body material policy: a source-material composite exclusion
list now routes compwall01 computers and the dish through ordinary native
diffuse/specular conversion, retaining dish cutouts while intentionally omitting
their composite effects. Three Post material declarations refreshed with reused
images; matched dark/light response checked. Existing masks and grid unchanged.
See `q3-converter-retained-lights.md`; uncommitted/unstaged.

JKX-02/JKX-05 current-input grid coherence: Post rebaked in 68.24 seconds using
the prior 4729-probe layout and one-bounce settings. Staged 14/14-area loading
and current input hashes verified; camera captures refreshed. The computer
lighting remains weak; no attenuation or intensity adjustment was made.

JKX-02/JKX-05 Kejim fixture masks: apply the existing UV-aligned or soft
rectangular projection to all seven authored emitting materials. Add masked
projectors to nine supplemental fixture materials across Post and Base.
Their thresholds are material-specific, and colored projectors sample only
pixels admitted by the mask. Supplemental projectors apply to static world
geometry with a usable UV fit. Curved panels retain their visual glow.
Grates, 512_512lights, gen_glow, glass effect stages and crystal fixtures
are outside this pass. Recessed emitters start the receiver trace past the
housing, and spread keeps the virtual apex behind the source texture.
Refresh matching native shadow data and grids in .install with
`convert_kejim_campaign.py --refresh-staged-surfaces both`.

The staged maps preserve the 405 Post and 707 Base authored projectors and add
294 Post and 247 Base fixture projectors. 119 faces keep their source visual
glow because one planar projector cannot preserve their UVs. The new fixture
lighting is an authored approximation with per-material strengths. Performance
and final brightness remain open for play review.

The Release native BSP fixtures passed. Background 1920x1080 smoke captures
loaded all 14 areas of each rebuilt grid. The local Kejim light-material
gallery records coverage by source material and map.

Follow-up: curved fixtures now project masks generated from their tessellated
faces. The side fitter preserves the emitting aperture of masked panels, and
the Kejim grid bake explicitly enables all three fixture levels. In Kejim Post,
the door frame and four-bar wall panel cast light from their retail glow maps,
and the long blue strip preserves its lamp intensity along the row. The
recompiled map and rebaked grid passed matched checks at captures #112–114.
The aperture fix restored coverage at #110 and #111, where the isolated lights
still cast faint light. The #110 diagnostic submitted 51 lights, up from 33.

The halo patches enter the SDK map checksum even though they use a non-solid
material. A render-only refresh left the staged collision and navigation files
with older checksums. Both maps now have matching PROC, CM, and AAS files, and
the surface refresh validates and publishes all three together. The grid bake
also rejects stale collision or navigation. Both map launches accepted the
compiled files without generating a collision fallback in the test profile.

F2 cycles the live Kejim light detail from Off through levels 1, 2, and 3.
Level 1 starts with the original surface projectors and fixture spotlights.
Level 2 adds lightpanel, lightpanel02, stair strips, and strut lights. Level 3
adds the remaining supplemental fixtures. The current default is level 1.
The baked grid includes every tier, and the bake and light sweep ignore the
live filter. F1 and F5 still control the separate retained-light groups.

JKX-05 movement and combat comparison, 22 November 2026. The staged Kejim
Post run selected BOTH_RUN2 on both channels. The recording diagnostic
logged seven boot sounds on emitter 2 over 1.95 seconds. Source events at
offsets 8 and 20 in Kyle's animsounds.cfg became native frames 9 and 21.
E-11 strafe fire selected BOTH_RUN1 and BOTH_ATTACK3. The camera routes
and encounter timing differed between engines, so these recordings cannot
establish visual parity. Guard 349 acquired Kyle, held TORSO_WEAPONREADY3,
fired and died. Neither a persistent patrol goal during pursuit nor the
first grey officer's gait was reproduced by that check. The scripted move
path now permits a visible enemy to request running and rifle readiness
while respecting an explicit walking order. Verify that path, loss of
sight, Jan, crouch aim and the first officer on a normal route.

Pit played standing fast-style alternating cuts, medium and strong returns,
and torso attacks during movement. In the controlled Luke encounter each
duelist acquired and damaged the other. Retail movement rules were compared
against CG_PlayerLegsYawFromMovement, PM_SaberKataDone, PM_SaberAttackForMovement
and the authored saber move table. Matched defensive reactions, interruptions,
damage timing and the distribution of Tavion's choices remain open.

Capture 118 and Quicksave2 isolate two additional issues. In the original
save replay, st_alert1 ran in place against world collision while scripted
movement had no goal entity and was issuing wander commands. Enemy sound
search could replace an active scripted destination. The protected NAVGOAL
now retains ownership, and a scripted state holding an orphaned wander exits
to the native combat state loop. On replay without player input the actor
moved 215 units in 3.4 seconds and targeted Kyle. No geometry or AAS changes
were needed. Kyle's spine uses the retail Ghoul2 local postmultiply convention
for the imported joints (view pitch, roll, yaw in local Euler order). With
the E-11 ready and idle, the grounded third-person capture shows the shoulders
level at the angle reported in capture 118.

JKX-05 Jan follow stride. Replayed Quicksave0 on Kejim Post with backward
player input aimed at Jan. Before correction the leg channel repeatedly
returned to frame 1 or 2 while she closed the distance. The converter now
emits native sync_cycle on her walking and running aliases. The repeated
input advanced through walking frames 11, 14, 17, 20 and 23, into running
frame 25 and through the loop. Both profiles retain their original footstep
commands and byte-identical animation files.

JKX-05 Kejim mission transition. Walking across the Post exit from save 1 loaded jk2/kejim_base. Save 2 had already consumed the trigger. Activating its surviving exit in an isolated copy produced a Base save that reloaded successfully.

JKX upstream integration, 22 November 2026. Reviewed the resolutions of
eb5689d64 and 1566652b4 against their parents. The latter integrated upstream
d9fe3dd5e. Both merges conflicted in the same twelve base language tables.
Moving the light counter into supplemental tables restored all twelve original
tables byte-for-byte to upstream. The JKX native module test now owns the
merged game and renderer ABI version checks. Feature tests retain their
interface and loader checks. Removing a bake-filter slot and swapping two VR
slots independently failed the renderer contract in negative tests.

The Windows clang-cl Release build including native targets passed and was
staged in .install. Background 1920x1080 captures showed the localized light
count in Kejim Post (49) and Air Defense (5). All twelve packaged translations
matched their previous values and occurred once each. The presentation check
also exposed an early return ahead of script-thread dispatch instrumentation.
Its probe now covers that return, and the SP/MP comparison checks the shared
effect code and the SP-only charge placement separately.

### JKX upstream integration, 11 December 2026

Merged openQ4 `9453fe45bc7a70cfd5b764626bdc2af94a4b816f` into JKX
`9693c0c53` on `main`. Reviewed the resolutions against both parents.
The unified SDK builds separate stock and JKX copies of `game_x64.dll`
from `src/game`. The merged game API is 67 and the renderer API is 41.

The Windows clang-cl Release build included the native tests. The full run
passed 361 of 362 tests. The remaining UI number fixture closed a document
twice. Routing closure through its owner passed all 41,726 checks and the
focused rerun passed 8 of 8 tests. Fresh clangd diagnostics found no errors
in the eight sampled translation units.

Staged matching binaries, packages and the JKX manifest in `.install`.
Isolated gameplay checks loaded Jan and stormtroopers on Kejim Post and
Tavion on Pit. Both maps exited cleanly. Stock SP and MP loaded the unified
module. These checks did not cover a full escort or multiplayer match.
The staged Kejim force-field collision material and NPC fall sounds still
report duplicate declarations.

### JKX upstream preparation, 11 December 2026

Previewed openQ4 `9453fe45b` from common base `d9fe3dd5e`, without merging.
The initial preview at `d33dc1ebb` had 85 conflicting paths. After `8d42934f3`
and `5ce496d9d`, 84 remain (184 text blocks in 80 paths and four deletions).
Windows runtime discovery now merges cleanly. The Windows clang-cl Release
client, GL renderer, stock SP and JKX targets built. The native export probe
reported game API 63. Desktop filename, staging, packaging, VR, loader and
negative slot checks passed on JKX. No merged binary has been qualified.

**Module and ABI review.** Upstream `22159d559` unifies the two SDK trees.
The preview leaves `content/jkx/meson.build` referencing three removed
variables. Switch to `game_binary_name`, `game_core_library` and
`game_module_defs_file` and gate the mod on `build_games`. Keep the JKX
module in its own directory. Use upstream's `game_layer.GAME_MODULE_STEM`
in `tools/build/jkx_runtime.py` and update the desktop fixture. Verify
`gameImport_t::mode` through the loader and both stock modes. Check clean
packaging without either legacy DLL.

Git silently inserts the JKX bake filter and HUD methods before upstream
video capture. Preserve the upstream vtable through `SetViewDepthOfField`,
append the two JKX methods and update the predecessor check in
`tools/tests/mod_module.py`. Preserve `GenerateEvents` after the three VR
services. Review the combined versions against game 66 and renderer 40 and
reject mismatched binaries. Twelve test paths conflict only on version
checks. Review the VR slot conflict separately and remove the redundant
version pin in the cleanly added `video_capture_contract.py`. Retain its
video slot checks. Keep exact version checks in the JKX module probe.

**Retired multiplayer files.** All four JKX changes already have counterparts
in the preview under `src/game`. Accept the four `src/mpgame` deletions once
these survive resolution. In `Game_local.cpp` register the filter in Init
and clear it on Shutdown before module unload. Keep
`client/ClientEffect.h`'s GetEffectDefHandle and `client/ClientMoveable.h`'s
GetModelDefHandle for the exact handle checks in LightGridBakeFilter.h.
Keep the clang-cl single-inheritance forward declaration of idClass in
`gamesys/Event.h` before callback member pointers are formed.

**Shared gameplay review.** Player.cpp has 30 blocks. Keep weapon wheel,
VR and multiplayer gates around their own inputs while retaining the JKX
selection, Classic HUD, Force movement, camera and teleport discontinuity
hooks. AI.cpp has 12 blocks. Keep authored target ownership and death
notifications alongside upstream simple-think removal. In AI_Move.cpp
preserve the no-chase guard, the paired AAS position and area, and the
script and duelist movement adjustments without applying them twice.
Weapon.cpp has ten blocks. Upstream already selects the world animator's
own index in PlayAnim. Keep that implementation and isolate JKX presentation
from stock effects. In Anim_Blend.cpp check separate position and axis
updates within a tick, inherited meshes, torso gestures and AF pose offsets.
Verify input, Jan's escort, Pit movement, animation and grid loading after
the merge. The current release tag remains on the split-module build.

JKX-05 equipment check, 23 November 2026. Kejim Base's suspended light
amplification goggles retain their retail height and use the N binding. The
Kejim Post mouse-droid room comparison used a fixed view in both engines.
In the central crate crop, mean display luma (0–255) went from 1.3 to 109.8
in OpenJK2 and from 7.3 to 112.5 in JKX. This qualifies the gain at that
view. Neutral diffuse amplification and separate native fog reproduce the brown
near wall and amber distance haze. Near/far RGB averages were (90,66,41) and
(187,109,18) in OpenJK2, and (81,62,44) and (188,110,22) in JKX. The goggles
fog does not cull portals.

JKX-05 optics check. In a 1920x1080 Kejim Post run, Page Up and Page Down
changed binocular horizontal FOV from 51.8 to 26.5 degrees and back. The
disruptor scope accepted the same controls, fired a charged shot and restored
the normal 92.3-degree view on exit.

JKX-05 Classic HUD. The converter publishes local Outcast HUD images and the JKX package supplies their materials. The gameplay HUD reads current player and weapon state. Kejim Post captures cover half, reference and double scale at 1920×1080, shield and health changes, the Bryar ammo display, and the strong saber style. The extended layout remains future work.

The Classic HUD uses the shared retail static5 scrolling layer on both dials, with static8 and static9 as their respective fixed layers.

JKX-05 saber defense and Tavion. Held swings now test nearby defending blades before resolving body damage. Clash effects and the five directional parries use the point on the attack segment. Strong style can break ordinary guards. Tavion keeps her style-five clips and can parry during windup, counter a normal parry, or use a butterfly against a low blade. Ordinary cuts use the native torso action with independent movement. Strike decisions use Outcast’s 300 ms prediction and saber reach. Ordinary ranged Force choices for Tavion are evaluated outside melee range; matching Kyle’s Force Speed has its own decision. See the Pit evidence for the measured exchanges and open differences.

JKX-05 shield impacts. The personal shield draws two joint-relative impact ripples for up to 500 ms using colors sampled from the retail shield image. Kejim Post diagnostic hits cover the shoulder, chest and overlapping hits. A fresh Pit duel captured Tavion striking Kyle at the head and the shield wave passing his thighs and boots.

JKX-05 reticle appearance. Use the nine installed Outcast crosshair textures with linear filtering and full source alpha at the projected hit point.

JKX-05 Classic datapad. A windowed Kejim Post check at 1920×1080 covered opening the mission page, switching through all four pages with a granted inventory, browsing Force powers and closing the datapad. The equipped Bryar and its ammunition were preserved. Muted OpenJK2 captures on Kejim Post supplied a reference for all four pages. Eight-frame captures confirmed moving static behind the icons on Weapons, Inventory and Force, using the retail gold, green and blue textures. The Classic datapad now shares the gameplay gauges, places them behind the retail frame, stretches the interface across the viewport, and draws the equipment selection strips and metal navigation arrows. Clearance-symbol presentation and localized layouts remain to be checked in play.

JKX-05 first-person weapon parts. All twelve tagged weapon views match the retail barrel counts and hand-tag positions across the fifteen source poses. Kejim Post ready and primary-fire captures cover the disruptor, heavy repeater, flechette and rocket launcher. The baton already carries its three animated pieces.

JKX-05 duelist behavior. Release Pit fixtures cover skill-scaled spawn health,
map health overrides, two-way saber damage and five matched input intervals.
The [source comparison and measurements](jkx-sp-sourcemap.md#november-24-implementation-and-measured-results)
track remaining melee, evasion and ranged NPC behavior differences. Whole-game
behavior parity remains open.

JKX-05 Pit saber qualification now includes three medium-difficulty spectator
bouts from each of four Luke placements per engine. Track both ledge
re-engagement cases, spacing, actor-specific movement, and remaining damage
and lock differences in the [Pit pursuit evidence](jkx-sp-sourcemap.md#pit-pursuit-and-npc-duel-spacing).

JKX-05 held saber moves now use the Outcast move table for player input and
Jedi decisions. The staged Pit bridge and walkway checks track every early
ordinary-cut replacement and sample both animation channels. Runtime checks
cover the seven directional inputs and mid-cut restore. Remaining contact and
animation comparisons are recorded in the [held saber evidence](jkx-sp-sourcemap.md#held-saber-move-controller-and-pit-playback).

JKX-05 held saber execution. Player input and Jedi tactics submit moves to one
controller. The Pit text fixtures check actual playback on both animation
channels, the first eligible tick for a chained cut, contact interruptions,
and save restoration. The staged contact suite also checks posed body depth,
reversed guard evaluation, and recovery from paired locks. See the [controller qualification](jkx-sp-sourcemap.md#shared-held-saber-execution).

JKX-05 Jedi duel decisions. Compare requested pursuit, defense and attack with
Outcast separately from animation playback. Keep jump clearance failures and
unfinished encounters visible in the [decision evidence](jkx-sp-sourcemap.md#jedi-combat-decision-order).
Allied follower checks now cover initial leaders, visible opponents and NPC leader
target assignments in Pit. Keep player-led target inheritance, alert-driven
acquisition under JKX-05. Luke now lands on the upper floor at both tested Pit rim placements in JKX and Outcast. See the
[allied target evidence](jkx-sp-sourcemap.md#allied-jedi-choosing-their-npc-leaders-opponent).
The staged Pit follower now inherits the player damage target in both attack directions. Remaining player-target edge cases are recorded in the [damage-target evidence](jkx-sp-sourcemap.md#following-the-players-damage-target).
The staged Pit follower now acquires an unseen player by gunfire. Remaining alert producers and the ceiling danger branch are tracked in the [Jedi alert evidence](jkx-sp-sourcemap.md#jedi-hearing-and-sight-alerts).
Jedi patrol, ceiling ambush, follow, combat and post-kill decisions now use one behavior clock. The staged cloak and save/load checks agree on the first eligible recloak tick. Jedi speech is owned by those behaviors. See the [dispatch and speech evidence](jkx-sp-sourcemap.md#jedi-behavior-dispatch-and-speech-ownership).

JKX-05 active Jedi decisions are qualified on the scoped Pit and Kejim fixtures. The [qualification record](jkx-sp-sourcemap.md#active-jedi-decision-port-qualification-on-41352d598) identifies the staged module, repeated encounters, unresolved external item dependency and limits of ordinary-gameplay coverage.

JKX-05 shared NPC ownership. Jan uses the registered jkxNPC class. Jedi and SDK-based Outcast droids inherit its actor script events, navigation fallbacks, voice profiles, facial animation and watch behavior. Converted guards and officers use the same base pending their dedicated AI port. The Kejim Post kejim_npc_runtime.py fixture checked Jan's spawnclass, voice binding, scripted follow distance and player leader. The staged Pit bridge fixture placed Luke 80 units below Tavion, recorded his next hit at 3.200 seconds, and ran through Tavion's defeat.

JKX-05 player weapon ownership. The common ranged weapon base owns raise/lower/idle, trigger processing, shot animation and firing timers. Kejim Post input produced three E-11 primary, five alternate and ten repeater primary firing cues on the staged Release build.

JKX-05 NPC weapon ownership. The NPC class handles Outcast attack events, burst and charge scheduling, attached muzzles, shot eligibility, projectile setup and weapon effects. The SDK supplies shared aim calculation and action execution. The Kejim Post weapons fixture drives player primary and alternate fire, replays Jan's firing window at the door marker and exercises a live guard against the player. Run tools/tests/kejim_npc_runtime.py with --weapons against the staged runtime.

JKX-05 stormtrooper dispatch. The native converter assigns the shuttle guard, base security officer and default Imperial officer to the new stormtrooper subclass. A fresh Kejim Post load verified the placed shuttle guard and Jan using the live SDK class registry. Both officer declarations were also spawned explicitly and checked. Jan's voice and follow script events passed. Normal generator-alarm spawning and squad tactics remain open.

JKX-05 stormtrooper decisions. The staged Kejim Post shuttle guard acquired the moving player at 2224 ms, selected an 887 ms attack delay and fired its E-11 without a scripted enemy assignment. A separate run verified Jan's scripted alternate-fire burst, both player E-11 modes, the player repeater and a designated guard shot. Native fixtures cover the suspicion threshold and firing cone. Trooper perception samples directed RGB from the retail BSP grid independently of renderer lighting. Squad orders, the first grey officer's decisions, and the generator encounter through its normal trigger still require qualification.

JKX-05 squad coordination. On Kejim Post at medium skill the shuttle guard spotted Kyle at 2224 ms. The squad selected the grey officer (source 350) as commander of nine members. At 3120 ms guard 349 received combat point 1481, then fired its E-11. During an isolated save/load check the moving guard retained its destination and resumed firing. Crossing trigger 320 by walking spawned one officer, four stormtroopers and one mouse droid. That crossing proves the spawn, while the subsequent generator battle through the alarm sequence remains open. The diagnostic player route query from AAS area 2377 to 1933 returned blocked. Officer combat movement, death-driven cover reassignment and return to duty still need separate observations. The native combat policy fixture checks blocked-lane responses, morale and combat-point selection flags. No Jedi behavior was extracted.

JKX-05 Kejim encounter qualification. The first grey officer (350) followed navgoal 101 under script control, acquired Jan at 7136 ms, pursued her and fired his Bryar. Nine distinct positions were observed in the follow-up run. The generator approach has a 64-unit lintel at door 362. Walking the dogleg and crouching under it takes Kyle from trigger 320 into the encounter without assigning any actor an enemy. The generator officer (193) commanded five members, four received distinct combat-point orders, and the officer and trooper 828 fired. Trigger 320 spawns squad 18 by touch. Jan's booth sequence has a separate entry: using panel 860 activates runner 319, which orders Jan to the booth and removes the alarm speaker if the base is alerted. The generator fight verifies squad 18; the full route through that panel and Jan's shutdown remains open.

JKX-05 unarmed flight. Outcast NPC_StartFlee first searches within 2048 units of the threat for reachable cover outside its PVS and at least 128 units from the fleeing actor. It falls back to three searches within 512 units, successively dropping the PVS, displacement and cover requirements. JKX now uses those priorities with native visibility, route and reservation queries. In the isolated generator disarm fixture, a controlled enemy assignment and SET_WEAPON removal produced retreat state 2 and a move to combat point 1194. The living officer moved between samples and fired no shots after disarm. The native decision fixture checks search precedence and radius cutoffs. The full booth alarm route and death-driven cover reassignment remain open.

JKX-05 cover ownership. The isolated shuttle reservation fixture kept a single authored combat point eligible and allowed both guards to engage. Actor 1476 received point 1481 while actor 349 remained active without it. After the fixture killed the owner, actor 349 received the same point, adopted it as its movement goal, and was alive at the final sample. This checks competition and death-driven reassignment using the staged module; the authored mission itself has other available points.

JKX-05 commander refresh. Squad membership validation now applies the same enemy-PVS rule to unalerted members during revalidation as during enrollment. Removing a member ahead of the active index preserves the scheduling cursor. The commander counts the live squad states at formation and each refresh; a stationary member at its assigned point can resume fire while a squadmate is moving. This covering-fire decision matches the ST_Commander source branch. The cover contention fixture exercises ownership and reassignment, but does not isolate that particular firing decision.

JKX-05 scripted squad eligibility. The converter and game module preserve both values of Outcast's SET_NO_GROUPS. The native ICARUS fixture checks both emitted calls. In the isolated shuttle encounter guard 349 fired its E-11 independently with the flag set, then joined a seven-member squad at 11,328 ms after the script cleared it. The exterior mounted gun also destroyed door 381 in a separate diagnostic run (1000 to -50 health, collision cleared). Jan remained outside in that run, which skipped the preceding approach. The uninterrupted lift and alarm sequence remains unqualified.

JKX-05 lost squad contact. ST_Commander dissolves the whole group before assigning the next member a maneuver after more than 180 seconds without sight. A member with a script-owned move or disabled chase keeps its order. Other members release their reservations and enemy, search from the reachable enemy navigation area or their own, and resume default behavior when they have no navigation area. JKX uses its native AAS graph for the search home and neighboring branches. The native fixture checks both strict timeout boundaries (10 and 180 seconds) and resets on fresh sight. In staged Kejim Post, the two shuttle guards last saw Kyle at 3,792 ms. Both received their decision at 183,888 ms. Guard 349 scouted, then searched from area 6433 because area 4336 was unreachable. Guard 1476 had no reachable area and took the default branch. This controlled test kept the guards awake and invulnerable outside the player's PVS. It does not qualify traversal of every search branch or the reason guard 1476 lost navigation.

JKX-05 trooper pain. At the shuttle, the player's Bryar wounded guard 349 three times for 14 damage per shot. He survived with 258 of the fixture's 300 health. Each hit reset his standing posture timer to exactly two seconds. That timer inhibits ducking while leaving his movement order active. The native fixture covers the commander's under-fire cover and retreat thresholds. Those individual cover choices still need an isolated gameplay observation.

JKX-05 generator approach. At the lower endpoint Jan was standing on converted vertical lift 384. The native floor, hull and support checks accepted a direct walk to leave_lift, but the platform navigation task discarded that route and reported the goal unreachable. A stopped platform now starts that validated walk when available. The staged --lift fixture places Jan at the authored boarding marker, drives the player onto the platform, lets its real endpoint trigger issue her exit order, and queries goal completion after the return begins. It passed. This isolates the lift from the preceding outdoor fight and subsequent alarm script.

JKX-05 alarm-to-generator encounter. In the staged --alarm-generator test the booth officer saw Kyle at 28,048 ms and ran to set_alarm. The alarm flag was set before Kyle used the console. Jan reached control_booth1, removed the alarm speaker, and started control_booth3 at 59,888 ms. Crossing trigger 320 then spawned all six actors. Four armed members received combat-point orders and both the generator officer and trooper 828 fired at Kyle. The booth officer was already commanding a squad and retained command when the equal-rank generator officer joined. The isolated generator test instead starts with officer 193 commanding. The fixture places Jan on the boarding marker and positions Kyle between encounters; the officer's detection, lift order, console activation, shutdown and squad spawn occur through game logic.

JKX-05 sleeping troopers. Lesser sounds now start the retail four-second shuffle window. After two seconds a subsequent sound can prompt the normal visual suspicion check. The native combat-policy fixture checks both strict timer boundaries and the restart order. This is verified in the decision fixture only. An authored ICARUS awake callback and a naturally sleeping Kejim encounter have not been qualified.

JKX-05 squad membership. The retail AI_ValidateGroupMember weapon filter excludes saber, thermal detonator and disruptor wielders from infantry squads. The native combat-policy fixture verifies those three exclusions and eligibility with a blaster, Bryar or no weapon. This is a policy check; the Kejim acceptance encounters exercise blaster- and pistol-armed members.

JKX-05 investigation without acquisition. Player movement now feeds Outcast's footstep alerts to the NPC senses at the movement-cycle boundary. In the staged --hearing check, ordinary dry-floor walking raised no alert. Running past the shuttle guard produced two audible minor events (256-unit radius, clear line of sight) at 3,568 and 3,904 ms. Both times guard 349 investigated without walking or acquiring an enemy. The fixture explicitly enables hearing because the guard's opening script ignores alerts, and uses notarget to isolate sound from visual detection. Ladder and wading responses have not been separately observed.
- JKX stormtrooper investigation now tests the actor hull at the alert, drops it up to 512 units, and searches vacant routed combat points when the hull cannot fit. This follows Outcast's NPC_ST_InvestigateEvent and NPC_CollectCombatPoints. The Release build and combat-policy fixture passed. The blocked-alert fallback still needs a staged gameplay observation.
- JKX-05 Kejim exterior lift. A dormant Jan moved down 0.88 units per 16 ms tick. Monster physics accumulated the individual velocities during the skipped evaluations, reaching -36,341 units/s and launching her 581 units up on wake. After dropping dormant push compensation, Jan boarded through the exterior scripts, received leave_lift at 119,584 ms, and walked to the static landing (924.03, -439.33, -639.75) with completed movement. This run protected Jan during the exterior shootout and Kyle was still mounted. It verifies the lift fix only. An independent exterior run found Jan below the shuttle before boarding.

JKX-05 exterior-to-generator encounter. The staged `--exterior-alarm-generator` run began at a fresh Kejim Post spawn. Kyle fought the shuttle and door squads, mounted the gun, destroyed door 381 and dismounted. Jan received the authored door, boarding and lift-exit orders, reached the lower landing, and shut down the booth officer's alarm after Kyle used the console. Crossing the generator trigger spawned all six actors. Officer 193 and troopers 819 and 828 received distinct combat-point orders. The officer and 828 fired. The fixture repositions an invulnerable Kyle between stations. Jan uses her ordinary health and mission AI throughout. In an earlier run she died fighting the door squad while Kyle waited outside. The fixture now gives Kyle covering fire during that encounter.

JKX-05 trapped unarmed officers. Outcast's NPC_BSFlee calls NPC_Surrender when movement fails even with the optional armed surrender policy disabled. On staged Kejim Post the generator officer moved to a combat point and withheld fire after disarm. In the controlled no-route case a grounded Imperial officer without AAS raised his hands, held the authored torso pose through its one-second deadline, and renewed the hold without restarting the clip or shooting. This exercises failed escape queries; ordinary level geometry causing the same response has not been observed.

JKX-05 partial detection. Outcast rates signed pitch and yaw changes over the target's movement command at one quarter weight. The staged shuttle fixture measured +0.015991 for positive yaw, -0.007996 for negative pitch and zero after input stopped. Guard 349 naturally acquired Kyle and fired. The native decision fixture held distance, lighting and speed fixed and checked that opposing turns can cross the cautious and realized thresholds. NPCs supply their simulated aim pitch and body yaw through the same rating; an acquisition caused solely by another NPC turning has not been isolated in gameplay. The staged Pit bridge duel also passed: Luke regained reach across 80 units of elevation, hit Tavion at 3,200 ms and won. All early cut replacements were accounted for.

JKX-05 covering fire. In the staged Kejim Post two-guard fixture, guard 349 acquired Kyle at the shuttle and fired four covering shots at his last clear position after he left sight. The fixture holds the shooter in place and assigns the other guard a maneuvering squad role. Loss of the second guard eliminated covering fire in an earlier run. Ordinary unassisted squad selection of this shot remains unobserved. Native checks cover personal and group sight expiry, close obstructions, and stale impact limits for rifles and explosive weapons.
A repeat with launch-direction logging recorded three E-11 bolts while Kyle was invisible to the guard. Each launch direction was within 15 degrees of the vector from the muzzle to the last clear position.

JKX-05 optional surrender. Outcast disables g_AIsurrender by default. A controlled staged Kejim Post rifleman stayed armed with the setting off. At 20 health, alone in his squad and under Kyle's crosshair, he dropped his E-11 and held TORSO_SURRENDER_START when enabled. The same single pickup survived his death. The heavy-weapon exclusions, distance boundaries and outnumbered NPC branch have native decision checks. An ordinary mission encounter causing optional armed surrender remains unobserved. Sharing the knockdown check with Jedi passed the Pit bridge fixture: Luke regained reach from 80 units below Tavion and hit at 3,200 ms. The sole early cut replacement was a recorded pain reaction.

JKX-05 Imperial patrol weapons. Outcast NPC_BSST_Patrol removes the held weapon model while retaining inventory. G_SetEnemy restores the equipped weapon on acquisition. The staged Kejim Post grey officer (350) hid the attached Imperial pistol while following his patrol order, acquired Jan at 6,576 ms, drew it and fired. A holstered weapon remains owned; disarm and surrender remove the attachment. The test observes the actual attachment and fire events. It does not establish parity of the officer's standing animation.
The first run assigned the officer combat point 1478 after he saw Jan. A repeat acquired her at 7,136 ms and pursued her directly through ten sampled positions. The fixture accepts either observed movement goal and still requires the patrol, draw and shot.

JKX-05 idle patrols. In a controlled Kejim Post patrol the stationary stormtrooper reached 17 distinct body headings and independently requested pitch changes. The calm officer stayed facing 180 degrees and played BOTH_STAND4 on both channels in all 24 samples. The guard's sight direction is measured from its view axis. Outcast's look-around probabilities and angles come from NPC_BSST_Patrol.

JKX-05 first playable stormtrooper port qualified on jkx. After the patrol pose and scanning change, the native combat-policy fixture passed. The staged shuttle guard acquired Kyle and fired. The first grey officer drew his pistol, pursued Jan through ten sampled positions and fired. The full exterior-to-generator fixture passed again with six actors spawned, three receiving orders and two firing. It uses mission triggers and moves Kyle between stations. Sleep timing and the commander's under-fire thresholds have fixture coverage. Optional surrender and firing at the last seen position were observed under controlled conditions.

JKX-05 default allied NPC behavior. BS_DEFAULT may relinquish the leader movement goal during combat. Explicit BS_FOLLOW_LEADER retains it and uses the retail firing cone. Follow distance and leader-opponent lookup belong to jkxNPC. The staged Kejim Post escort fixture measured Jan approaching 246.7 units, then holding her ground below an elevated Kyle within the horizontal backup radius. This qualifies approach and stacked-floor spacing. Default infantry combat arbitration beyond shot selection, scripted forced march, and the other states dispatched by NPC_BehaviorSet_Default still require separate parity checks.

JKX-05 scripted wait. The converter fixture translates BS_WAIT before BS_FOLLOW_LEADER and a named leader in the source order. In staged Kejim Post Jan approached 246.6 units, held below Kyle, stayed put when Kyle moved away during BS_WAIT, and traveled 191.3 units after the next follow order. A repeat on the preceding committed escort and combat changes passed Jan's door burst, the player's E-11, the generator alarm route (six spawns, three orders, two shooters), and the Pit bridge fight (Luke regained reach from 80 units below and hit at 10,000 ms).

JKX-05 scripted removal. NPC_BSRemove checks the player's potential visibility and activates target3 before freeing the actor after 100 ms. The native converter fixture preserves a spawner's removal target independently of its death target. In two staged Kejim Post trials a live actor behind Kyle remained present while in his PVS, survived switching to BS_WAIT before Kyle left, and disappeared after BS_REMOVE was reissued outside the PVS. Its third target switched on a test light. These were controlled script orders.

JKX-05 scripted no-clip movement. The ICARUS converter fixture translates BS_NOCLIP and preserves the order of subsequent commands. In the staged Kejim Post fixture Jan moved down through the floor to Z -226.61, held at the goal, then moved up to Z 8. Both script goals reported completion. On release she fell and settled at Z 0.5 across consecutive samples. The fixture exercises scripted orders, independently of campaign encounters.

JKX-05 default sleep. Outcast NPC_BSSleep calls G_ActivateBehavior(BSET_AWAKE) on an alert. G_CheckAlertEvents in NPC_senses.cpp actually compares both senses regardless of its flags. Stormtroopers use their own discovered-alert and shuffle branches. A controlled staged Kejim Post check found Jan stayed asleep in quiet, then a running footstep started the existing mission escort callback and set the follow distance to 200. An actor with BS_WAIT as its wake behavior switched to wait, while an actor without a callback stayed asleep. The native converter fixture covers the sleep command and the spawner's wake key. No awakescript key appeared in the 45 retail BSP entries inspected; the only SET_AWAKESCRIPT found in retail IBI files cleared the slot. The wake encounter is fixture evidence.

JKX-05 scripted cinematic behavior. NPC_BSCinematic advances the scripted goal, faces the watch target, and fires on SCF_FIRE_WEAPON. The initial staged Kejim test caught Jan walking toward Kyle instead of the mark behind her. With independent travel and facing she backed 175.4 units, reached the mark, and kept yaw zero toward Kyle. While advancing she kept BOTH_WALKBACK1 on her legs, played ranged_attack on the torso, and fired three E-11 shots. A separate stationary firing order produced eight shots; both release intervals were quiet. This is a controlled actor order during gameplay. On the same staged DLL the Pit bridge check observed Luke 80 units below Tavion at 624 ms, a Luke hit at 10,000 ms, and a completed duel with Luke defeated.

JKX-05 forced march. The retail Artus Detention warden script uses SET_FORCED_MARCH. In a controlled Kejim Post encounter a captive kept its goal while Kyle looked away beyond the scripted movement timeout, walked 32.1 units when targeted, and completed the goal after release. The torso held TORSO_SURRENDER_START while the legs switched between idle and walk. The native converter fixture checked both values of the flag. The Pit ambush and Kejim wounded-guard surrender checks also passed with the shared player aim trace. The authored Artus sequence remains unverified.

JKX-05 scripted jump. The converter accepts BS_JUMP. NPC_BSJump in the Outcast SP reference faces the goal, crouches, launches toward a calculated apex, and finishes the navigation task after the landing animation even if the landing falls short. In two controlled staged Kejim Post trials the trooper played BOTH_CROUCH1, BOTH_INAIR1 and BOTH_LAND1 and landed at X 293.52 for a marker at X 300. The second trial peaked at Z 40.0 from Z -63.75. A return jump completed after the actor switched from a running navigation order to BS_JUMP. These are level-ground trials. Unequal-elevation trajectories, interrupted jumps and midair save/load remain unqualified.

JKX-05 default search and wander navigation. Outcast draws an ordinal from the outgoing edges of a retail JNV5 node. The converter now verifies the BSP checksum, exports node position, flags and radius, and retains each edge's destination, cost, flags and order. The staged graphs matched all retail records for Kejim Post (239 nodes, 573 directed edges), Kejim Base (305, 720) and Pit (24, 57). Full Kejim conversion includes the graph. The waypoint-only refresh verifies the staged map identity and publishes about 11 KiB for Post independently of geometry, lighting or AAS. This qualifies navigation data only. Search and wander decisions still need gameplay qualification.

JKX-05 default search and wander. Staged Kejim Post exercised both ICARUS orders with a live stormtrooper. Search left waypoint 77 for 209, returned home, and chose 208 on its next departure. Wander followed 77, 209, 208, 209. The fixture checked its links against the staged retail graph, guard pauses against the 3–10 second interval and the actor's sampled positions during each pause. An earlier search exposed continued walking on a missing look-around clip. The retail humanoid table supplies BOTH_GUARD_IDLE1 only. The actor now releases the walking animation on either random outcome. A separate search test assigned Kyle as the enemy and observed the return to combat behavior. A home arrival with BS_WAIT in the lost-enemy slot switched to wait. These were controlled orders. Automatic search after losing a pursuit target, routing around temporarily failed nodes and mid-order save/load remain unqualified.

JKX-05 default flee. When no combat point is reachable, a disarmed Imperial now checks the outgoing retail waypoints in stored order against the recorded danger direction on each decision. The staged Kejim Post fixture removed combat points for the run and observed a guard move 404 units from its start without firing. It selected exits from waypoints 77, 209 and 208. A separate officer with no usable AAS route held and renewed surrender. This qualifies the temporary unarmed escape branch. Explicit ICARUS flee orders, armed reverse-course movement, and ground-weapon reacquisition remain open.

JKX-05 scripted flee. ICARUS translates BS_FLEE, and the NPC keeps this order until another behavior replaces it. Two armed guards received the order separately at Kejim Post waypoint 19. With danger southwest, the first chose the northeast edge to 156 and moved 157 units. With danger northeast and AAS unavailable to that actor, the second rejected its sole edge and moved 119.5 units away from the previous goal under native collision. Both accepted BS_WAIT afterward. The controlled test checks horizontal travel and direction. The preliminary placement at 225 triggered a retail trip mine and was excluded. The armed case where navigation succeeds after every branch fails the danger check still lacks a facing measurement. Retail dropped-weapon recovery also remains open.

JKX-05 flee facing. If every waypoint branch points into danger but the previous goal is still reachable, NPC_BSFlee negates the path yaw produced by NPC_MoveToGoal and keeps its forward command. The SDK was turning the actor back toward its steering point each movement frame. Applying the sign change at the JKX directional-turn call site preserves the AAS route and obstacle query. In the staged Kejim Post fixture the guard moved south with a northeast route, with four samples within 10 degrees of the mirrored heading. The normal exit and unavailable-route controls still passed.

JKX-05 capture goals. ICARUS SET_CAPTURE resolves the first live ordinary target name, including a converted navigation marker, and stores the capture entity and a deadline 100 seconds ahead. A missing target leaves the previous assignment intact and the script continues. The Kejim Post fixture used Jan, imp_go1, and office_back_door. After the failed assignment and a full save/load, the selected spawn ID and deadline matched. The fixture calls the compiled map function because ad hoc console functions cannot be restored from a script source file. The staged script-only refresh left all recorded Post map, collision, AAS and grid hashes valid. This qualifies goal assignment and persistence. The advance-fight decision loop remains open.

JKX-05 advance-fight. All twelve entries of the retail default behavior dispatcher can now be selected. In Outcast, BS_ADVANCE_FIGHT refreshes its capture goal but issues no travel command. A controlled staged Kejim Post order assigned imp_go1 and Kyle to a guard. Its stationary order completed, the guard fired zero shots through a friendly over 2.5 seconds, then five E-11 shots over four seconds with the lane clear. All three position samples were identical. The native ICARUS fixture verified the wait precedes the next instruction. Suppression against world geometry, alternate weapon ranges and task resumption across an interrupted order remain unqualified. Separate regression checks found Jan resumed following for 191.3 units after waiting, approached 246.6 units in the spacing test, and held below Kyle. The Pit follow-ledge fixture passed. Default combat decisions, follow branches, dropped-weapon recovery, automatic search after pursuit and mid-order restoration remain open.

JKX-05 follower target loss. NPC_BSFollowLeader clears a dead or untargetable opponent and shortens a long enemy-check deadline to a random 1–2 seconds. NPC_PickEnemy considers living visible opponents even before they wake. In the initial staged Kejim Post test, explicitly assigning a waiting trooper succeeded, but Jan's autonomous scan never visited him. SDK team membership begins at WakeUp. JKX now searches live actors with the team, visibility, range and target filters and retains source-slot order for distance ties. In the controlled armed-Jan run, the remaining deadline measured 1,283 ms at the sample, no E-11 shots occurred while the opponent was untargetable, and Jan autonomously reacquired and fired on him when targeting resumed. The fixture restricts Jan to this opponent to isolate the check from shuttle reinforcements. The escort-spacing and Pit ledge regressions passed. Hostile non-actor targets and replacing an out-of-range opponent remain separate checks.

JKX-05 ranged target replacement. Outcast NPC_CheckEnemy keeps a living opponent within weapon reach. After the follower's check deadline, an out-of-range opponent can be replaced by the nearest visible enemy within range. Without a qualifying replacement the original target stays assigned. A controlled staged Kejim Post run verified all four decisions with armed Jan and two guards: keep a reachable target, keep a distant target with neither guard inside 80 units, keep it during the check delay with the closer guard inside 180 units, then select that guard on expiry. The ranges came through SET_SHOOTDIST. The native converter fixture retained a fractional range of 180.5. The installed Outcast archives contain this setter in 21 distinct compiled scripts across Artus Topside, Cairn Bay and Cairn Reactor. These missions were inventoried only. Pit's follow-ledge fixture passed. The weapon range exemption for saber pursuit follows NPC_EnemyTooFar.

JKX-05 search order restoration. In staged Kejim Post, a footstep woke Jan into BS_SEARCH between waypoints. Before the fix she had a valid travel order and stayed at her spawn with neither animation channel running. Starting uninitialized locomotion channels let her move before the save. She restored at the same sampled position, reached home waypoint 209 and continued to 77. In a separate save during a guard pause she retained the deadline of 9910 ms on the game clock, walked from 77 to 208 and returned to 77. Both tests compared the behavior, home, goal and pending home callback across reload. The Pit follow-ledge regression passed. This qualifies search travel and guard-pause restoration in controlled encounters. Automatic search after pursuit and temporary routing failures remain open.

JKX-05 dropped rifle contact. Outcast g_items.cpp checks drop age and origin, an unarmed NPC with an enemy, pain, surrender and forced march before accepting an item. The staged Kejim Post test killed a donor stormtrooper, disarmed a second guard touching the actual dropped E-11 and gave him a living opponent. The guard remained unarmed during the first second, took the rifle at age 3008 ms and fired it when released from BS_WAIT. The separate optional-surrender test still observed one rifle after the surrendering guard died. NPC search and routing to distant weapons, other weapon types and pickup interruptions remain open.

JKX-05 weapon pursuit. NPC_SearchForWeapons ranks eligible drops in the PVS by squared distance and accepts either a navigation route or a clear direct hull trace. In staged Kejim Post a disarmed stormtrooper obeyed BS_WAIT with two live rifle drops nearby. On release he selected the closer rifle at 146.6 units, reached it and fired. In a second run another guard took his first choice. He discarded that goal, selected the remaining rifle at 364.9 units, reached it and fired after the other guard was removed from the firing lane. A third run withheld the actor's AAS and verified direct movement, pickup and fire at 146.6 units. An armed-Jan fixture on jkxNPC disarmed her, released her from BS_WAIT and observed her pursue a rifle at 147.8 units and fire it in alternate mode. The extracted movement hull query preserves the Jedi start-overlap check. In Pit, Luke started 80 units below Tavion, hit her at 10000 ms and the bridge duel ran through Luke's death. This qualifies E-11 pursuit in controlled encounters. Other equipment, blocked direct routes and save/load during a weapon pursuit remain unqualified.

JKX-05 recovered firearms. Seven controlled Kejim Post runs exercised E-11, bowcaster, repeater, DEMP2, disruptor, flechette and rocket pickups. A donor NPC dropped the fixture weapon on death. The disarmed receiver stayed unarmed at the early sample and picked it up at age 3008 ms. For the six additional weapons the runtime checked the bound world model and hand joint, the named firing path and one matching item after the receiver died. After moving the cheap eligibility checks ahead of weapon lookup, the repeater and contested E-11 pursuit were rerun on the final staged module. These are controlled pickup and firing observations. NPC ammo consumption, the full weapon-specific tactical decisions, non-firearm recovery and mid-pursuit restoration remain open. Q3_SetAltFire in retail changes the NPC script flag independently of its weapon. The current setter still requires an E-11 attack definition.

JKX-05 scripted weapon mode. The shared NPC firing path now honors SET_ALT_FIRE across weapon changes. On staged Kejim Post a disarmed guard accepted the order, picked up a repeater at 3008 ms, fired alternate projectiles and switched to primary projectiles on script request. The Kejim weapon fixture also verified Jan's scripted alternate E-11 burst, the shuttle guard's primary shots and player E-11 and repeater fire. Disruptor range and infantry cover-fire mode use the same selection and remain source-checked only.

JKX-05 lost-enemy search. ST_Commander now selects an Outcast waypoint and hands the search to the shared NPC behavior. Kejim Post, Kejim Base and Pit waypoint exports were compared to their source NAV files, including every route rank. Two staged Kejim Post encounters passed the three-minute loss threshold at 184896 ms after last sight at 4800 ms. With Kyle outside the waypoint graph, both shuttle guards selected and reached home 77. With Kyle at reachable waypoint 187, both selected 187 from waypoint 190. This verifies the destination decision. Arrival at 187 was not established. An explicit search finding an enemy enters BS_HUNT_AND_KILL. Automatic loss of an individual hunting goal and restoration during weapon pursuit remain open.

JKX-05 weapon pursuit restoration. A disarmed Kejim Post guard acquired the player through sight and started toward a dropped E-11 at 350.7 units. Saving mid-stride and reloading restored pickup ID 12153690 and the movement goal dropped_rifle. The first restored sample was 3.2 units from the saved position. The guard continued the existing order, took the rifle once and fired it at Kyle. The staged runtime passed without a save-format change.

JKX-05 stun baton recovery. Retail Pickup_Weapon equips a dropped weapon on an unarmed NPC. JKX had excluded the baton from selection even though the NPC weapon path could already use it. On staged Kejim Post the receiving stormtrooper acquired the donor's baton at age 3008 ms, bound baton_world_model to rhang_tag_bone, struck Kyle at close range and dropped one baton on death. The trace recorded one hit and five misses. This exercises pickup, attachment, melee contact and death drop. Baton-specific tactics and animation remain unqualified.

JKX-05 turret perception. In a controlled Kejim Post encounter, Jan in BS_FOLLOW_LEADER ignored friendly and neutral ceiling turrets at the same position. She selected the hostile turret and her E-11 reduced its health from 5000 to 4928. Direct acquisition passed. Inheriting a turret through the player's opponent record remains open. The Pit follower ledge fixture also passed after the shared perception change.

JKX-05 player opponent inheritance. Outcast G_Damage records the player's opponent, and NPC_BSFollowLeader accepts a hostile non-actor tagged as an enemy. In the staged Kejim Post fixture Jan's independent enemy scan was disabled and the new turret had no target within firing range. Jan had no target before Kyle fired his E-11. After his hit she selected that turret and fired at it. Its combined remaining health was 4892 of 5000. Friendly and neutral controls passed in the same run. The shared opponent record now accepts ceiling turrets. Alert acquisition still requires an actor as in AI_Default.cpp and NPC_behavior.cpp. The Pit follower ledge fixture passed.

JKX-05 default alert selection. NPC_BSDefault requests a discovered or stronger event with an owner. The shared sensory query now applies those requirements before range, sight and priority comparisons. A native fixture removes the owners of two danger events. The remaining discovered sound wins over the equally rated sight event, and the danger-only query finds nothing. The staged Kejim Post follower test independently checked direct turret acquisition and inheritance from Kyle after he fired. Expired-owner arbitration is verified by the native fixture only.

JKX-05 follower visual acquisition. NPC_BSFollowLeader gates its initial scan on confusion and gates alert-based acquisition on SCF_LOOK_FOR_ENEMIES. In a Kejim Post fixture with scanning disabled by script, Jan in BS_DEFAULT with no leader left a hostile turret alone. Assigned Kyle and BS_FOLLOW_LEADER, she acquired it and fired. With confusion active she ignored a fresh turret until Kyle hit it. Friendly and neutral turrets remained unselected.

JKX-05 waypoint 187 follow-up. Both guards retained searchGoal 187. The native path query reported a next point at (224, 327.65, 0), but the first hull trace to it hit world at fraction zero for both guards. The eye trace across the doorway hit q3_door_549. The mission scripts activate this no-touch mover under its authored name tower_door. In a second controlled run, moving Kyle away and activating the door raised it 120 units. The guards stayed at (184.41, 396.17, 0.04) and (159.21, 432.69, 0.04). Opening the door alone did not restore movement. Arrival remains open.

JKX-05 tower search isolation. A fresh guard starting at the earlier stall position ran through the open door, reached 187 and entered its guard pause. In the full encounter both existing shuttle guards remained blocked after opening. Removing the other NPCs, spawners and projectiles with killMonsters while retaining both guards let both complete their existing search orders. At 187 their first pauses were 6271 and 9324 ms. They needed no new orders or animation reset. The exact obstructing entity remains unidentified. Steering search travel along authored intermediate waypoints also stalled in the crowded case and was discarded. Both isolation controls passed on the original movement implementation.

JKX-05 default leader dispatch. In AI_Default.cpp, an idle NPC with an assigned leader delegates to NPC_BSFollowLeader after checking its own visual and alert rules. With ordinary scanning disabled, Jan in BS_DEFAULT ignored a hostile turret until assigned Kyle as leader. She then acquired the same turret while still in BS_DEFAULT. Script-owned movement and an active search keep their own goals.

JKX-05 crowded search control. Trooper 857 stood 0.6 horizontal units from the next AAS step at the tower door. Removing only that trooper left both searching guards stationary for another eight seconds of game time. Both reached waypoint 187 when the two guards were isolated from the remaining encounter. A single blocker at that step does not explain the stall. The cause in the intact encounter remains open.

JKX-05 unarmed follower facing. NPC_BSFollowLeader aims at the enemy only while armed. In staged Kejim Post, Jan aimed at the stormtrooper with an E-11. After disarm she retained the same enemy. Before the correction her forward vector had a dot product of -0.83 with the direction to Kyle. With the correction the dot product reached 1.00. The separate Pit follower ledge fixture passed.

JKX-05 leader loss. NPC_BSFollowLeader enters temporary stand guard when its leader disappears. Later ticks use the default dispatch until an explicit behavior order resets the temporary state. On staged Kejim Post Jan stayed at (420.65, -1796, -63.75) while Kyle moved away. Reassigning Kyle as leader let her approach 194 units with the temporary state still set. Reissuing the follow order cleared it. The hostile turret and Pit follower ledge fixtures passed. The initial guard scan finding an enemy on its random draw remains source-matched only.

JKX-05 deferred campaign encounter: Admiral Galak Fyyar. Resume boss implementation and qualification when porting Doomgiver's Shields (`doom_shields`, mission 20). In retail `assets0.pk3`, `maps/doom_shields.bsp` contains an `NPC_Galak` spawner named `spawngalak`, with `NPC_targetname galak_mech` and `NPC_target damage_level`. Qualify the encounter from its authored trigger through Kyle defeating Galak and the subsequent mission sequence. Carry the outstanding mixed-armor and antenna-only checks into this campaign work. Existing Pit shield checks remain evidence for individual interactions.

JKX-05 individual search reachability audit. Outcast NPC_HandleAIFlags consumes NPCAI_LOST when the enemy owns the movement goal. The local OpenJK sources contain the flag definition, read and clear, with no producer. NPC_LostEnemyDecideChase starts a search only for BS_HUNT_AND_KILL pursuing that enemy with a valid last waypoint. NPC_CheckEnemy can also enter this path when an enemy with hiddenDist leaves the PVS. An entity-lump audit of all 45 distinct maps in the installed Outcast assets*.pk3 found zero hiderange keys and zero radius keys on trigger_once or trigger_multiple. Galak Mech has a separate code-driven hiddenDist. NPC_BSRunAndShoot has a further conditional call based on failed-shot count. These paths do not establish an ordinary individual lost-goal search on Kejim. Squad dissolution has its own verified timer.

JKX-05 default infantry firing lanes. Outcast NPC_BSST_Attack accepts a damageable func_glass brush by SVF_GLASS_BRUSH. Its converted collision hull can carry a different material. On staged Kejim Post an unescorted Jan in BS_DEFAULT fired zero E-11 shots through an allied NPC and zero at a 5000-health solid panel. Setting the converted breakable_glass flag on that same panel produced six shots and reduced its health to 4940. With the panel removed she fired four more shots and damaged the stormtrooper. This controlled check exercises the shared lane decision and actual projectile impacts.

JKX-05 infantry fire during saber combat. NPC_BSST_Attack withholds fire when its target and that target's opponent both have sabers equipped. On staged Kejim Post Jan previously fired four shots during the three-second observation. With the rule enabled both Jan and an Imperial rifleman retained their targets and fired zero shots. Each resumed firing when the opponent switched away from the saber. The fixture controls NPC weapon and target state; it does not establish player-opponent tracking during an ordinary duel. Jan's door burst, guard fire, player weapons and the Pit follower ledge check passed. Retail AI_GetGroup is reachable from allied BS_DEFAULT combat; JKX squad membership and command currently require jkxStormtrooper. Allied squad coordination remains open.

JKX-05 allied default combat. Outcast AI_Default.cpp clears the leader movement goal before handing an armed ally to NPC_BSST_Attack. JKX now shares the infantry squad, combat-point and firing decisions with default allies. In the staged Kejim Post firing-lane fixture Jan joined a higher-ranked ally, took command after its removal and updated the squad clear-shot time. Across the friendly, solid, breakable glass, clear, saber-duel and released phases she fired 0, 0, 5, 5, 0 and 6 shots. Jan's scripted door burst, player E-11 and guard fire passed. At the shuttle a guard inherited the other guard's reserved point after its death. The Pit follower reached the upper ledge. Allied movement between reserved positions in an ordinary encounter remains unverified.

JKX-05 allied combat-point ownership. Two Kejim allies with Kyle assigned as leader, a common enemy, and one available combat point reproduced the failure to reserve cover. Both the SDK point-selection check and the per-frame release check treated any assigned leader as the owner of movement. The Outcast default combat decision now controls both checks for JKX allies. In the staged controlled encounter the first ally held point 1481 until death, and the survivor closed 308.7 units on it before receiving an explicit follow order. The order released the reservation while preserving Kyle as leader. The Kejim escort and Pit follower ledge checks also passed. In the separate exterior mission trace, Jan received scripted goals for the shuttle, door, lift and alarm console; that route does not establish autonomous allied cover selection.

JKX-05 search contact dispatch. In NPC_behavior.cpp an explicit search switches to BS_HUNT_AND_KILL on enemy contact. On subsequent decisions NPC_BehaviorSet_Default dispatches that state to NPC_BSDefault. Both staged Kejim allies previously reached the named state but neither could reserve cover. They now share the default infantry decision after contact. The survivor closed 308.7 units toward the reassigned point and released it on an explicit follow order. The failed-shot search condition in NPC_BSRunAndShoot requires cantHitEnemyCounter to increase during NPC_StandTrackAndShoot. The only Outcast increments in the local codeJK2 sources are commented out. G_SetBoltSurfaceRemoval writes an entity number into the same field on a separate BoltRemoval entity. No ordinary Kejim failed-shot transition was found.

JKX-05 crowded search diagnosis. The local avoidance query at the tower returned no route for either shuttle guard. Its contacts included actors 857 and 783, the other searcher and AAS wall edges. Opening the door while Kyle was elsewhere left actors 857, 783 and officer 350 dormant with live search orders. Before removing any NPC, waking the four sampled crowd members let all three dormant actors pass the door and moved both shuttle guards into the tower. Guard 349 recorded arrival during this interval; 1476 entered the room and recorded arrival in the next interval. The original isolation setup kept only the two witnesses awake. Retail NPC_Think continues to schedule active search behavior when the player leaves the room.

JKX-05 crowded search arrival. JKX keeps a living, visible NPC with an active explicit or temporary search scheduled when the player leaves its connected area. Ending or replacing the search restores ordinary dormancy checks. On staged Kejim Post the shuttle squad lost sight at 4800 ms and dissolved at 184896 ms. Opening the tower door let both guards reach waypoint 187 with the door crowd intact and both guards reporting neverDormant=0. The fixture no longer wakes the doorway actors or removes blockers to obtain arrival.

JKX-05 scripted jump across unequal elevations. On staged Kejim Post a trooper jumped from Z -63.75 onto a 48-unit platform. A midair save and reload reproduced the same position (435.39, -1796, 42.30), airborne clip, and landing (308.03, -1796, -15.74). The navigation task completed on both runs, and the return order landed on the lower floor. Reloading the same save and ordering BS_WAIT cleared the jump phase, goal and completion marker. Setup runs from a named script in the isolated profile so the SDK can recompile its source during restoration. This test exercises the shared scripted behavior with a trooper.

JKX-05 pending scripted fire. Outcast Q3_SetFireWeapon stores SCF_FIRE_WEAPON independently of the equipped weapon. At the staged Kejim Post door Jan previously rejected the command while disarmed. In the corrected controlled run she accepted it, fired zero shots while unarmed, fired three alternate E-11 shots after rearming and playing the upper attack animation, and fired zero after release. The ordinary door burst in the same fixture produced three alternate shots. Player E-11 primary and alternate fire, repeater fire and the enemy guard's E-11 also passed.

JKX-05 cinematic actor handoff. Kejim Post places Jan with both cinematic and passive set. The SDK cinematic bit keeps the entity thinking during cinematics and remains set throughout gameplay. JKX combat, follower acquisition, search and cover checks now treat an active camera, a cinematic behavior order or the still-passive cinematic actor as owning the behavior. The explicit default order releases passive mode. The mission separately enables perception and clears ignore-enemies. In a controlled Kejim encounter two allies spawned with Jan's flags transitioned from search to combat. The first held combat point 1481 until death. Its successor advanced 309.6 units and released the point on a follow order. The old build with these placement flags left both actors in search. Keeping the ignore-enemies order active also prevented a reservation on the corrected module.

The staged shuttle-to-generator route sampled the placed Jan 61 times before and after the change. She followed Kyle, accepted the door and lift orders, reached the lift landing and shut off the alarm. No sample showed an autonomous cover reservation on either build. All six generator actors spawned. On the corrected build four armed members received point assignments and three fired. The test positions Kyle between encounters and leaves Jan's orders to the mission. The Pit follower also reached the upper ledge. Ordinary allied selection of a combat point remains unobserved on this route. A separate source discrepancy remains at spawn: NPC_SetMiscDefaultData gives eligible allied non-Jedi a player leader as well. The JKX post-spawn implementation currently applies this rule only to Jedi.

JKX-05 allied spawn defaults. The shared post-spawn path now follows NPC_SetMiscDefaultData for allied infantry and Jedi. Six staged Kejim Post placements checked the initial leader and behavior for an ordinary ally, a cinematic spawn, Kyle and seeker class overrides, a named leader with a wait order, and an explicitly empty leader. The class overrides used the same humanoid model to isolate dispatch. Jan closed 230.7 units without a script setting her leader, held below an elevated player and resumed following for 191.3 units after a wait. The player E-11, Jan's door burst and guard fire passed. In Pit the Luke spawn-default and follow-ledge checks passed, including climbing the 80-unit ledge.
The shuttle-to-generator fixture also passed with these spawn defaults. All six actors spawned on crossing, four received orders and two fired. Jan had no assigned combat point in 61 route samples.

JKX-05 advance-fight perception. NPC_BSAdvanceFight checks for an opponent before evaluating shots. A staged default-class guard with SET_DONTFIRE acquired Kyle during the 1.1-second observation, stayed at its capture position and withheld fire. After the order was lifted it continued to withhold fire behind a friendly, then fired four shots with the lane clear. A stormtrooper has additional suspicion rules, so the separate infantry regression fixture retains the explicitly assigned enemy.

JKX-05 follower attack movement. NPC_BSFollowLeader checks five leg animation IDs before approaching or retreating. The retail humanoid table defines BOTH_ATTACK2, BOTH_ATTACK3, BOTH_MELEE1 and BOTH_MELEE2. It has no BOTH_ATTACK1 entry. In the staged Kejim Post approach fixture, Jan advanced 32 units in 160 ms during torso-only ranged_attack. She advanced zero with each of the four retail clips on her legs, including a separate check of the ranged_attack alias for BOTH_ATTACK3. Switching her legs back to run produced 32 units in the next 160 ms in all six cases. This checks approach and the native channel behavior under controlled playback. A separate close-range probe lacked an active retreat goal before the attack and does not qualify backing away.

JKX-05 follower retreat. At 36 units from a stationary Kyle on the shuttle apron, Jan remained 36 units away for all 17 samples on the original build. NPC_BSFollowLeader reverses the movement input toward the leader and checks for obstructions and ground. JKX now uses the shared Jedi ground probe for the step behind her and faces her leader. She reached a separation of 48.8 units and held it. With a wall behind her, she held position and resumed after its removal. With an extended follow distance to observe an ongoing retreat, the shared backward-gait speed adjustment previously moved her 9.7 units during BOTH_MELEE1. Restricting the follower adjustment to backward locomotion clips kept her still for 160 ms during the attack and let her resume on BOTH_WALKBACK1. This was a controlled encounter in Kejim Post.
The staged Pit bridge regression passed on the final build. Luke started 80 units below Tavion at 624 ms, landed the next saber hit at 3200 ms, and won. An intermediate build applied the backward-animation change to all tactical states and failed a pose check in a separate fight. The delivered change limits that adjustment to followers. A remaining spacing difference is that Outcast also checks CanShoot when determining leader visibility for approaching and walking. JKX currently checks CanSee.

JKX-05 follower visibility. NPC_BSFollowLeader uses CHECK_PVS, CHECK_360 and CHECK_SHOOT. JKX now samples leader visibility once per follower and frame, sharing the result between spacing and gait. The staged Kejim Post fixture placed Jan 170 units from Kyle with a 220-unit follow distance. Before the change she held the same position for all five clear, obstructed and clear-again samples. With the change she held in the clear, ran 65.2 units around a friendly in the muzzle lane and settled with the lane clear. A low obstacle leaving the head exposed and a hostile actor in the lane each left her stationary. At 280 units she walked on the unobstructed approach. These are controlled movement checks. Jan's 36-unit backup check, the staged Pit follower ledge, Jan's door burst and the player E-11 also passed. The additional point-blank and probabilistic near-hit branches were compared in source and have no independent runtime fixture here.
The first route run was rejected because the harness teleported Kyle onto Jan on revisiting the shuttle. After moving that return station, the route passed all mission checks. All six generator actors spawned, four received orders and two fired. Jan had no assigned point at the 61 sampled moments.

JKX-05 armed follower shot selection. NPC_BSFollowLeader evaluates CanShoot against the opponent's origin, then the head. On Kejim Post an E-11 follower previously fired five times with an open lane, zero times with only the target's head behind a panel, and six times after the panel was removed. The new fixture also closes the lower opening. Jan fired seven times in the open phase, six with the head covered, zero during the fully covered phase, and six after reopening. This counts shots issued rather than damage to the opponent. The shared check runs at action selection and again at muzzle release for the follower's E-11. Scripted door shots retain their authored aim. Retail NPC_AimWiggle and NPC_UpdateFiringAngles remain to be compared with JKX's aiming path; shot selection alone does not establish aim parity.

JKX-05 follower E-11 aim. The staged Kejim shooter issued 7/5/0/6 shots in the open, head-covered, fully covered and reopened phases. Moving the defender 128 units sideways then exercised the seven-degree pitch/yaw correction and held error over 19 consecutive decision pairs. The emitted bolt stayed within 1.17 degrees per axis of the held aim (alternate-fire spread limit 1.5 degrees). Jan's scripted door burst, the player rifle and repeater, guard combat fire and Luke's Pit follower ledge passed separately. The trace measures decisions and projectile direction; animated joint alignment, scripted angle locks and other follower weapons remain open.

JKX-05 follower weapons. Ported first-enemy aim initialization for allied rifle, repeater, thermal and bowcaster users and timed aim adjustment during armed follow. The same Kejim follower tracked its opponent through E-11, repeater and Bryar releases. The measured angles and scripted-lock source audit are in the default NPC behavior section of jkx-sp-sourcemap.md.

JKX-05 follower pose measurement. The Kejim escort-shot fixture now measures animated world-model muzzle angle independently of combat aim for Jan's three tested weapons. See the armed follower section of jkx-sp-sourcemap.md for samples and interpretation.

JKX-05 scoped follower aim. Outcast ClientThink_real saves the view before pmove and FireWeapon uses lastAngles for the NPC disruptor alternate shot. At the staged Kejim turn fixture four ordinary releases between decisions and a controlled release during a 6.66-degree turn all used the previous view. Head-covered and fully blocked E-11 lanes continued to produce five and zero shots respectively.

JKX-05 follower vertical FOV. The follower now checks Outcast's target origin, head and legs against horizontal and vertical limits at the decision tick. The same angular test serves infantry surrender. With Jan's test field set to 24 degrees vertically, Kejim --escort-fov raised the opponent from floor level to Z 55.2. Jan withheld fire for one decision before acquiring the raised target and firing twice. Returning the opponent to Z -63.6 put it outside for two decisions before she fired three times. The surrender and four-weapon follower fixtures also passed.

JKX-05 animated NPC sight. Refreshed the Kejim and Pit eye bindings from the retail meshes. Jan's raised/lowered target test passed with the measured eye pose. Surrender and follower cover and weapon checks passed separately. See the default NPC behavior evidence in jkx-sp-sourcemap.md.

JKX-05 scripted facing. The Kejim NPC fixture now checks Jan's pitch in both directions after the opening skip, explicit pitch orders and the shuttle guard's narrower downward limit. The changed guard declaration was regenerated in isolation and compared before staging. Its only added field was the 30-degree retail downward range.

JKX-05 follower shot placement. Jan now uses the same animated head point for target visibility, her held aim offset and the second shot trace. Kejim cover, eye movement and friendly obstruction checks and Luke's Pit ledge passed.

JKX-05 follower combat timing. OpenJK2 Jan fires four alternate E-11 bolts over 300 ms. JKX now schedules the three follow-ups on the NPC decision interval. Kejim Post confirmed repeated complete bursts, zero releases through full cover, the scripted door burst and player weapon checks. Retail and JKX muzzle-direction samples and remaining differences are in the default NPC evidence.

JKX-05 scripted movement regression on 926222734. In the staged exterior-to-generator fixture Jan followed Kyle, reached the lift landing and shut off the alarm. All six generator actors appeared on crossing; four received combat orders and two fired. Jan had no assigned combat point in 61 route samples. This route positions the player between encounters and leaves Jan under the mission scripts. The cinematic facing and Pit follower ledge checks passed on the same build.

JKX-05 default NPC port. All twelve Outcast default dispatch states have staged gameplay checks, listed under Default NPC behavior dispatch in jkx-sp-sourcemap.md. The final follower decision check on 6e0bdda8d verified Jan withholding fire behind Kyle and reacquiring a clear lane, including while moving. The Pit follower ledge passed. See the evidence for the scope of the scripted generator route and the outstanding weapon and pose comparisons.

JKX-05 ground droids. Gonk uses the shared ground-droid dispatch and authored patrol on Kejim Post. The staged fixture covers a three-stop loop, save restoration, both movement requests, charging, destruction, Force and projectile responses, saber contact, and remote driving through save/load. See the Gonk section of jkx-sp-sourcemap.md. The Kejim Post mouse now uses the same ground-droid base. The generator fixture qualifies both goals, damage, save restoration, and remote driving. See the mouse evidence in jkx-sp-sourcemap.md. Astromechs remain separate porting work.

JKX-05 mouse follow-up. The staged Kejim Post fixture covers stepped-on pain selection, a silent baton response, impact steering, DEMP2 and both scripted goals. The Kejim Base fixture drives the mission mouse and its replacement through the terminal at the script's 180/300 speed settings. See the Kejim Post mouse droid qualification in jkx-sp-sourcemap.md.

JKX-05 Imperial probe. The staged Kejim Post radar encounter, lift, two-marker patrol, Bryar attacks at all three skills and DEMP2 impact after save/load passed. The native fixture covers flight and combat decision boundaries. The dedicated Outcast explosion, silent sight acquisition and commanded flight speeds passed the follow-up Kejim Post fixture. See the Imperial probe flight evidence in jkx-sp-sourcemap.md.

JKX-05 ceiling turrets. All six authored Kejim Post guns fired in the staged medium encounter. The easy roster, barrel-directed shots, use toggles, electrical stun, mid-stun reload, death, splash range, named receivers and a controlled inverted mount passed. See the ceiling gun evidence in `jkx-sp-sourcemap.md`. The JKX save layout is 0x4a4b5811.

JKX-05 converted-map navigation. Full AAS builds recognize the converter’s worldspawn `q3_source_model` marker and include collision patches for every registered hull. Reachability and tactical refreshes preserve the geometry setting from the file they load. Standalone runAAS with no patch option rebuilt all staged Kejim Post, Kejim Base and Pit hulls, including the probe and dummy files. Kejim Post’s humanoid area count increased from 8085 to 9392, and Kejim Base’s from 4397 to 5165. Pit’s humanoid count stayed at 447. The `--doorframe` runtime fixture exercises the Kejim Post jamb with native steering.

JKX-05 humanoid presentation. Native walk IK now fits gameplay boots to uneven floors. The Kejim Post stair fixture compares the posed boot skin with collision on both treads and repeats with the stance reversed. See the grounded humanoid foot placement measurements in `jkx-sp-sourcemap.md`.

JKX-05 E-11. The Kejim weapon fixture measures shot times, reserve consumption, head and torso damage, empty alternate fire and NPC launch settings. See the E-11 measurements in `jkx-sp-sourcemap.md`.

JKX-05 Bryar pistol. The Kejim Post weapon fixture covers both firing modes, reserves, posed hit locations, the officer's projectile and moving charge presentation. See the Bryar section in jkx-sp-sourcemap.md.

JKX-05 stun baton. Kejim Post now qualifies primary, alternate and held attacks, timed actor shock, glass and grate collision release, NPC pickup and the shared baton/saber key. The staged Kejim Base map lacks retail breakable 252. See the stun baton section in jkx-sp-sourcemap.md.

JKX-05 player saber. Pit qualification covers fast blade sweeps, the Outcast damage windows, saber-armed damage limits, organic hit effects, liquid contact and the three throw ranks. Keep the open combat and save/load cases in the [single-player sourcemap evidence](jkx-sp-sourcemap.md#player-saber-contact-in-pit).

JKX-05 Pit now qualifies held attack on saber catch and reproduces the next damaging blade contact after a mid-swing reload. See [catch and contact measurements](jkx-sp-sourcemap.md#catch-recovery-and-mid-contact-steering).

JKX-05 saber aerial movement. Fresh Pit runs at Outcast's default gravity of 800. The strong leap reached Z 12.27 and landed at Z -31.75 using native movement. Converted repeater, flechette and trip-mine gravity scales were updated with the world default. See [Outcast map gravity and the strong leap](jkx-sp-sourcemap.md#outcast-map-gravity-and-the-strong-leap).

JKX-05 player Force jump. Pit now has a repeatable player-input check for held and grounded flips, wall contact and dismounts, and animation recovery on elevated walkable support. See [player Force jump evidence](jkx-sp-sourcemap.md#player-force-jump-and-elevated-landing).
