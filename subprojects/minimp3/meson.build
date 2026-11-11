project('minimp3', 'c', default_options: ['default_library=static'])

minimp3_dep = declare_dependency(
  include_directories: include_directories('.'),
  link_with: static_library('minimp3', 'decode.c'),
)
