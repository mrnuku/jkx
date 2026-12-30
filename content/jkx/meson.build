# Copyright (C) 2026 JKX
# Link the complete canonical SDK implementation into an independent native
# game module. Runtime game/title selection belongs in src/game; no JKX
# preprocessor variant or forwarding DLL is involved.
module_name = 'jkx-' + game_binary_name
runtime_filename = module_filename_prefix + game_binary_name + game_module_filename_suffix
run_command(py, files('../../tools/build/jkx_runtime.py'), host_system, binary_arch, runtime_filename, check: true)
install_dir = install_root_dir / 'jkx'

if host_system == 'windows'
  game_module = shared_module(
    module_name,
    link_whole: game_core_library,
    link_with: game_idlib_library,
    override_options: game_target_override_options,
    link_args: game_module_link_args,
    vs_module_defs: game_module_defs_file,
    name_prefix: module_filename_prefix,
    install: false,
  )
elif host_system == 'darwin'
  game_module = shared_library(
    module_name,
    link_whole: game_core_library,
    link_with: game_idlib_library,
    override_options: game_target_override_options,
    link_args: game_module_link_args + ['-Wl,-install_name,@loader_path/' + runtime_filename],
    link_depends: game_module_link_depends,
    gnu_symbol_visibility: 'hidden',
    name_prefix: module_filename_prefix,
    name_suffix: 'dylib',
    install: false,
  )
else
  game_module = shared_module(
    module_name,
    link_whole: game_core_library,
    link_with: game_idlib_library,
    override_options: game_target_override_options,
    link_args: game_module_link_args,
    link_depends: game_module_link_depends,
    gnu_symbol_visibility: 'hidden',
    name_prefix: module_filename_prefix,
    install: false,
  )
endif

# Keep linker products in builddir. Stage/install the loader's ordinary module
# filename inside jkx/, leaving baseoq4 and existing target names unchanged.
runtime_module = custom_target(
  'jkx-game-sp',
  input: game_module,
  output: [runtime_filename, 'stage-jkx-module.stamp'],
  command: [
    py, files('../../tools/build/stage_direct_run_game_module.py'),
    '--source', '@INPUT@', '--destination', '@OUTPUT0@', '--stamp', '@OUTPUT1@',
  ],
  build_by_default: true,
  install: true,
  install_dir: [install_dir, false],
)

# Tagging HEAD or changing branches need not trigger Meson reconfiguration.
manifest = custom_target(
  'jkx-manifest',
  input: 'mod.json.in',
  output: 'mod.json',
  command: [
    py, files('../../tools/build/jkx_version.py'),
    '--template', '@INPUT@', '--output', '@OUTPUT@',
    '--engine', openq4_version_base,
  ],
  build_always_stale: true,
  build_by_default: true,
  install: true,
  install_dir: install_dir,
)

runtime_data = [
  ['scripts/common', 'icarus.script'],
  ['scripts/common', 'icarus_events.script'],
  ['af', 'jk3_howler.af'],
  ['fonts', 'OFL.txt'],
  ['fonts/chinese', 'lowpixel.ttf'],
  ['fonts/japanese', 'lowpixel.ttf'],
  ['fonts/korean', 'lowpixel.ttf'],
  ['materials', 'shield_impact.mtr'],
  ['materials', 'cloak.mtr'],
  ['skins', 'cloak.skin'],
  ['glprogs', 'shield_impact.vs'],
  ['glprogs', 'shield_impact.fs'],
  ['def', 'script_runner.def'],
  ['def', 'arena_turret.def'],
  ['def', 'beacon.def'],
  ['def', 'effect_runner.def'],
  ['def', 'emplaced_mp.def'],
  ['def', 'eweb_mp.def'],
  ['def', 'explosion_trail.def'],
  ['def', 'flyby.def'],
  ['def', 'flyby_attack.def'],
  ['def', 'glass.def'],
  ['def', 'hazards.def'],
  ['def', 'beasts.def'],
  ['def', 'ion_cannon.def'],
  ['def', 'laser.def'],
  ['def', 'laser_arm.def'],
  ['def', 'light_switch.def'],
  ['def', 'map_turret.def'],
  ['def', 'portal.def'],
  ['def', 'push.def'],
  ['def', 'rail.def'],
  ['def', 'screenshake.def'],
  ['def', 'speaker.def'],
  ['def', 'spotlight.def'],
  ['def', 'scepter.def'],
  ['def', 'target_beam.def'],
  ['def', 'team_location.def'],
  ['def', 'teleport.def'],
  ['def', 'teleport_emitter.def'],
  ['def', 'train.def'],
  ['def', 'welder.def'],
  ['def', 'world_movers.def'],
  ['materials', 'laser.mtr'],
  ['materials', 'effect_flash.mtr'],
  ['def', 'client_limb.def'],
  ['def', 'corpse.def'],
  ['def', 'jan.def'],
  ['def', 'emplaced.def'],
  ['def', 'mount.def'],
  ['def', 'ammo_all.def'],
  ['def', 'blaster.def'],
  ['def', 'npc_weapon_damage.def'],
  ['def', 'stun_baton.def'],
  ['effects', 'baton_impact.fx'],
  ['effects', 'specialist.fx'],
  ['materials', 'specialist.mtr'],
  ['def', 'sentry.def'],
  ['def', 'portable_sentry.def'],
  ['def', 'interrogator_runtime.def'],
  ['def', 'gonk.def'],
  ['def', 'galak_mech.def'],
  ['def', 'player_pit2.def'],
  ['def', 'player_shared.def'],
  ['def', 'player_outcast.def'],
  ['sound', 'holdables.sndshd'],
  ['sound', 'scepter.sndshd'],
  ['def', 'forcegem.def'],
  ['def', 'mouse.def'],
  ['effects', 'force_arc.fx'],
  ['effects', 'shock_arc.fx'],
  ['effects', 'shock_arc_mp.fx'],
  ['effects', 'drain_arc.fx'],
  ['effects', 'force_touch.fx'],
  ['materials', 'force_puff.mtr'],
  ['effects', 'probe_explosion.fx'],
  ['effects', 'turret_pain.fx'],
  ['effects', 'turret_explosion.fx'],
  ['effects', 'medium_explosion.fx'],
  ['effects', 'flechette_wall.fx'],
  ['effects', 'rocket_wall.fx'],
  ['effects', 'small_explosion.fx'],
  ['materials', 'droid_shock.mtr'],
  ['materials', 'charge_light.mtr'],
  ['materials', 'cinematic_dissolve.mtr'],
  ['materials', 'classic_hud.mtr'],
  ['materials', 'hud_model.mtr'],
  ['def', 'classic_hud.def'],
  ['materials', 'saber.mtr'],
  ['textures/effects', 'saber_filament.tga'],
  ['effects', 'saber_contact.fx'],
  ['effects', 'saber_entity_sparks.fx'],
  ['effects', 'saber_flesh_smoke.fx'],
  ['effects', 'blaster_deflect.fx'],
  ['effects', 'bowcaster_deflect.fx'],
  ['effects', 'bowcaster_bounce_wall.fx'],
  ['effects', 'bryar_wall_impact2.fx'],
  ['effects', 'bryar_wall_impact2_jk2mp.fx'],
  ['effects', 'bryar_wall_impact3.fx'],
  ['effects', 'bryar_wall_impact3_jk2mp.fx'],
  ['effects', 'blaster_wall_sparks.fx'],
  ['effects', 'repeater_wall_spark.fx'],
  ['materials', 'wall_sparks.mtr'],
  ['def', 'probe_runtime.def'],
  ['guis', 'wristcomm.gui'],
  ['guis/hud', 'subtitles.rui'],
  ['guis/loading', 'initialization.rui'],
  ['guis/menu', 'connect.rui'],
  ['guis/menu', 'createserver.rui'],
  ['guis/menu', 'jedi.rui'],
  ['guis/menu', 'joingame.rui'],
  ['guis/menu', 'loadgame.rui'],
  ['guis/menu', 'mp_welcome.rui'],
  ['guis/menu', 'msgbox.rui'],
  ['guis/menu', 'multiplayer.rui'],
  ['guis/menu', 'outcast_loading.rui'],
  ['guis/menu', 'academy_loading.rui'],
  ['guis/menu', 'arena_loading.rui'],
  ['guis/menu/settings', 'controls.rui'],
  ['guis/menu/settings', 'game.rui'],
  ['guis/menu/settings', 'system.rui'],
  ['guis/menu', 'settings.rui'],
  ['guis/menu', 'singleplayer.rui'],
  ['guis/menu/touch', 'controls.rui'],
  ['guis/menu/touch', 'createserver.rui'],
  ['guis/menu/touch', 'game.rui'],
  ['guis/menu/touch', 'joingame.rui'],
  ['guis/menu/touch', 'loadgame.rui'],
  ['guis/menu/touch', 'mp_welcome.rui'],
  ['guis/menu/touch', 'msgbox.rui'],
  ['guis/menu/touch', 'multiplayer.rui'],
  ['guis/menu/touch', 'system.rui'],
  ['guis/hud', 'mission_loadout.rui'],
  ['guis/hud', 'mission_select.rui'],
  ['guis/hud', 'status_academy.rui'],
  ['guis/hud', 'status_campaign.rui'],
  ['guis/hud', 'status_outcast.rui'],
  ['guis/hud', 'status_selector.rui'],
  ['guis/hud', 'pad_academy.rui'],
  ['guis/hud', 'status_vehicle.rui'],
  ['guis/hud', 'status_lock.rui'],
  ['guis/hud', 'status_blob.rui'],
  ['guis/hud', 'status_tint.rui'],
  ['guis/hud', 'status_optics.rui'],
  ['guis/hud', 'status_target.rui'],
  ['guis/hud', 'status_sight.rui'],
  ['guis/hud', 'status_messages.rui'],
  ['guis/hud', 'status_flash.rui'],
  ['guis/hud', 'status_network.rui'],
  ['guis/hud', 'status_powers.rui'],
  ['guis/hud', 'status_scores.rui'],
  ['guis/hud', 'status_radar.rui'],
  ['guis/hud', 'status_siege.rui'],
  ['guis/hud', 'status_duel.rui'],
  ['guis/hud', 'status_team.rui'],
  ['guis/hud', 'status_chat.rui'],
  ['guis/hud', 'status_center.rui'],
  ['guis/hud', 'status_damage.rui'],
  ['guis/hud', 'status_standings.rui'],
  ['guis/hud', 'status_notices.rui'],
  ['guis/hud', 'status_credits.rui'],
  ['guis/hud', 'arena_network.rui'],
  ['guis/hud', 'arena_hacking.rui'],
  ['guis/hud', 'arena_popup.rui'],
  ['guis/hud', 'force_allocation.rui'],
  ['guis/hud', 'player_setup.rui'],
  ['guis/hud', 'saber_setup.rui'],
  ['guis/hud', 'classic_controls.rui'],
  ['guis/hud', 'classic_cursor.rui'],
  ['guis/hud', 'mission_failed.rui'],
  ['guis/hud', 'classic_siege.rui'],
  ['guis/hud', 'classic_objectives.rui'],
  ['guis/hud', 'classic_briefing.rui'],
  ['guis/hud', 'classic_round.rui'],
  ['guis/hud', 'saber_campaign.rui'],
  ['guis/hud', 'remastered_objectives.rui'],
  ['guis/hud', 'remastered_objectives_strogg.rui'],
  ['', 'lighting.cfg'],
  ['', 'force_controls.cfg'],
  ['', 'controls.cfg'],
]
languages = [
  'english', 'spanish', 'italian', 'german', 'french', 'russian', 'polish', 'korean', 'japanese',
  'chinese', 'brazilian', 'czech', 'hungarian', 'turkish', 'ukrainian',
]
foreach language : languages
  runtime_data += [['strings', language + '_jkx.lang']]
  runtime_data += [['strings', language + '_jk3_failures.lang']]
  if language not in ['english', 'french', 'german', 'spanish']
    runtime_data += [['strings', language + '_jkx_captions.lang']]
    runtime_data += [['strings', language + '_jkx_classic.lang']]
    runtime_data += [['strings', language + '_jk2_results.lang'], ['strings', language + '_jk3_results.lang']]
  endif
endforeach
install_subdir('maprules', install_dir: install_dir)
ui_documents = []
pack_inputs = []
pack_members = []
foreach entry : runtime_data
  relative = entry[0] == '' ? entry[1] : entry[0] / entry[1]
  pack_inputs += files(relative)
  if relative.endswith('.rui')
    ui_documents += files(relative)
  endif
  pack_members += ['--member', relative]
endforeach
pack = custom_target(
  'jkx-pack',
  input: pack_inputs,
  output: 'jkx.pk4',
  command: [
    py, files('../../tools/build/build_jkx_pack.py'),
    '--source-dir', meson.current_source_dir(), '--out', '@OUTPUT@',
  ] + pack_members,
  depend_files: files('../../tools/build/openq4_pak.py'),
  build_by_default: true,
  install: true,
  install_dir: install_dir,
)

# Meson owns the receipt here while the loader requires the payload under
# builddir/jkx. A single stat-only verification also repairs deleted or stale
# payloads when the build graph itself has no changes.
direct_run = custom_target(
  'jkx-stage-direct-run',
  input: [runtime_module[0], manifest, pack],
  output: 'stage-jkx-direct-run.stamp',
  command: [
    py, files('../../tools/build/stage_jkx_runtime.py'),
    '--runtime-root', meson.project_build_root() / 'jkx',
    '--stamp', '@OUTPUT@',
    '--entry', '@INPUT0@', runtime_filename,
    '--entry', '@INPUT1@', 'mod.json',
    '--entry', '@INPUT2@', 'jkx.pk4',
  ],
  depend_files: files('../../tools/build/stage_direct_run_game_module.py'),
  build_always_stale: true,
  build_by_default: true,
)

alias_target('jkx-mod', direct_run)

if not meson.is_cross_build()
  if is_variable('openq4_ui_model_scene_test')
    test('jkx-ui-model-scene', openq4_ui_model_scene_test,
      args: ui_documents, suite: 'jkx', timeout: 90)
  endif
  test('jkx-icarus-pack', py,
    args: [files('../../tools/tests/jkx_icarus_pack.py'), '--build-dir', meson.project_build_root()],
    depends: [pack], suite: 'jkx')
  test('jkx-ui-pack', py,
    args: [files('../../tools/tests/jkx_ui_pack.py'), '--build-dir', meson.project_build_root(), '--rebuild'],
    depends: [direct_run], suite: 'jkx', timeout: 90)
  test('jkx-version', py, args: files('../../tools/tests/jkx_version_test.py'), suite: 'jkx')
  test('jkx-windows-stage', py, args: files('../../tools/tests/jkx_windows_stage.py'), suite: 'jkx')
  test('jkx-incremental-staging', py, args: files('../../tools/tests/stage_runtime.py'), suite: 'jkx')
  test(
    'jkx-native-module',
    py,
    args: [files('../../tools/tests/mod_module.py'), '--build-dir', meson.project_build_root()],
    depends: [direct_run],
    suite: 'jkx',
    timeout: 60,
  )
endif
