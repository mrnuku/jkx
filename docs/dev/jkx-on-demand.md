# JKX on-demand installation and texture enhancement

This is an experimental Windows packaging path under [JKX-R06](roadmap.md#jkx-rebuild-from-the-upstream-baseline). The existing installer remains available.

## Building and staging

The Windows ZIP includes both renderer modules, OpenAL, the game modules and the engine packs required at startup. The inference-enabled build also requires the Microsoft Visual C++ x64 Redistributable. Packaging reports the runtime imports and rejects missing non-system DLLs and engine packs from another build.

Run `python tools/tests/jkx_release_zip.py <zip> --require-grids` against the same stage before publishing. The audit reads the archive in place, checks the five grids and compares the binaries, project content, notices and setup catalog with their sources. It rejects extra files, including locally generated retail banks, player data and the local-only enhancement pack.

Use the normal JKX Windows Release configuration with SDL3. Add `-Djkx_ncnn=<absolute path to the ncnn SDK x64 directory>` for local inference. The alternative `-Djkx_ncnn=source` uses the pinned CMake subproject and still needs independent build qualification. An empty option omits inference.

Run `python tools/build/meson_setup.py compile -C builddir jkx-stage` to publish the linked Windows entry points, matching renderer modules, runtime packs, JKX game DLL and mod manifest together. Use the normal install for the remaining dependencies. A renderer built against the previous export table is incompatible. The engine verifies pack digests before setup can load a map.

Use `python tools/build/package_jkx_windows.py --on-demand --baked-maps <setup-root>` for release grids. Point it at the setup directory containing `content/jkx/installation.sha256` and `maps/`. Prepare all five maps with local bakes first. Packaging checks the installed archives, map bytes, current compile key, both worker receipts, output hashes, geometry CRCs and two-bounce settings. Loose developer input under `.install/jkx/maps` remains available for comparisons.

To include the optional [PBRify models](../../tools/build/upscale/README.md), pass `--upscale-pack .tmp/jkx_upscale.pk4` to the packager and `--require-upscale` to the ZIP audit. Both check the exact archive digest. The pack goes in `jkx/jkx_upscale.pk4`. Remove any older model pack before installing the new one so only one archive owns the `upscale/` members. Previously generated textures remain on disk. A changed graph or weight hash selects a fresh cache entry. See [model provenance](../../LICENSES/jkx-upscale.txt).

## Player flow

Launch the packaged client directly. Select Quake 4 and either Jedi game or both. Use `+set jkx_setup 1` to reopen setup. Quake 4 is required at runtime. JKX requests repair of an unavailable Jedi source when conversion needs it. Choose Kejim Post or Yavin 1 as the first mission. With one title installed, setup selects its opener automatically. This one-time choice sets the initial single-player menu. Existing profiles keep their saved enhancement schedule.

Setup exports all 46 Outcast and 57 Academy map sources for the selected titles into one map PK4 per title. Five maps have playable status. The other 98 are experimental, including multiplayer arenas. Installation coverage alone does not establish campaign or match readiness. Use the console for explicit experimental selection. The `jkxMaps` picker remains available for qualified SP maps.

The native converter reads `skyParms` from the winning PK3 shader definitions before exporting scenes. Each title stores one six-face camera cube per available outer sky in `assets_jk23.pk4` or `assets_jk33.pk4`. Map packs contain the material bindings, cloud layers and source reports. Unused shaders without retail images are counted. A map that needs an unavailable cube fails conversion. Standalone loose exports still generate their own sky faces.

The two-title setup check verified 46 Outcast and 57 Academy map sources, 31 and 45 sky reports respectively, and seven and fifteen shared cubes. Neither map pack contained native cube faces. The hidden Vulkan check prepared `jk3/yavin1` from these packs without baking.

Setup checks write access before conversion. Packs and enhanced images live under `content/jkx` beside the executable where possible, with a fallback under the JKX profile. Installer progress shows both the current task and overall stages. After the engine mounts the verified packs, the JKX loading screen takes over for the selected opener and optional shared texture preparation.

The installer compiles only the selected opener. Subsequent first uses compile installed maps through a hidden instance of the same executable in an isolated pending directory. The parent checks worker receipts, required outputs and content hashes before mounting the finished result. Interrupted work stays separate. Use `jkxPrepareMap jk2/pit` to prepare another map without entering it.

The lighting archive sits outside the normal search path. A grid must match its map and pack hashes. Without a matching grid, interactive setup offers to bake locally or play without one. Hidden runs skip the prompt. Use `jkxPrepareMap jk2/pit bake` before mounting Pit to explicitly request a local two-bounce grid. Restart first if the scene is already mounted. A verified local bake takes priority. Each process checks release lighting at first mount and reuses the compiled geometry and navigation when only the release grid changes or disappears. Changing texture quality does not rebuild geometry or lighting.

## Startup verification and repair

Setup writes converter fingerprints and ownership into `content/jkx/installation.cfg` and archive SHA-256 values into `installation.sha256`. The latter works with `sha256sum -c installation.sha256` in that directory. A managed launch checks both before mounting the generated packs. A matching file identity, expected digest, size, timestamps and ZIP directory signature allow a cache hit. Use `+set fs_cacheVerifiedPaks 0` to rehash every pack or `+set jkx_verify 1` for member CRC checks as well. See `installer/verification.log` for the latest result.

The interactive splash reports damaged packages or a converter update. Supply retail files only for the affected titles. Repair preserves changed originals beside the pack with a `.damaged-<sha256>` suffix. Setup can recover missing checksum records from `installer/verified.cfg`, the last verified pair. These records detect accidental changes and provide no proof of authenticity. A hidden configured run exits on failed verification unless explicitly running setup or recovering an interrupted selection.

## Enhancement controls

The development launchers keep player settings, logs and saves under `.install/interactive/<profile>`, renderer caches in `.install/runtime-cache` and screenshots in `.install/screenshots`. Back up those directories before replacing a development installation. All interactive JKX profiles set `jkx_upscalePath` to the runtime root and share verified textures under `.install/jkx/upscale`. Single-player shortcuts enable automatic enhancement when the model pack is installed. Multiplayer keeps its existing rendering defaults. Automated runs should omit the override so their generated textures stay in the isolated save profile.

- Select original textures, automatic selection, SPAN, V3 or V4. Automatic selection probes a Vulkan tile and memory headroom on a cache miss. CPU inference requires an explicit console request.
- Both schedules bind verified cached PBR textures at full strength during loading. Automatic selection checks V4, V3 and SPAN in that order for each image, even after choosing a model for new conversions. A map-load summary counts materials, so several hits may reuse a single cached image.
- New setups default to generation on the in-game loading screen. Escape skips remaining enhancement work and preserves completed entries. Background processing by nearest visible material is experimental. Background mode checks the cache without running inference on the loading screen. The graphics menu exposes Gameplay, Balanced and Maximum budgets through `jkx_enhancementBudget` values 0–2. One background worker runs at a time.
- Use `jkxUpscale auto` to inspect the recommendation, `jkxUpscale imageName span cpu` to precompute an image manually or `jkxEnhanceMap v3` to process eligible loaded materials. `jkx_enhanceModel` overrides the selection for the next map. `jkx_traceEnhancement 1` logs selection, binding and blend weights.
- Optional shared precomputation scans installed material declarations for common textures, character skins and weapon images, including both view and world models. It reuses the same cache as map loading. Enable it during setup to trade extra installation time and disk usage for fewer cold loads. Unsupported shader combinations retain their original rendering.
- First-load enhancement and `jkxEnhanceMap` count eligible materials before starting. The bar shows the percentage processed, completed and total counts, and the current image path. Multiple materials can reuse one cached image. The console reports successful applications separately, including after cancellation.
- The initial target is opaque, constant, untransformed diffuse material shading with a flat normal and constant specular input. Authored PBR, layered and alpha-tested materials stay intact. Images over 1024 pixels on either axis are outside this pass.
- Only newly generated background textures crossfade over 1.5 seconds. Late cache hits bind immediately. The lighting equation changes immediately, so brightness can change at the first frame. A long pipeline stall contributes at most 100 ms of fade progress per frame. Pressure postpones new transitions. Map unload cancels work and retires generated bindings.


### Shader-guided material profiles

Generated PBR can now distinguish metal, painted panels, stone, wood and vegetation even when two surfaces share the same source image. Refresh older converted declarations to pick up the new hints. Existing SPAN, V3 and V4 image caches remain usable.

The native converter writes an optional `pbrProfile` on simple diffuse materials. Explicit Raven `material` and `q3map_material` tags take precedence over compiled BSP material bits. For untyped surfaces it checks the original shader or implicit image basename, then the metal footstep flag. Footsteps alone select a painted finish. The material tag describes gameplay properties, so all optical values in `src/renderer/GeneratedProfile.h` are estimates. Unknown surfaces keep the model's original output.

The renderer maps linear roughness into the profile range during image loading and supplies normal strength and metallic response to native PBR interactions. The image program includes the range in its cache identity. Inference still runs once per input and model. Authored PBR, layered effects and cutouts retain their existing handling. Launch with `+set r_pbrProfiles 0` for the neutral comparison. The switch is read when materials are parsed.

To reproduce the visual check, run the following against the staged Vulkan client and the isolated charge-light profile with the original games installed. The fixture creates a separate editable room, compiles it and bakes one bounce. Omit `room` for subsequent captures. The `convert` step checks existing fixture declarations and exports missing ones. The standalone `bake` step is for a compiled room without a grid.

```text
python tools/tests/jkx_pbr_profiles.py --q4 "<Quake 4>" --jk2 "<Outcast>/GameData/base" --jk3 "<Academy>/GameData/base" convert room before after
```

The room contains twelve native bindings, including two panels using the same Kejim floor image. Outcast uses metal footsteps on the left. Academy declares solid metal on the right. On the Arc B580, both final SPAN runs applied 20 cached bindings including equipment, with zero failures. The 1280 × 720 metallic debug view measured 0 and 140/255 on those panels. PBR coverage was unchanged. The six scene pairs and three debug pairs are written as `response_before_*.png` and `response_after_*.png` in the fixture game directory.

## Qualification evidence

- Windows x64 Release with LLVM 23.1.7 and the local ncnn SDK. The staged client, dedicated server, both renderer modules, inference DLL and five runtime packs matched their build outputs by SHA-256. Three stage tests and six release map tests passed.
- Separate Outcast-only and Academy-only preparation produced 3,699 Pit files and 7,927 Yavin1b files. All recorded digests matched. Yavin1b preparation took about 11 minutes on the development machine. This run preceded the final manifest completion marker. Pit was prepared again with the marker, then loaded through Vulkan with the Outcast path unavailable. Player 0 spawned and the process exited normally.
- On the B580, the muted 720p Vulkan material room completed a SPAN job for the nearest floor material. A repeat used the verified cache without running a model. Matched frames showed mean RGB code values of 67.20 before activation, 69.33 immediately after, about 69.86 near midpoint and 69.63 near completion. The initial switch was visible. A cold Vulkan pipeline took about 9.8 seconds on one run. The warm replay reached full weight and peaked at 4,345 MiB private commit under a 6 GiB job limit.
- OpenGL gameplay remains unqualified after a crash in the Intel OpenGL driver during an earlier Pit run. This was separate from the Vulkan inference teardown fault addressed by explicit device shutdown.
- [Q9](roadmap/jkx.md#q9-release-qualification) covers Windows Vulkan installation, offline loads of both titles, two-bounce lighting and release ZIP contents. Separate checks remain for clean-machine distribution, campaign transitions, cancellation during a bake, multiplayer preparation, other hardware and platforms, CPU output comparisons and sustained frame-time measurements on campaign materials.
