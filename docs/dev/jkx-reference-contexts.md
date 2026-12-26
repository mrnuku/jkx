# JKX reference compilation databases

Run `python tools/jkx/reference_contexts.py --clang-cl clang-cl` from the JKX
root with clangd-resolverator, CMake, Ninja and a Windows toolchain available.
A full path to clang-cl also works. Omitting that option skips the preprocessing
probe. Use `--reuse-openjk` only to audit an existing configuration after
checking its inputs. Keep all generated results under `.tmp/reference-contexts/`.
The script writes `inventory.json` and two independent compilation databases
under `openjk/` and `jk2mp/`. Run `python tools/tests/jkx_reference_contexts.py`
for the synthetic project reader checks.

## OpenJK configuration (DB0a)

Use the working checkout at `references/OpenJK` pinned to 260c59c2. The report
records modified paths and the tracked diff digest. This run included local
edits to AI_Jedi, g_combat, g_svcmds, g_weapon and wp_saber in codeJK2/game.
Resolverator's configure-cmake implementation selected Ninja Release on
Windows x64 with MSVC 14.52.37025. CMake's File API supplied the expected
source list for each target, compared as a multiset against its object paths
and command inputs. All five targets can resolve the generated
`shared/qcommon/q_version.h` from the build directory.

| Target | Expected | Commands | Resource commands included |
| --- | ---: | ---: | ---: |
| jospgamex86_64 | 145 | 145 | 1 |
| jagamex86_64 | 174 | 174 | 1 |
| jampgamex86_64 | 90 | 90 | 0 |
| cgamex86_64 | 55 | 55 | 0 |
| uix86_64 | 18 | 18 | 0 |

482 commands cover 439 files. Keep the two Windows resource commands separate
from the 480 C/C++ contexts. The database also retains 90 bundled library commands.

## Outcast multiplayer reconstruction (DB0b)

Use a clean `.tmp/references/Jedi-Outcast` at 85f5846 with CODE-mp checked
out. The pinned Developer Studio 6 projects select Win32 Release JK2. Keep
the effective ADD CPP entries, project-relative include order and exact
defines, including UI's `_USRDL`. The report lists each project member,
exclusion, source override and project subtraction. There were no per-source
compiler overrides. Only bg_lib.c was excluded among C/C++ sources in game,
cgame and UI. No source was missing.

| Project | Expected | Commands | All excluded members |
| --- | ---: | ---: | ---: |
| game | 37 | 37 | 4 |
| cgame | 42 | 42 | 4 |
| ui | 11 | 11 | 3 |
| botlib | 28 | 28 | 0 |

118 commands cover 105 files. clang-cl targets i686-pc-windows-msvc, translates
/GX to /EHsc and drops /G6 tuning, /YX automatic PCH and /FD dependencies.
/Fr was already subtracted by the projects where specified. These commands
support source inspection. Both bg_pmove.c invocations passed preprocessing,
with QAGAME defined for game alone. The movement file has no direct QAGAME
guard. Use bg_misc.c for a conditional include probe. A separate clang-cl /Zs
check found conflicting powf declarations at game/q_shared.h line 744 and
in modern math headers. Leave that diagnostic visible.

## Original release inventory (DB0c)

Read the Outcast pin and Academy d71d53e8 in
`.tmp/references/academy-archive.git` directly from Git objects. The report
lists 22 Outcast and 32 Academy project or build script records under the
game source roots, including alternate project copies. Each record links to
its exact revision and path. Only the four Outcast Release JK2 projects above
reuse reconstructed commands. All other configurations remain unverified.
The original Visual C++ and Windows SDK pairs, Xbox and Xenon development kits,
QVM tools and historical Unix build environments were unavailable for these
checks. OpenJK configuration provides no evidence for those branches.

These checks measure source membership and command generation. Profile selection,
fresh diagnostics and caller verification remain separate DB0d checks.
