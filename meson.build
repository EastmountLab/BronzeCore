# SPDX-License-Identifier: MIT OR Apache-2.0
project('bronzecore', 'c', version : '0.1.0', license : 'MIT OR Apache-2.0', meson_version : '>=1.3',
  default_options : ['c_std=c89', 'warning_level=3', 'werror=true', 'buildtype=release', 'default_library=both'])

foreach is_native : [false, true]
  cc = meson.get_compiler('c', native : is_native)
  add_project_arguments(cc.get_supported_arguments(
    '-pedantic-errors', '-Wstrict-prototypes', '-Wold-style-definition'),
    language : 'c', native : is_native)
endforeach

# The generator runs on the build machine, even when the library is cross-built.
grammar_codegen = executable('bronzecore-codegen', 'src/codegen/generate.c',
  native : true, install : false)
grammar_header = custom_target('bronzecore-grammar-header',
  output : 'grammar.h',
  depend_files : files('src/codegen/grammar.define.h'),
  command : [grammar_codegen, '@OUTPUT@'])

bronzecore_inc = include_directories('include')
bronzecore_lib = library('bronzecore', ['src/bronzecore.c', 'src/rules.c', 'src/profile.c', 'src/segment.c', 'src/dictionary.c', grammar_header],
  include_directories : bronzecore_inc, soversion : '0', install : true)
bronzecore_dep = declare_dependency(link_with : bronzecore_lib,
  include_directories : bronzecore_inc, version : meson.project_version())
meson.override_dependency('bronzecore', bronzecore_dep)

install_headers('include/bronzecore.h', subdir : 'bronzecore')
install_data('LICENSE-MIT', 'LICENSE-APACHE',
  install_dir : get_option('datadir') / 'licenses' / 'bronzecore')
pc = import('pkgconfig')
pc.generate(bronzecore_lib, name : 'BronzeCore', filebase : 'bronzecore', subdirs : 'bronzecore',
  description : 'Allocation-free Vietnamese composition engine (C implementation)')

core_tests = ['example', 'test_api_fixes', 'test_audit', 'test_complete', 'test_config',
              'test_core', 'test_grammar', 'test_edge', 'test_edit', 'test_extra',
              'test_immediate', 'test_spell', 'test_keymap_policy', 'test_nfd_marks', 'test_rules', 'test_free_mark', 'test_lexicon', 'test_profile', 'test_segment', 'test_dictionary']
foreach name : core_tests
  exe = executable('c-' + name, 'tests/' + name + '.c',
    dependencies : bronzecore_dep, override_options : ['b_ndebug=false'])
  test('c-' + name, exe, suite : 'c')
endforeach

doxide = find_program('doxide', required : false)
if doxide.found()
  docs_cmd = 'cd "' + meson.project_source_root() + '" && doxide build --output docs'
  run_target('docs', command : [find_program('sh'), '-c', docs_cmd])
endif
