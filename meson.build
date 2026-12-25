project('singularity-atelier',
  version: '0.1.0',
  meson_version: '>= 0.59.0'
)

i18n = import('i18n')
subdir('po')

plugin_dir = get_option('libdir') / 'singularity-atelier' / 'plugins' / 'cut-list'

if get_option('legacy_vala')
  subdir('legacy')
elif get_option('foundation_binary') == ''
  foundationc = find_program('foundationc')
  run_command('foundation', 'package', 'prepare', meson.current_source_dir() / 'singularity-atelier', check: true)
  custom_target('singularity-atelier',
    output: 'singularity-atelier',
    command: [foundationc, 'build', meson.current_source_dir() / 'singularity-atelier',
              '--backend', 'llvm', '--native-link', 'sinty-system-core', '-o', '@OUTPUT@'],
    build_always_stale: true,
    build_by_default: true,
    install: true,
    install_dir: get_option('bindir')
  )
  run_command('foundation', 'package', 'prepare', meson.current_source_dir() / 'atelier-cut-list', check: true)
  cut_list_bundle = custom_target('cut-list-bundle',
    output: 'cut-list-bundle',
    command: [foundationc, 'build-library', meson.current_source_dir() / 'atelier-cut-list',
              '--backend', 'llvm', '--kind', 'shared', '-o', '@OUTPUT@'],
    build_always_stale: true
  )
  custom_target('atelier-cut-list',
    input: cut_list_bundle,
    output: 'libatelier-cut-list.so',
    command: ['cp', '@INPUT@' / 'lib' / 'libatelier-cut-list.so', '@OUTPUT@'],
    build_by_default: true,
    install: true,
    install_dir: plugin_dir
  )
  install_data('atelier-cut-list/cut-list.plugin', install_dir: plugin_dir)
else
  install_data(get_option('foundation_binary'),
    rename: 'singularity-atelier',
    install_mode: 'rwxr-xr-x',
    install_dir: get_option('bindir')
  )
  if get_option('foundation_plugin') != ''
    install_data(get_option('foundation_plugin'),
      rename: 'libatelier-cut-list.so',
      install_mode: 'rwxr-xr-x',
      install_dir: plugin_dir
    )
    install_data('atelier-cut-list/cut-list.plugin', install_dir: plugin_dir)
  endif
endif

install_data('singularity-atelier/native/atelier_plugin.h',
  rename: 'atelier-plugin.h',
  install_dir: get_option('includedir')
)

install_data('data/avatar/body.bin',
  install_dir: get_option('datadir') / 'singularity-atelier' / 'avatar'
)
install_subdir('data/icons/scalable',
  install_dir: get_option('datadir') / 'singularity-atelier' / 'icons' / 'hicolor' / 'scalable' / 'apps',
  strip_directory: true
)
install_subdir('data/icons/symbolic',
  install_dir: get_option('datadir') / 'singularity-atelier' / 'icons' / 'hicolor' / 'scalable' / 'actions',
  strip_directory: true
)

install_data('data/dev.sinty.atelier.desktop',
  install_dir: get_option('datadir') / 'applications'
)
install_data('data/dev.sinty.atelier.gschema.xml',
  install_dir: get_option('datadir') / 'glib-2.0' / 'schemas'
)
install_data('data/dev.sinty.atelier.json',
  install_dir: get_option('datadir') / 'singularity' / 'app-settings'
)
install_data('data/dev.sinty.atelier.open.ini',
  install_dir: get_option('datadir') / 'singularity' / 'files-actions'
)
install_data('data/dev.sinty.atelier.xml',
  install_dir: get_option('datadir') / 'mime' / 'packages'
)
install_data('data/dev.sinty.atelier.metainfo.xml',
  install_dir: get_option('datadir') / 'metainfo'
)
install_data('data/icons/dev.sinty.atelier.svg',
  install_dir: get_option('datadir') / 'icons' / 'hicolor' / 'scalable' / 'apps'
)

iride = find_program('iride', required: get_option('iride'))
if iride.found()
  custom_target('iride-icon',
    input: 'data/icons/iride/iride.json',
    output: 'dev.sinty.atelier.iride',
    depend_files: files(
      'data/icons/iride/layers/000.svg',
      'data/icons/iride/layers/001.svg',
      'data/icons/iride/layers/002.svg',
      'data/icons/iride/layers/003.svg',
      'data/icons/iride/layers/004.svg',
      'data/icons/iride/layers/005.svg',
      'data/icons/iride/layers/006.svg',
      'data/icons/iride/layers/007.svg',
      'data/icons/iride/layers/008.svg',
      'data/icons/iride/layers/009.svg',
      'data/icons/iride/layers/010.svg',
      'data/icons/iride/layers/011.svg',
      'data/icons/iride/layers/012.svg',
      'data/icons/iride/layers/013.svg',
      'data/icons/iride/layers/014.svg',
      'data/icons/iride/layers/015.svg',
      'data/icons/iride/layers/016.svg',
      'data/icons/iride/layers/017.svg',
      'data/icons/iride/layers/018.svg',
      'data/icons/iride/layers/019.svg',
      'data/icons/iride/layers/020.svg',
      'data/icons/iride/layers/021.svg',
      'data/icons/iride/layers/022.svg',
      'data/icons/iride/layers/023.svg',
      'data/icons/iride/layers/024.svg',
      'data/icons/iride/layers/025.svg',
      'data/icons/iride/layers/026.svg',
      'data/icons/iride/layers/027.svg',
      'data/icons/iride/layers/028.svg',
      'data/icons/iride/layers/029.svg',
    ),
    command: [iride, 'build', meson.current_source_dir() / 'data' / 'icons' / 'iride', '@OUTPUT@'],
    install: true,
    install_dir: get_option('datadir') / 'icons' / 'hicolor' / 'scalable' / 'apps'
  )
endif

install_data('data/capabilities/dev.sinty.Collab.Pattern1.ini',
  install_dir: get_option('datadir') / 'singularity' / 'capabilities')
atelier_service_conf = configuration_data()
atelier_service_conf.set('bindir', get_option('prefix') / get_option('bindir'))
configure_file(
  input: 'data/dev.sinty.atelier.service.in',
  output: 'dev.sinty.atelier.service',
  configuration: atelier_service_conf,
  install: true,
  install_dir: get_option('datadir') / 'dbus-1' / 'services'
)

install_subdir('guide/C',
  install_dir: get_option('datadir') / 'singularity' / 'help'
)
