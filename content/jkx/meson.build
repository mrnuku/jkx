# Link the complete canonical SDK implementation into an independent native
# game module. Runtime game/title selection belongs in src/game; no JKX
# preprocessor variant or forwarding DLL is involved.
jkx_module_name = 'jkx-' + game_sp_binary_name
jkx_runtime_filename = module_filename_prefix + game_sp_binary_name + game_module_filename_suffix
jkx_install_dir = install_root_dir / 'jkx'

if host_system == 'windows'
  jkx_game_module = shared_module(
    jkx_module_name,
    link_whole: game_sp_core_library,
    link_with: game_idlib_library,
    override_options: game_target_override_options,
    link_args: game_module_link_args,
    vs_module_defs: game_sp_module_defs_file,
    name_prefix: module_filename_prefix,
    install: false,
  )
elif host_system == 'darwin'
  jkx_game_module = shared_library(
    jkx_module_name,
    link_whole: game_sp_core_library,
    link_with: game_idlib_library,
    override_options: game_target_override_options,
    link_args: game_module_link_args + ['-Wl,-install_name,@loader_path/' + jkx_runtime_filename],
    link_depends: game_module_link_depends,
    gnu_symbol_visibility: 'hidden',
    name_prefix: module_filename_prefix,
    name_suffix: 'dylib',
    install: false,
  )
else
  jkx_game_module = shared_module(
    jkx_module_name,
    link_whole: game_sp_core_library,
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
jkx_runtime_module = custom_target(
  'jkx-game-sp',
  input: jkx_game_module,
  output: [jkx_runtime_filename, 'stage-jkx-module.stamp'],
  command: [
    py, files('../../tools/build/stage_direct_run_game_module.py'),
    '--source', '@INPUT@', '--destination', '@OUTPUT0@', '--stamp', '@OUTPUT1@',
  ],
  build_by_default: true,
  install: true,
  install_dir: [jkx_install_dir, false],
)

jkx_direct_run = custom_target(
  'jkx-stage-direct-run',
  input: jkx_runtime_module[0],
  output: 'stage-jkx-direct-run.stamp',
  command: [
    py, files('../../tools/build/stage_direct_run_game_module.py'),
    '--source', '@INPUT@',
    '--destination', meson.project_build_root() / 'jkx' / jkx_runtime_filename,
    '--stamp', '@OUTPUT@',
  ],
  build_always_stale: true,
  build_by_default: true,
)

jkx_manifest_conf = configuration_data()
jkx_manifest_conf.set('OPENQ4_VERSION_BASE', openq4_version_base)
jkx_manifest = configure_file(
  input: 'mod.json.in', output: 'mod.json', configuration: jkx_manifest_conf,
)
install_data(jkx_manifest, install_dir: jkx_install_dir)
jkx_direct_manifest = custom_target(
  'jkx-stage-manifest',
  input: jkx_manifest,
  output: 'stage-jkx-manifest.stamp',
  command: [
    py, files('../../tools/build/stage_direct_run_game_module.py'),
    '--source', '@INPUT@',
    '--destination', meson.project_build_root() / 'jkx' / 'mod.json',
    '--stamp', '@OUTPUT@',
  ],
  build_always_stale: true,
  build_by_default: true,
)

jkx_runner_def = files('def/script_runner.def')
install_data(jkx_runner_def, install_dir: jkx_install_dir / 'def')
jkx_direct_runner_def = custom_target(
  'jkx-stage-runner-def',
  input: jkx_runner_def,
  output: 'stage-jkx-runner-def.stamp',
  command: [
    py, files('../../tools/build/stage_direct_run_game_module.py'),
    '--source', '@INPUT@',
    '--destination', meson.project_build_root() / 'jkx' / 'def' / 'script_runner.def',
    '--stamp', '@OUTPUT@',
  ],
  build_always_stale: true,
  build_by_default: true,
)

jkx_jan_def = files('def/jan.def')
install_data(jkx_jan_def, install_dir: jkx_install_dir / 'def')
jkx_direct_jan_def = custom_target(
  'jkx-stage-jan-def',
  input: jkx_jan_def,
  output: 'stage-jkx-jan-def.stamp',
  command: [
    py, files('../../tools/build/stage_direct_run_game_module.py'),
    '--source', '@INPUT@',
    '--destination', meson.project_build_root() / 'jkx' / 'def' / 'jan.def',
    '--stamp', '@OUTPUT@',
  ],
  build_always_stale: true,
  build_by_default: true,
)

jkx_emplaced_def = files('def/emplaced.def')
install_data(jkx_emplaced_def, install_dir: jkx_install_dir / 'def')
jkx_direct_emplaced_def = custom_target(
  'jkx-stage-emplaced-def',
  input: jkx_emplaced_def,
  output: 'stage-jkx-emplaced-def.stamp',
  command: [
    py, files('../../tools/build/stage_direct_run_game_module.py'),
    '--source', '@INPUT@',
    '--destination', meson.project_build_root() / 'jkx' / 'def' / 'emplaced.def',
    '--stamp', '@OUTPUT@',
  ],
  build_always_stale: true,
  build_by_default: true,
)

jkx_sentry_def = files('def/sentry.def')
install_data(jkx_sentry_def, install_dir: jkx_install_dir / 'def')
jkx_direct_sentry_def = custom_target(
  'jkx-stage-sentry-def',
  input: jkx_sentry_def,
  output: 'stage-jkx-sentry-def.stamp',
  command: [
    py, files('../../tools/build/stage_direct_run_game_module.py'),
    '--source', '@INPUT@',
    '--destination', meson.project_build_root() / 'jkx' / 'def' / 'sentry.def',
    '--stamp', '@OUTPUT@',
  ],
  build_always_stale: true,
  build_by_default: true,
)

jkx_interrogator_def = files('def/jkx_interrogator_runtime.def')
install_data(jkx_interrogator_def, install_dir: jkx_install_dir / 'def')
jkx_direct_interrogator_def = custom_target(
  'jkx-stage-interrogator-def',
  input: jkx_interrogator_def,
  output: 'stage-jkx-interrogator-def.stamp',
  command: [
    py, files('../../tools/build/stage_direct_run_game_module.py'),
    '--source', '@INPUT@',
    '--destination', meson.project_build_root() / 'jkx' / 'def' / 'jkx_interrogator_runtime.def',
    '--stamp', '@OUTPUT@',
  ],
  build_always_stale: true,
  build_by_default: true,
)

jkx_gonk_def = files('def/gonk.def')
install_data(jkx_gonk_def, install_dir: jkx_install_dir / 'def')
jkx_direct_gonk_def = custom_target(
  'jkx-stage-gonk-def',
  input: jkx_gonk_def,
  output: 'stage-jkx-gonk-def.stamp',
  command: [
    py, files('../../tools/build/stage_direct_run_game_module.py'),
    '--source', '@INPUT@',
    '--destination', meson.project_build_root() / 'jkx' / 'def' / 'gonk.def',
    '--stamp', '@OUTPUT@',
  ],
  build_always_stale: true,
  build_by_default: true,
)

jkx_probe_def = files('def/jkx_probe_runtime.def')
install_data(jkx_probe_def, install_dir: jkx_install_dir / 'def')
jkx_direct_probe_def = custom_target(
  'jkx-stage-probe-def',
  input: jkx_probe_def,
  output: 'stage-jkx-probe-def.stamp',
  command: [
    py, files('../../tools/build/stage_direct_run_game_module.py'),
    '--source', '@INPUT@',
    '--destination', meson.project_build_root() / 'jkx' / 'def' / 'jkx_probe_runtime.def',
    '--stamp', '@OUTPUT@',
  ],
  build_always_stale: true,
  build_by_default: true,
)

jkx_objective_strings = files('strings/english_jkx.lang')
install_data(jkx_objective_strings, install_dir: jkx_install_dir / 'strings')
jkx_direct_strings = custom_target(
  'jkx-stage-objective-strings',
  input: jkx_objective_strings,
  output: 'stage-jkx-objective-strings.stamp',
  command: [
    py, files('../../tools/build/stage_direct_run_game_module.py'),
    '--source', '@INPUT@',
    '--destination', meson.project_build_root() / 'jkx' / 'strings' / 'english_jkx.lang',
    '--stamp', '@OUTPUT@',
  ],
  build_always_stale: true,
  build_by_default: true,
)

jkx_lighting_cfg = files('jkx_lighting.cfg')
install_data(jkx_lighting_cfg, install_dir: jkx_install_dir)
jkx_direct_lighting_cfg = custom_target(
  'jkx-stage-lighting-config',
  input: jkx_lighting_cfg,
  output: 'stage-jkx-lighting-config.stamp',
  command: [
    py, files('../../tools/build/stage_direct_run_game_module.py'),
    '--source', '@INPUT@',
    '--destination', meson.project_build_root() / 'jkx' / 'jkx_lighting.cfg',
    '--stamp', '@OUTPUT@',
  ],
  build_always_stale: true,
  build_by_default: true,
)

jkx_force_cfg = files('jkx_force_controls.cfg')
install_data(jkx_force_cfg, install_dir: jkx_install_dir)
jkx_direct_force_cfg = custom_target(
  'jkx-stage-force-config',
  input: jkx_force_cfg,
  output: 'stage-jkx-force-config.stamp',
  command: [
    py, files('../../tools/build/stage_direct_run_game_module.py'),
    '--source', '@INPUT@',
    '--destination', meson.project_build_root() / 'jkx' / 'jkx_force_controls.cfg',
    '--stamp', '@OUTPUT@',
  ],
  build_always_stale: true,
  build_by_default: true,
)

jkx_controls_cfg = files('jkx_controls.cfg')
install_data(jkx_controls_cfg, install_dir: jkx_install_dir)
jkx_direct_controls_cfg = custom_target(
  'jkx-stage-controls-config',
  input: jkx_controls_cfg,
  output: 'stage-jkx-controls-config.stamp',
  command: [
    py, files('../../tools/build/stage_direct_run_game_module.py'),
    '--source', '@INPUT@',
    '--destination', meson.project_build_root() / 'jkx' / 'jkx_controls.cfg',
    '--stamp', '@OUTPUT@',
  ],
  build_always_stale: true,
  build_by_default: true,
)

alias_target('jkx-mod', jkx_direct_controls_cfg, jkx_direct_force_cfg, jkx_direct_lighting_cfg, jkx_direct_strings, jkx_runtime_module, jkx_direct_run, jkx_direct_manifest, jkx_direct_runner_def, jkx_direct_jan_def, jkx_direct_emplaced_def, jkx_direct_sentry_def, jkx_direct_interrogator_def, jkx_direct_probe_def, jkx_direct_gonk_def)

if not meson.is_cross_build()
  test(
    'jkx-native-module',
    py,
    args: [files('../../tools/tests/jkx_mod_module.py'), '--build-dir', meson.project_build_root()],
    depends: [jkx_direct_run, jkx_direct_manifest],
    suite: 'jkx',
    timeout: 60,
  )
endif
