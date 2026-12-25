# SPDX-FileCopyrightText: 2026 Kazoku <k4zoku@disr.it>
#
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
bronzecore_sources = ['src/bronzecore.c', 'src/rules.c', 'src/profile.c',
                      'src/segment.c', 'src/dictionary.c', grammar_header]
standalone = not meson.is_subproject()
bronzecore_lib = library('bronzecore', bronzecore_sources,
  include_directories : bronzecore_inc, soversion : '0', install : standalone)
bronzecore_dep = declare_dependency(link_with : bronzecore_lib,
  include_directories : bronzecore_inc, version : meson.project_version())
meson.override_dependency('bronzecore', bronzecore_dep)

common_dictionary_notices = files('data/vi-common.sources.md', 'data/CC0-1.0.txt')
if standalone
  install_headers('include/bronzecore.h', subdir : 'bronzecore')
  install_data('LICENSE-MIT', 'LICENSE-APACHE',
    install_dir : get_option('datadir') / 'licenses' / 'bronzecore')
  install_data('data/compose/XCompose',
    install_dir : get_option('datadir') / 'bronzecore')
  pc = import('pkgconfig')
  pc.generate(bronzecore_lib, name : 'BronzeCore', filebase : 'bronzecore', subdirs : 'bronzecore',
    description : 'Allocation-free Vietnamese composition engine (C implementation)')
endif

core_tests = ['example', 'test_api_fixes', 'test_audit', 'test_complete', 'test_config',
              'test_core', 'test_grammar', 'test_edge', 'test_edit', 'test_extra',
              'test_immediate', 'test_spell', 'test_keymap_policy', 'test_nfd_marks', 'test_rules', 'test_free_mark', 'test_foreign_onset', 'test_lexicon', 'test_profile', 'test_segment', 'test_dictionary', 'test_output', 'test_xkb_compose']
foreach name : core_tests
  exe = executable('c-' + name, 'tests/' + name + '.c',
    dependencies : bronzecore_dep, override_options : ['b_ndebug=false'])
  test('c-' + name, exe, suite : 'c')
endforeach

# Test data is generated on the build machine, including during cross builds.
# Neither the tool nor its corpus is linked into the target library.
keygen_dep = bronzecore_dep
if meson.is_cross_build()
  keygen_host_core = static_library('bronzecore-keygen-host', bronzecore_sources,
    include_directories : bronzecore_inc, native : true, install : false)
  keygen_dep = declare_dependency(link_with : keygen_host_core,
    include_directories : bronzecore_inc)
endif
keygen = executable('bronzecore-keygen',
  'tools/keygen.c', 'tools/keygen_search.c',
  dependencies : keygen_dep, native : true, install : false)
keygen_search_test = executable('c-test_keygen_search',
  'tests/test_keygen_search.c', 'tools/keygen_search.c',
  include_directories : include_directories('tools'), dependencies : keygen_dep,
  native : true)
test('c-test_keygen_search', keygen_search_test, suite : 'c')
common_dictionary = files('data/vi-common.txt')
keygen_fixture = custom_target('keygen-corpus',
  input : common_dictionary, output : 'keygen-corpus.tsv',
  command : [keygen, '--corpus', '@INPUT@', '@OUTPUT@'])
keygen_replay = executable('c-test_keygen_corpus', 'tests/test_keygen_corpus.c',
  dependencies : bronzecore_dep)
test('c-test_keygen_corpus', keygen_replay,
  args : [keygen_fixture, common_dictionary, '100'], depends : keygen_fixture,
  suite : 'c', timeout : 120)

doxide = find_program('doxide', required : false)
if doxide.found()
  docs_cmd = 'cd "' + meson.project_source_root() + '" && doxide build --output docs'
  run_target('docs', command : [find_program('sh'), '-c', docs_cmd])
endif

if get_option('wasm')
  # This target is orthogonal to the native/cross-compiled library. Clang
  # supplies freestanding compiler headers and lld links the wasm module.
  wasm_cc = find_program('clang', native : true)
  wasm_sources = files('src/bronzecore.c', 'src/rules.c', 'src/profile.c',
    'src/segment.c', 'src/dictionary.c', 'wasm/adapter.c', 'wasm/memory.c')
  wasm_exports = [
    'bc_reset', 'bc_preset', 'bc_rules_ptr', 'bc_rules_staging_ptr',
    'bc_rules_count', 'bc_set_rules', 'bc_config', 'bc_set_config',
    'bc_key', 'bc_edit', 'bc_delete_chars', 'bc_output_ptr', 'bc_output_bytes',
    'bc_render', 'bc_commit', 'bc_raw', 'bc_profile_ptr', 'bc_profile_serialize',
    'bc_profile_deserialize',
  ]
  wasm_export_args = []
  foreach symbol : wasm_exports
    wasm_export_args += ['-Wl,--export=' + symbol]
  endforeach
  wasm_install_dir = get_option('datadir') / 'bronzecore' / 'wasm'
  wasm_module = custom_target('bronzecore-wasm',
    input : wasm_sources,
    output : 'bronzecore.wasm',
    depends : grammar_header,
    depend_files : files('include/bronzecore.h', 'src/key_action.h', 'tools/utf8-buffer.h'),
    command : [wasm_cc, '--target=wasm32-unknown-unknown', '-std=c89',
      '-pedantic-errors', '-Wall', '-Wextra', '-Werror', '-Wstrict-prototypes',
      '-Wold-style-definition', '-O3', '-ffreestanding', '-fno-builtin',
      '-nostdlib', '-flto', '-DBRONZECORE_HAVE_STDINT=0',
      '-Dbronze_memcpy=memcpy', '-Dbronze_memmove=memmove',
      '-Dbronze_memcmp=memcmp', '-Dbronze_memchr=memchr', '-Dbronze_strlen=strlen',
      '-I' + meson.current_build_dir(),
      '-I' + meson.current_source_dir() / 'include',
      '-Wl,--no-entry,--export-memory,--gc-sections,--strip-all',
      '-Wl,-z,stack-size=16384,--initial-memory=65536,--max-memory=65536',
      wasm_export_args, '@INPUT@', '-o', '@OUTPUT@'],
    build_by_default : true, install : standalone, install_dir : wasm_install_dir)
  wasm_wrapper = configure_file(input : 'wasm/engine.mjs', output : 'engine.mjs',
    copy : true, install : standalone, install_dir : wasm_install_dir)
  node = find_program('node', native : true, required : false)
  if node.found()
    test('wasm-keygen-corpus', node,
      args : [files('wasm/test.mjs'), wasm_module, wasm_wrapper, keygen_fixture, common_dictionary],
      depends : [wasm_module, keygen_fixture], suite : 'wasm', timeout : 120)
  else
    message('Node.js unavailable; the WASM corpus test is disabled.')
  endif
endif
