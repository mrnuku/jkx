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

jkx_manifest_conf = configuration_data()
jkx_manifest_conf.set('OPENQ4_VERSION_BASE', openq4_version_base)
jkx_manifest = configure_file(
  input: 'mod.json.in', output: 'mod.json', configuration: jkx_manifest_conf,
)
install_data(jkx_manifest, install_dir: jkx_install_dir)

jkx_runtime_data = [
  ['def', 'script_runner.def'],
  ['def', 'jan.def'],
  ['def', 'emplaced.def'],
  ['def', 'sentry.def'],
  ['def', 'jkx_interrogator_runtime.def'],
  ['def', 'gonk.def'],
  ['materials', 'jkx_charge_light.mtr'],
  ['materials', 'jkx_saber.mtr'],
  ['textures/effects', 'jkx_saber_filament.tga'],
  ['effects', 'jkx_saber_contact.fx'],
  ['effects', 'jkx_saber_entity_sparks.fx'],
  ['effects', 'jkx_blaster_wall_sparks.fx'],
  ['effects', 'jkx_repeater_wall_spark.fx'],
  ['materials', 'jkx_wall_sparks.mtr'],
  ['def', 'jkx_probe_runtime.def'],
  ['guis/hud', 'remastered_objectives.rui'],
  ['guis/hud', 'remastered_objectives_strogg.rui'],
  ['', 'jkx_lighting.cfg'],
  ['', 'jkx_force_controls.cfg'],
  ['', 'jkx_controls.cfg'],
]
jkx_languages = [
  'english', 'spanish', 'italian', 'german', 'french', 'russian', 'polish', 'korean', 'japanese',
  'chinese', 'brazilian', 'czech', 'hungarian', 'turkish', 'ukrainian',
]
foreach language : jkx_languages
  jkx_runtime_data += [['strings', language + '_jkx.lang']]
  if language not in ['english', 'french', 'german', 'spanish']
    jkx_runtime_data += [['strings', language + '_jkx_captions.lang']]
  endif
endforeach
jkx_pack_inputs = []
jkx_pack_members = []
foreach entry : jkx_runtime_data
  relative = entry[0] == '' ? entry[1] : entry[0] / entry[1]
  jkx_pack_inputs += files(relative)
  jkx_pack_members += ['--member', relative]
endforeach
jkx_pack = custom_target(
  'jkx-pack',
  input: jkx_pack_inputs,
  output: 'jkx.pk4',
  command: [
    py, files('../../tools/build/build_jkx_pack.py'),
    '--source-dir', meson.current_source_dir(), '--out', '@OUTPUT@',
  ] + jkx_pack_members,
  depend_files: files('../../tools/build/openq4_pak.py'),
  build_by_default: true,
  install: true,
  install_dir: jkx_install_dir,
)

# Meson owns the receipt here while the loader requires the payload under
# builddir/jkx. A single stat-only verification also repairs deleted or stale
# payloads when the build graph itself has no changes.
jkx_direct_run = custom_target(
  'jkx-stage-direct-run',
  input: [jkx_runtime_module[0], jkx_manifest, jkx_pack],
  output: 'stage-jkx-direct-run.stamp',
  command: [
    py, files('../../tools/build/stage_jkx_runtime.py'),
    '--runtime-root', meson.project_build_root() / 'jkx',
    '--stamp', '@OUTPUT@',
    '--entry', '@INPUT0@', jkx_runtime_filename,
    '--entry', '@INPUT1@', 'mod.json',
    '--entry', '@INPUT2@', 'jkx.pk4',
  ],
  depend_files: files('../../tools/build/stage_direct_run_game_module.py'),
  build_always_stale: true,
  build_by_default: true,
)

alias_target('jkx-mod', jkx_direct_run)

if not meson.is_cross_build()
  test('jkx-incremental-staging', py, args: files('../../tools/tests/jkx_stage_runtime.py'), suite: 'jkx')
  test(
    'jkx-native-module',
    py,
    args: [files('../../tools/tests/jkx_mod_module.py'), '--build-dir', meson.project_build_root()],
    depends: [jkx_direct_run],
    suite: 'jkx',
    timeout: 60,
  )
endif
