# Windows Clang build and analysis baseline

The `jkx` rebuild uses Meson with Windows `clang-cl`, MSVC headers/libraries and
the Microsoft linker. The compiler, language server and formatter
use the same local LLVM release.

## Build

Put the installed LLVM tools on PATH, then use the project wrapper. The local
installation is LLVM 23.1.7 under
`C:\progs\llvm-23.1.7\bin`. Meson, Ninja and optional dependency
overrides must also be available through the normal local build environment.

```powershell
$llvm = 'C:\progs\llvm-23.1.7\bin'
$env:Path = "$llvm;$env:Path"
$env:CLANGD_PATH = "$llvm\clangd.exe"
git config --local clangFormat.binary "$llvm\clang-format.exe"
git config --local alias.clang-format '!python C:/progs/llvm-23.1.7/bin/git-clang-format'

# Pin the absolute compiler path so later shells can rebuild without a PATH change.
New-Item -ItemType Directory -Force .tmp | Out-Null
$compiler = (Join-Path $llvm 'clang-cl.exe').Replace('\','/')
(Get-Content tools/build/windows-clang-cl.ini -Raw).Replace("'clang-cl'", "'$compiler'") |
    Set-Content -Encoding ascii .tmp/llvm23-cl.ini

# First setup, or an intentional compiler change of an existing build directory:
python tools/build/meson_setup.py setup --wipe builddir `
    --native-file .tmp/llvm23-cl.ini `
    --prefix "$PWD/.install" --buildtype release `
    -Dbuild_jkx_mod=true -Dbuild_native_tests=true -Dbuild_renderer_vk=false -Dbuild_renderer_gles=disabled

# Subsequent incremental builds; no wipe needed:
python tools/build/meson_setup.py compile -C builddir `
    openQ4-client_x64 openQ4-ded_x64 renderer-gl_x64 game_x64 jkx-mod
```

The wrapper initializes the Visual Studio tools. The native file selects
`clang-cl` for C/C++; `link` and `lib` remain the Microsoft tools. Do not reuse
a compiler cache configured for MSVC without the explicit Meson wipe/reconfigure.
Building does not install these baseline binaries over the working JKX runtime.

On Windows, a compile can link successfully and then fail while staging the
OpenAL runtime. If the checkout lacks the bundled x64 DLL, set
`OPENQ4_OPENAL_ROOT` to an existing x64 OpenAL Soft package root containing
`bin/OpenAL32.dll`. After linking, rerun only the staging check to recover
without recompiling or writing to `.install/`.

```powershell
python tools/build/stage_windows_runtime.py --source-root "$PWD" --build-dir "$PWD/builddir"
```

The Python entry point requires Python 3.11+ and runs without PowerShell on all
three desktop platforms. Only Visual Studio's own environment initialization
uses its vendor batch file on Windows; Meson and helper arguments are passed
directly to child processes. On Linux/macOS use the same entry point with native
compiler settings, omitting the Windows native file. Native macOS builds retain
the 11.0 deployment-target default. Cross-file builds bypass desktop Windows
setup and CRT policy.

This entry point requires explicit setup instead of silently recreating a missing
build directory. It refreshes the canonical game-source inventory before compile
or install, applies the static Windows CRT policy, synchronizes icons, validates
Windows runtime dependencies and adds `--skip-subprojects` to installs. Compile
never cleans or updates `.install`. Windows installs stage dependencies into the
configured prefix; `DESTDIR` is explicitly unsupported there. Close a running
game before installing: this entry point does not terminate processes or retry
installs automatically. Existing editor/packaging PowerShell and shell wrappers
remain intact during caller migration, including their diagnostic-symbol and
obsolete-artifact housekeeping. They are not dependencies of this Python path.

## Warm semantic checker

The local editable resolverator installation is at
`D:\things\analysis\clangd-resolverator`. Meson emits the authoritative
`builddir/compile_commands.json`; do not translate it into a guessed CMake build.
The repository `.clangd` selects that database, removes binary-PCH/unsupported
charset options for analysis, and resolves the actual common precompiled header.
These analysis adjustments do not alter native compilation flags.

```powershell
python -m clangd_rslvr --root "$PWD" --instance jkx start `
    --database builddir --clangd "$env:CLANGD_PATH" --clangd-arg=-j=2
python -m clangd_rslvr --root "$PWD" --instance jkx doctor
python -m clangd_rslvr --root "$PWD" --instance jkx diagnostics src/game/Light.cpp
python -m clangd_rslvr --root "$PWD" --instance jkx status
```

Keep this service alive between checks. Use diagnostics after external header
edits before relying on dependent navigation. Resolverator now requests a fresh,
versioned publication; stale results and timeouts cannot become clean checks.
Regenerate the database through the build wrapper when source lists or flags
change. New worktrees need their own database and service identity.

## Implementation fragments

Use clangd-resolverator `18dd5cc` or later for context-dependent block queries. Restart the named service when upgrading the resolver. A fragment such as `Speeder.inl` relies on declarations in `Mount.cpp`. If standalone block lookup fails, the resolver asks clangd to confirm a unique direct quoted include from a compiled source. It expands the fragment in that translation unit in memory, projects coordinates back to the fragment and restores the original buffer. Ambiguous parents and unconfirmed includes do not qualify. Run fresh diagnostics against the including source.

For large functions use clangd-resolverator `2f880ad` or later. The sourcemap groups all requested branch anchors for the same function and selection width into one `block-list` query. The resolver considers both the recorded line and matching fingerprints elsewhere in the function. This preserves moved and duplicate candidates for reconciliation while avoiding dependency analysis on thousands of unrelated branches. A full enumeration is still available by omitting the anchors.

For register work, include `--sourcemap tools/jkx/sourcemap-db` on the start command above and [wait for the workspace](jkx-sourcemap-qualification.md#register-checkout-and-publication) to finish loading. After refreshing the [sourcemap inventory](jkx-sourcemap.md#reproduction), check the inline bindings with the warm service.

```powershell
python -m clangd_rslvr --root "$PWD" --instance jkx block-at src/game/jkx/jk3sp/vehicle/Speeder.inl 137 1
python -m clangd_rslvr --root "$PWD" --instance jkx diagnostics src/game/jkx/vehicle/Mount.cpp
$env:JKX_LIVE_INLINE = "1"
python -m unittest discover -s tools/tests -p "jkx_sourcemap_blocks.py"
Remove-Item Env:JKX_LIVE_INLINE
```

The example line identifies `jkxMount::StrafeRam` at JKX `50b5e0bb3`. The test uses the current source index. It checks every target of the inline mappings, including supporting ordinary functions.

## Windows qualification, 13 December 2026

LLVM 23.1.7 (6532c21545b7) built the Release client, dedicated server,
updater, GL renderer, unified game module, JKX module and native test targets.
The 2,101 compilation commands used clang-cl with /MT. All five JKX checks
passed. The six staged binaries matched the build by SHA-256. A muted 720p
Pit check exercised Classic HUD and datapad input through return to play.

Resolverator reported no missing sources or compilers after the full build.
Fresh diagnostics for JKX MP Player and WeaponSaber had no errors. Player
retained an integer division warning. This run did not exercise a live server,
Vulkan or GLES. Keep the local native file while the build uses it. Regenerate
it with the setup snippet if the scratch directory is cleared.

## Qualified scope, 8 November 2026

- Fresh Release builds passed for client, dedicated server, classic GL renderer
  and SP/MP game DLLs with clang-cl 22.1.3. Vulkan/GLES were not qualified.
- MSVC-only Windows-1252 compiler flags are excluded from clang-cl. SP and MP
  declare the actual single-inheritance model before the first incomplete
  `idClass` member-pointer use. No global member-pointer ABI override or cast
  diagnostic suppression was introduced.
- A local callback fixture failed compilation without the inheritance model;
  with it, compilation and an erased-signature callback invocation passed.
- Fresh selected-file diagnostics: `FileSystem.cpp`, `RenderWorld_portals.cpp`,
  `game/Light.cpp` and `dmap.cpp` each had zero errors. Existing unused-variable,
  nontrivial-memory-operation and indentation warnings remain. This is not an
  all-translation-unit or all-configuration clean-diagnostics claim.
- The database contains 1,911 commands, with no missing compiler executables.
  Doctor reports 35 unbuilt generated native-test source files. Those tests were
  not part of the selected runtime-target build and remain outside this gate.
- Resolverator commits `2a43ce1` and `da760c4` add Meson discovery, stale-source
  reporting and fresh diagnostic checks. Its 25 tests passed, including actual
  clangd checks for edited sources and unchanged sources with edited headers.
- The Python entry point passed 12 focused tests covering platform dispatch,
  CRT handling, source-inventory refresh/failure, build/install separation,
  failure propagation, staging-prefix isolation and literal child arguments.
  A real incremental Windows Clang build and runtime-dependency validation passed
  through it for all five binaries. Linux/macOS dispatch was tested with platform
  doubles; native builds on those hosts remain unperformed in this stage.
- Detailed logs and reports remain local under `.tmp/jkx-rebuild/`. No gameplay
  launch, mod qualification or imported JKX gameplay is implied by this build.

The remaining rebuild work is tracked only in [the roadmap](roadmap.md).
