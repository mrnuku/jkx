JKX for Windows x64

Extract the entire ZIP into a writable folder. Run Setup-JKX.cmd once.
Keep Quake 4 and Jedi Outcast installed. Setup looks in Steam libraries and
otherwise opens a folder picker. It converts the installed Outcast assets,
compiles Kejim Post, Pit and the included pit2.map, and checks the grids
in jkx\jkx_grids.pk4. Without that file setup bakes lighting locally.
Kejim Post is standalone. The exit to Kejim Base is disabled in this build.
Setup requires time and several GB of free space. Progress appears in the
console and detailed logs are under content.pending\jkx\logs during setup.

Start-JKX.cmd launches jkx.exe with your configured game paths.
Use jkx.ico for custom shortcuts. Start-JKX.cmd -Map kejim_post and
Start-JKX.cmd -Map pit start those maps directly.
Use Start-JKX.cmd -Map pit2 for the edited arena. Saves and settings go in
%LOCALAPPDATA%\JKX\player. Neither Python nor a source checkout is required.

For unattended setup use Setup-JKX.cmd -Quake4 "Q4 folder" -Outcast "JO folder".

The included baseoq4\pak0.pk4 is required. Quake 4 light grids and loading
screens are optional for JKX. For this build the matching pak1.pk4 and
pak2.pk4 are available from https://github.com/themuffinator/openQ4/releases/tag/v0.15.0
Place either file in baseoq4 if desired. The engine checks installed packs.
