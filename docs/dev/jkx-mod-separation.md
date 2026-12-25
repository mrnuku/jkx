# Native JKX mod separation

The rebuilt JKX module uses openQ4's existing `fs_game jkx` path and the native
SDK `GetGameAPI` interface. Its complete game implementation comes from canonical
`src/game/` and the existing SDK idlib library. The separately linked module does
not forward calls to another DLL or load OpenJK. Runtime title/gameplay policies
and the Kejim campaign port live in those same canonical sources.

## Build and output ownership

```powershell
# Refresh newly added Meson option definitions in an existing build first:
python tools/build/meson_setup.py setup --reconfigure builddir .
python tools/build/meson_setup.py setup --reconfigure builddir . -Dbuild_jkx_mod=true
python tools/build/meson_setup.py compile -C builddir jkx-mod
python tools/build/meson_setup.py test -C builddir jkx-native-module --no-rebuild --print-errorlogs
```

For a fresh build, supply `-Dbuild_jkx_mod=true` during its initial setup. The
option defaults off, requires the unified SDK build, and currently supports
desktop Windows/Linux/macOS. Gameplay dispatch remains runtime-only. Existing
base module targets and filenames remain unchanged.

The link target is named `jkx-game_<arch>` to avoid making existing Meson
target selection ambiguous. Build intermediates remain under
`builddir/content/jkx/`; the actual loader filename is staged under
`builddir/jkx/game_<arch>.<dll|so|dylib>`, beside `mod.json` and `jkx.pk4`. The SDK core is
compiled once and linked completely into both independent modules. It does not
become an additional runtime dependency. macOS's installed library ID uses the
loader filename; Linux keeps the existing symbol-export policy.

Meson installs the JKX module, manifest and `jkx.pk4` in `.install/jkx/`.
The PK4 contains only the authored runtime files listed in `content/jkx/meson.build`.
Future JKX HUD and menu assets can live under `content/jkx/guis/` and be added
to that list. The mod pack builds independently of the core `baseoq4` pack
checksums. Converted retail assets stay in the local campaign profile.
Direct-run staging removes previous loose pack members when its receipt
confirms they are untouched build outputs. Local overrides remain usable.

## Windows application branding

After a full build, refresh the Windows entry points and install the matching
manifest with the existing JKX build configuration.

```powershell
python tools/build/meson_setup.py compile -C builddir jkx-stage
python tools/build/meson_setup.py install -C builddir --no-rebuild --skip-subprojects
python tools/jkx/netradiant.py --refresh-profile
```

The last command applies only to existing JKX NetRadiant installations.
New installations already select `jkx.exe`. The `jkx-stage` target links the
normal engine targets and publishes `jkx.exe`, `jkx-ded.exe` and `jkx.ico`
under `.install/`. It also builds and stages the game module, `mod.json`
and `jkx.pk4` under `.install/jkx/`. Compare the installed DLL to the
linked `builddir/content/jkx/jkx-game_x64.dll` on x64. A normal Meson
install also publishes these files. The
upstream executable names stay in `builddir/`. JKX skips the openQ4 updater
and its release checks because the two products ship independently.
Engine compatibility identifiers and player paths remain unchanged.

Use the development launchers or the release's `Start-JKX.cmd` to supply
the game paths and `fs_game jkx`. The player ZIP includes the client and icon.
The dedicated server remains a development output.

## Interactive launch

Stage Kejim's converted content under `.install/jkx/` with its
`campaign.json` at the package root. Both shortcuts use the staged JKX
module and the same separate writable profile for saves and captures. The
Kejim launcher verifies the compiled map and light-grid hashes when the
campaign has a grid bake.
The staged map names are `jk2/kejim_post` and `q3convert/kejim_base`.
Generated JK2 asset directories use the `jk2` namespace, including `lights/jk2`.
Pass `q3Convert --namespace jk2 ...` to place a generic map or asset export
in that namespace. Use `jk3` for Academy inputs and reserve `jkx` for
assets verified to be shared. The namespace controls output paths and generated
references. JK2-specific campaign commands still require JK2 assets.

```powershell
.install/Start-Menu.cmd
.install/Start-Kejim.cmd
.install/Start-Menu-Windowed.cmd
.install/Start-Kejim-Windowed.cmd
```

The regular shortcuts use borderless on the primary display. The windowed
shortcuts use a bordered 1080p window. F8 captures
the current view. Pass `--skip-roqs` to skip the videos and keep in-engine
cinematics. `--quicksave` loads a save from the selected Kejim profile.
Use `tools/jkx/launch_play.py base` to start Kejim Base. An explicit
`--campaign-profile` still supports alternate conversions through their own
content overlay. Generate Windows shortcuts with
`--generate-wrappers DIRECTORY` and use `--overwrite-wrappers` to refresh them.

## Current evidence and open gates

The Windows Clang 22.1.3 Release module built successfully. The direct-run binary
matches its separate native link output. A child-process native load successfully
resolved `GetGameAPI` and returned SDK API 55 with actual game/edit interfaces.
The probe intentionally queries exports without initializing game services; it
is not an engine map load or campaign test. No GUI, video, retail write or
runtime installation was involved.

`tools/tests/jkx_mod_module.py` performs this check against actual built artifacts
and is registered as the opt-in build's `jkx-native-module` test. It rejects missing
or ambiguous module files, symlinks, stale staged identities, wrong manifests,
failed native loads and API mismatches rather than using a base-module fallback.
Six failure fixtures in `tools/tests/jkx_mod_packaging.py` also pass: missing
modules cannot fall back to base content, ambiguous architectures are rejected,
stale staged bytes and wrong manifests do not load, and a failed native probe
cannot qualify the package. The install plan puts the native module, manifest
and mod pack under `jkx/`. The package excludes stamps and import libraries.

A subsequent hidden native-tool session exposed an incomplete manifest: the
engine rejected the mod for a missing `releaseDate` and used its normal base-game
fallback. That session is not JKX runtime qualification. The generated manifest
now supplies all six fields required by the engine. Packaging checks reject
missing, empty and non-string metadata before attempting a DLL load. This closes
the manifest validation gap in the original export-only probe.

In the isolated Windows Release runtime, `+set fs_game jkx +set si_gameType
singleplayer` selected `jkx/game-sp_x64.dll` for both compiled Kejim structural
scenes. The DLL SHA-256 was
`4c5864f79a40917c239ca65ac2d16bb1dadd832a4c98a9b5f35d159d26e64a5b4`.
Both logs record `SpawnPlayer: 0` and completed map loads, at 4073 ms for Post
and 2354 ms for Base. The queued wait/position/quit sequence did not finish in
either hidden session. This evidence covers module selection and player spawn
on the structural scenes that preceded authored-light export. Clean exit,
movement and campaign progression remain open.

Native Linux/macOS builds, normal gameplay through both converted maps,
converted-content packaging, full no-STL game audit and campaign behavior remain
unqualified. Keep JKX-R04 open in [the roadmap](roadmap.md) until those applicable
gates are established.
