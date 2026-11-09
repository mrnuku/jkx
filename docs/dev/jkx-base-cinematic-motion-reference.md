# Kejim Base cinematic motion references

These are read-only findings from installed JK2 `assets0.pk3`. They support JKX-05
qualification. The rebuilt runtime supports camera follow. The native track
translation fixture covers the authored corner chain and a camera MOVE before
FOLLOW. Full retail cinematic and campaign qualification remain open.

## Camera instructions

| Script | Byte | Opcode or field | Authored operands |
| --- | ---: | --- | --- |
| cinematic2 | 784 | SET_CAMERA_GROUP | `cinematic_galak` on `cinematic_galak` |
| cinematic2 | 5412 | CAMERA 35, FOLLOW 68 | `cinematic_galak`, 6, 1 |
| cinematic2 | 8174 | CAMERA 35, FOLLOW 68 | `cinematic_galak`, 0, 0 |
| cinematic2 | 8243 | SET_CAMERA_GROUP_Z_OFS | string `-6`, a camera-wide value |
| cinematic2 | 8294 | CAMERA 35, TRACK 66 | `fyyar_pan_track1`, float 0.4000000059604645, 0 |
| cinematic3 | 272 | SET_CAMERA_GROUP | `cinematic3_mon_mothma` |
| cinematic3 | 728 | SET_CAMERA_GROUP | `cinematic3_kyle` |
| cinematic3 | 1271 | SET_CAMERA_GROUP | `good_person` on `cinematic3_jan` |
| cinematic3 | 1593 | SET_CAMERA_GROUP | `between_kyle_jan_focus` |

Cinematic3 and both skip scripts contain no FOLLOW, TRACK or PLAY_ROFF camera
command. Cinematic3 uses separate object ROFF commands below. The
`between_kyle_jan_focus` AFFECT alias has no literal matching entity in the
retail BSP and remains unresolved in this audit.

The retail track starts at source entity 1655 `fyyar_pan_track1`
(-2734, -318, -18), targets entity 1657 `fyyar_pan_track2`
(-2706, -380, -18), and ends there. Neither corner carries speed or radius
overrides. The initial camera ref tag 1656 `fyyar_pan_cam` shares corner 1655's
origin. Source entity 1298 `cinematic_galak` is the cinematic actor subject.

Raven's follow code averages up to 16 group members, sampling actor eyes and
ordinary entity origins when no camera-group tag is set. It applies the camera Z
offset before aiming. A zero follow speed selects 100. Zero initial lerp snaps
once and then resumes smoothing. Follow changes orientation while track changes
position, so both can run together. A normal camera PAN cancels follow and a
normal camera MOVE cancels track.

Track operand zero requests a snap to the first corner. The Raven update treats
the speed operand as units per 100 ms. For the authored 0.4 that is approximately
4 world units per second before any path-corner override. Raven checks whether a
corner is reached within 16 units every 100 ms. Treat path chains as bounded,
acyclic scene dependencies and report missing corners. Keep separate saved
follow and track state on the active native camera. Check both skip paths and
camera cuts for stale state.

## Crystal motion

The native exporter binds the two cinematic crystal models and embeds bounded
ROFF pose samples in the moving prop. A Release fixture uses the retail models,
motion records and relevant script instructions in an isolated room. It checks
the joined spin, detached lowering, scripted visibility, supersession and a
save restored during the spin outside a cinematic. The reflection pass uses
scaled mesh UVs in place of Raven's view-dependent 2D reflection coordinates.
The full cinematic remains unqualified.

The converter accepts the authored opener order with its instant zoom after
MOVE and PAN. A separate Release fixture used cinematic3's retail two-second
MOVE, PAN and ZOOM commands in a sealed room. It measured simultaneous position,
yaw and FOV interpolation, shortest yaw wrap across 180 degrees, and clearing of
the pan when cutting, reopening the camera or returning to first person.

The cinematic2 actor bundle exports native Kyle, Galak and Imperial rigs and
their authored clips. In a sealed fixture, normal movement fired the retail
spawn callback and created one Galak, five officers and one Kyle. The translated
call order preserved the 100 ms wait before Kyle, and his callback began 112 ms
after the spawn sequence started. The sixth officer alias has no retail BSP
entity. Full retail passage and animation playback remain open.

The hand-prop exporter verified the native comlink and crystal transforms
against the retail joint tags. A sealed Release fixture verified the comlink's
world transform on two Kyle poses, rejected a missing joint, and restored two
separate owners from a save. Removing one attachment left the other intact.
The whole-frame screenshot comparison was inconclusive. A subsequent fixed
close-view capture hid the player weapon and held Kyle's pose. In the projected
comlink region, attachment changed 519 pixels, and removal restored all of them.
Both control captures matched. Crystal attachment in the retail finale remains open.

Cinematic3 exports all 29 required native animation clips for Kyle, Jan and
Mon Mothma. A sealed Release fixture loaded their three converted source
entities at the authored positions and yaws, verified nonsolid native AI,
and measured joint movement during representative clips. It did not run the
full cinematic or the skip sequence.

| Script byte | ICARUS command | Archive member | v2 records | Sample interval | Notetracks |
| ---: | --- | --- | ---: | ---: | ---: |
| 1744 | PLAY_ROFF `roff/cinematic3_crystal_rotate` | `scripts/roff/cinematic3_crystal_rotate.rof` | 60 | 50 ms | 0 |
| 3340 | PLAY_ROFF `roff/cinematic3_crystal_lower` | `scripts/roff/cinematic3_crystal_lower.rof` | 40 | 50 ms | 0 |

Both commands run on source entity 1713, a `misc_model_breakable` using
`models/map_objects/cinematics/crystal2.md3`. Its source origin is (724, 25, 80)
and yaw is 170. The first clip is used by `SPINCRYSTAL` inside the persistent
actor callback loop. A later FLUSH AFFECT starts `LOWERCRYSTAL` on the same
owner. Its task join must complete without an older spin completion resuming or
overwriting the new motion.

The files contain an ASCII ROFF signature, four little-endian signed 32-bit
header values, and 32-byte records. Each record stores six little-endian finite
floats for origin and Euler-angle deltas, followed by two signed note fields.
Both clips have exact length `20 + recordCount * 32`. All note fields are
`(-1, 0)`. Reject malformed lengths, out-of-range record counts, invalid sample
intervals, nonfinite data and nonempty note tracks in this subset.

Rotate changes only roll, with zero full-file net delta. Lower has full-file
net translation (0, 0, -16.16501522064209) and zero angular delta. These are
file sums. Raven's non-client playback sets a segment base at each update and
clears the final segment's velocity immediately when completing the movement
task. The visible endpoint can therefore differ from the full-file sum. Check
source runtime poses around the final tick before selecting a native endpoint
policy. Keep the original records and distinguish sample interval, task
completion time and rendered pose in qualification.

Use a native motion path for the converted crystal. Resolve and validate
literal archive dependencies offline. Save the playback position and the active
owner/task generation, release a waiting script only on completion, and make
FLUSH, owner removal and map transition cancel stale motion. ROFF data remains
an ignored generated dependency. Do not activate the complete exit route until
its other camera, actor, script and transition gates are met.

## Initial translation diagnostics

The initial Release standalone translator with literal LOOP reported cinematic2
RUN opcode 32 at byte 9727 and cinematic3 SET_ANIM_HOLDTIME_UPPER at byte 18120.
The translator now links offline RUN dependencies, and the native SDK supports
the upper-pose hold. In the initial check both skip
scripts translate. These are the first emitted-function failures for that
configuration. The writer emits callable block definitions in reverse block
order. In cinematic2, RUN belongs to the later AFFECT block at 9378, whose
function is emitted before the camera-follow and track function for block 7616
and the earlier follow under block 4520. In cinematic3, the upper hold belongs
to the later AFFECT block at 18010. It is emitted before the ROFF task blocks at
1715 and 3310. Translation terminates on the first error, so those reports give
no coverage of the earlier motion commands.

## Release skip-path check

The retail Kejim Base export emitted native runners for both cinematics and
both authored skip callbacks. Native `dmap shadowOpt 1` compiled the scene
and generated AAS. In an isolated Release diagnostic, Kyle was placed at the
authored trigger #41. The engine entered cinematic2 at 2.640 seconds, then
entered cinematic3 at 4.656 seconds after the first skip's two-second wait.
The second skip activated source exit #232 and recorded the Kejim milestone
once. The test stayed in Kejim Base at the Artus Mine boundary.

This check used automatic skipping and a diagnostic teleport. Continuous
play through the map and uninterrupted finale presentation still require
qualification.

The retail audio export resolves both bridge loops and both music cues.
Source speaker #1717 stays at its authored position. Speaker #1716 follows
the activating cinematic Kyle actor. Cleanup removes both loops and replaces
the cinematic cue with the retail Kejim Base exploration track. Raven's
dynamic transitions between exploration and action music remain open.
An isolated Release sound-world check confirmed the stationary and moving
speaker origins, toggle off and on, removal of both active loops, and music
replacement on the same logical channel. Music was muted during the check.

## Installed member identity

| Member | SHA-256 |
| --- | --- |
| `maps/kejim_base.bsp` | `fc08f6e381a374b6df84a6613392b93b5c944dafb75accce9b0d09fd5a023ee6` |
| `scripts/cinematics/cinematic2.ibi` | `f95c86ae91cbc9e66f9060f7f5bf5008b1210c360ae975c8e1110abc452f0603` |
| `scripts/cinematics/cinematic2_skip.ibi` | `4a8b0feb8c60123b7d0f2c506048bc28b038a9a2f3fcf4cf6caaf6dbc6776dcc` |
| `scripts/cinematics/cinematic3.ibi` | `7b25ae0c23bd57ee3390cef80b33279044f0d1f071e419f5e0fd61d35504b502` |
| `scripts/cinematics/cinematic3_skip.ibi` | `19034d00a7b9c371ec258bf6faff7e0b82cd0ab580c653242fca6f449c3b8feb` |
| `scripts/roff/cinematic3_crystal_rotate.rof` | `77e5d106a88ccf92168cacf3aade0ff3edfad0f6869488ca15d7011917a4bcf5` |
| `scripts/roff/cinematic3_crystal_lower.rof` | `2719349aabd7c51a8bc061372bb85ad2ee72b053afc0b383a4531228b5613360` |
