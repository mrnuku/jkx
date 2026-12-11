# Jedi Outcast offline conversion

This evidence supports the JKX rebuild in [the roadmap](roadmap.md).
The batch covers the installed Outcast campaign, standalone and multiplayer BSP inventory.
An exported or compiled map is an offline geometry result. Campaign progression,
multiplayer rules, collision in motion, visuals, save behavior and performance require
separate qualification.

## Reproduce the inventory pass

From the JKX checkout on `main` with a current Release client and its native JKX module in
builddir, run the following. Supply the locations of the two read-only retail
installations on the test machine.

```powershell
python tools/build/convert_jk2_maps.py `
  --retail-base 'D:/games/steam/steamapps/common/Jedi Outcast/GameData/base' `
  --q4-basepath 'D:/games/steam/steamapps/common/Quake 4' `
  --output .tmp/jkx/test-profiles/jk2-all-map-conversion
```

The driver uses the effective retail PK3 precedence, streams BSPs in bounded
chunks and fingerprints every input. It reserves a separate native stem for
each map, writes under its isolated profile, and records the command log,
identity and result after each batch. Export uses inline native world geometry
with retained lights. The compiler pass uses dmap savePath shadowOpt 1 noAAS,
and validates the PROC and collision outputs. The driver invokes only offline
converter and compiler commands.

Use --phase export to stop after export or --phase compile to compile an
existing report's successful exports. After rebuilding the converter, use
--retry-failed --phase export to resume pending exports and retry failures
in place. A map entry keeps its earlier failure receipt when retried.
Use --map with a separate output directory for a focused retest. The
profile contains a JSON report with hashes and a Markdown results table.
A batch with no valid tool receipt is marked failed. The report records the
earliest observed blocker for each map. Fixing that blocker can reveal
another one in a later stage. Raw logs, archives, generated maps and images
stay outside Git.

## Reusable Kejim assets

The campaign driver reuses a fingerprinted foundation bundle under
`.tmp/jkx/campaign-asset-cache/`. Matching profiles hardlink those assets
on the same volume. The cache key covers the converter executable, retail
archive identities, staged definitions and the asset export recipe. A
game-module-only update keeps the asset key. Maps, scripts, compiled
collision and grids have their own output receipts.

The first compile of a fitted scene uses shared fallback images for the
provisional projectors. The final fit emits the attenuation ramps used
by the baked map. The staging target checks the JKX module and its runtime
data together and updates changed or missing files.

Raven skins, animation configuration and door soundsets use `idLexer`.
Door soundsets are indexed once per conversion. Binary readers share
unaligned little-endian reads while retaining their format bounds checks.
The shader and BSP entity tokenizers retain their raw byte-span contracts.

## Campaign scope

The original source comparison uses the Jedi Outcast release mirror at
85f58467344d3ccbc6e2501a9af573ff4488a898. The retail inventory contains 25 linked
single-player maps, the standalone pit BSP, and 19 multiplayer maps. The
dedicated Kejim driver still owns the two converted campaign maps, source
callbacks, native assets and the Artus Mine boundary. The inventory export
uses separate map names and provides material, geometry and compiler evidence
for later content. It does not stage these scenes as playable JK2 missions.

The active gameplay gaps include later campaign entity and script binding,
general ICARUS signals and variables, objective failure and mission status,
ROFF coverage, later enemy and vehicle behavior, missing equipment, and
saber and Force parity. The source audit records the original Raven
symbols for its numbered protocols.

## Kejim campaign callbacks

- Post's alarm callback retains the officer's route, button animation,
  alarm sound, switch and squad activation. Jan's insert callbacks run
  independently. Actor replacement callbacks cancel the affected actor's
  running patrol in the same script scope.
- Base's zap callback toggles eight native beam receivers in the authored
  order, with 3.5 seconds active and 2 seconds inactive. The source
  `mousebolton` and `mouseboltoff` aliases have no retail receivers.
  Native beam pulses approximate Raven's branched electricity.
- Base's examination-bed callback rotates the four examiners, activates
  the shared door alias, then raises the four floors and the four
  examiners to their authored tags. The examiners retain their brush
  collision and MD3 visuals. Floor platform movement audio remains open.
- Both maps export the shared secret receiver with the original sound and
  authored total. The native secret tally persists through existing SDK
  saves. The six authored gas tanks use their original model, damage
  presets and activation aliases. The pressure jets and first-hit burst
  effects remain open.

The offline scene audit verified eight zap receivers, four examiner movers
with separate compiled brush hulls and one shared visual model, all six
tanks, and secret totals of two in Post and three in Base. The Post alarm
receipts include three reinforcement spawners, three alternate guard
aliases, and the ordered script calls. The Base export reports 197
native runners and zero deferred runners. Post still defers the
`io_talk1` combat variation and `shake1` presentation callback. Base
still has deferred optional geometry and effects, including the
unreferenced `end_lift` and the three tank destruction brush swaps.
The original Base exit runs through the cinematic3 callbacks. The
offline audit found no additional mandatory dependency in the reported
warnings. Both complete gameplay routes still require qualification.

## Offline validation

The native RBSP reader accepted all 45 BSP members from the installed
archives. The Release client and JKX module built, and the native RBSP,
material and JK2 combat-policy fixtures passed. Retail script checks also
confirmed the code-found branches and the generator conversation's voice
order. No gameplay qualification was performed.

All 45 maps reached an export result. The first pass and compatibility
retries produced 26 native scenes. The bulk compiler accepted 25, and the
focused Cairn Bay retry brought the compiled total to 26. The validator
checks both multi-area portal headers and the single-area PROC format,
where dmap omits the portal section.

| Retail category | Attempted | Exported | Compiled | Blocked at export |
|---|---:|---:|---:|---:|
| Linked campaign | 25 | 12 | 12 | 13 |
| Standalone | 1 | 1 | 1 | 0 |
| Multiplayer | 19 | 13 | 13 | 6 |
| Total | 45 | 26 | 26 | 19 |

Both Kejim maps produced native render and collision outputs. Cairn Bay was
the only native compile failure in the bulk run. Its leak trace reached the
synthetic source-world model at the coordinate origin. The converter now
excludes that generated render-model anchor from dmap's flood seeds.
Authored entities and world sealing checks still participate. The fresh
Cairn Bay export compiled with matching native render and collision
outputs. The bulk report links to the separate retry profile and retains
the original leak receipt.

The compatibility fixes recovered Artus Detention, Bespin Platform, Bespin
Undercity, Cairn Bay, Cairn Reactor, CTF Bespin and CTF Yavin. The Cairn Bay
log confirms all six missing-target fallback lights. Artus Mine and Doom
Communications advanced from fog rejection to separate shader failures.

The per-map report retains the exact tool diagnostic and log for these
first export blockers from the baseline.

| Blocker | Maps |
|---|---|
| Fog parameters on water shaders | Bespin Streets, Nar Shaddaa Streets, FFA Deathstar, Yavin Trial |
| Fog reference outside the selected source model | Yavin Canyon, Yavin Swamp |
| Portal shader | Duel Hangar, Yavin Final |
| Q3Map flare | Duel Training, FFA Yavin |
| Surface sprites | Yavin Courtyard, Yavin Temple |
| Sort directive | Doom Communications, FFA Nar Shaddaa Hideout, FFA Raven |
| Material stage or surface parameter | Artus Mine, Doom Shields, Nar Shaddaa Hideout, Nar Shaddaa Starpad |

## Loader compatibility pass

The fog loader now reads authored color and depth independently of the
visible material stages. Axial local entry planes keep their authored
orientation. Global fog and local fog without an entry plane use native
box volumes bounded by the selected world model or source fog brush.
The exporter preserves constant-alpha water stages when every associated
BSP vertex has opaque alpha.

Native mirrors require coplanar world geometry and a single untargeted
Raven portal surface near the plane. The export keeps compatible overlay
stages. Remote-camera portals remain unsupported. The native mirror omits
the source distance fade and redundant fake reflection where applicable.

The loader handles authored opaque sort, lava, and an opaque stage that
replaces an earlier additive pass. Lightmap-only receivers use neutral
albedo for native relighting. Flares and supported surface-sprite records
are validated and diagnosed. Native conversion retains their base
surfaces and currently omits the flare and sprite draws.

The first loader retry exported 17 of the 19 blocked maps. Artus Mine
then exposed affine billboard patches with reversed texture coordinates.
Nar Shaddaa Hideout exposed a lightmap filter whose specular alpha does
not contribute to RGB. Focused fixes preserve the native billboard
deformation and the filter's visible diffuse behavior. Both maps
exported on the next retry. All 45 retail maps now have export and native
compile receipts, including all 25 linked campaign maps, the standalone
map and all 19 multiplayer maps. The native BSP and material fixtures
passed. Gameplay, visuals, and campaign progression remain unqualified.

Starpad compiled with seven native render areas. Its 868 prelight
shadow-volume passes took about 521 seconds and logged backward-triangle
warnings. The compile receipt verifies the render and collision files.
The visual effect of those warnings remains unverified.

## Ported behavior in this increment

- Kejim Post's code-found callback can update its original numeric counter
  and join the authored Kyle voice task. The generator-room conversation
  uses source squad aliases and passes the five speakers' ordered handoffs
  and the authored anger/death callbacks through the native spawner.
- Loose battery and blaster ammunition pickups preserve source identity,
  position, difficulty exclusions, quantity and activation targets. Both
  Kejim maps use the native battery/ammo inventory paths for these pickups.
- JK2 single-player player damage uses Raven's ordinary shield split. The
  weapon-number command names Raven's original weapon IDs and maps them to
  the native weapon definitions. Vehicle-specific shield rules remain open.
- The Post walkway and chamber effects now read authored targets and derive
  their directions from the corresponding origins. The native BSP reader
  and converter use the named Raven surface types. ICARUS decoding uses the
  original token, opcode and subtype names while preserving their disk values
  and the separate native objective protocol.
- Native scenes split drawable fog shaders into a visible material and a
  fog volume. The converter accepts editor and clip metadata used by retail
  shaders, handles the original implicit vertex alpha for cutout vegetation,
  and records a static UV-offset approximation for BSP entityTranslate.
  Mixed vertex RGB and explicit constant alpha still require additional
  material support.
- The scene exporter preserves missing-target lights as protected point
  lights and records the missing reference. Duplicate spotlight targets use
  the first case-exact source match, following GtkRadiant q3map2 compatibility.
  Raven's original duplicate-target compiler behavior remains unverified.
  The strict retained-light audit keeps its original rejection rules.
