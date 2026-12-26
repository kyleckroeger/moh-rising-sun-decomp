"""Mutation checks for source inclusion, data ownership and progress accounting."""
import copy
import json
import struct
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
from audit import load_target
from formats import Elf32, verify_load_image, cstring
from project_build import (compile_unit, object_record, progress, target_section, validate_object,
                           validate_shared_rodata, validate_units, verify_unit, write_context)
from setup import setup
from setup_compiler import setup_compiler
from tool_runner import run


class SourceVerification(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.build = ROOT / 'build/reconstruction'
        if not (cls.build / 'report.json').exists():
            raise unittest.SkipTest('Run reconstruct.py first')
        cls.original_path, cls.original = load_target()
        cls.project = json.loads((ROOT / 'config/GR8E69/project.json').read_text())
        cls.units = [json.loads((ROOT / 'config/GR8E69' / n).read_text()) for n in cls.project['units']]
        cls.by_name = {u['id']: u for u in cls.units}

    def linked(self, name):
        return (self.build / 'units' / name / 'compiled.elf').read_bytes()

    def test_all_verified_sources_and_progress(self):
        for unit in self.units:
            verify_unit(self.original, Elf32(self.linked(unit['id'])), unit)
        result = progress(self.original, self.units, self.project)
        self.assertEqual(result['matching_code_bytes'], 2491976)
        self.assertEqual(result['unsized_assembly_bytes'], 13568)
        self.assertEqual(result['unsized_c_bytes'], 244)
        self.assertEqual(result['matching_functions'], 9849)
        self.assertEqual(result['executable_section_bytes'], 2492032)
        self.assertEqual(result['noncode_bytes'], 56)
        self.assertEqual(result['total_executable_code_bytes'], 2491976)
        self.assertEqual(result['percent'], 100)
        self.assertEqual(result['categories']['reconstructed_game'], 2119824)
        self.assertEqual(result['categories']['restored_library'], 372152)

    def test_private_ppp_entry_point_requires_its_function_symbol(self):
        damaged = bytearray(self.linked('PPP'))
        offset = self.symbol_offset(damaged, 'ControlIn')
        # Keep the generated code intact, but erase the local function's type.
        damaged[offset + 12] = 0
        with self.assertRaisesRegex(ValueError, 'Linked source functions differ'):
            verify_unit(self.original, Elf32(damaged), self.by_name['PPP'])

    def test_sn_bss_records_require_size_name_and_file_identity(self):
        unit = self.by_name['newlib_vfprintf']
        for mutation in ('size', 'name', 'file_record'):
            with self.subTest(mutation=mutation):
                data = bytearray(self.linked(unit['id']))
                changed = copy.deepcopy(unit)
                if mutation == 'file_record':
                    changed['original_file_index'] = self.by_name['newlib_vfiprintf']['original_file_index']
                else:
                    elf = Elf32(data)
                    symbol = next(s for s in elf.symbols() if s['name'].startswith('pch.') and s['size'])
                    offset = self.symbol_offset(data, symbol['name'])
                    if mutation == 'size':
                        struct.pack_into('>I', data, offset + 8, symbol['size'] - 4)
                    else:
                        table = next(s for s in elf.sections if s['type'] == 2)
                        strings = elf.sections[table['link']]
                        name_offset = struct.unpack_from('>I', data, offset)[0]
                        data[strings['offset'] + name_offset] = ord('q')
                with self.assertRaisesRegex(ValueError, 'BSS'):
                    verify_unit(self.original, Elf32(data), changed)

    def test_dynamic_static_guard_storage_is_still_owned(self):
        unit = self.by_name['frontend_MemoryCardPopup']
        for mutation in ('size', 'address', 'binding', 'guard_index'):
            with self.subTest(mutation=mutation):
                data = bytearray(self.linked(unit['id']))
                elf = Elf32(data)
                guard = next(s for s in elf.symbols() if s['name'].startswith('_.tmp_0.'))
                offset = self.symbol_offset(data, guard['name'])
                if mutation == 'size': struct.pack_into('>I', data, offset + 8, 8)
                elif mutation == 'address': struct.pack_into('>I', data, offset + 4, guard['address'] - 4)
                elif mutation == 'binding': data[offset + 12] |= 0x10
                else:
                    table = next(s for s in elf.sections if s['type'] == 2)
                    strings = elf.sections[table['link']]
                    name_offset = struct.unpack_from('>I', data, offset)[0]
                    data[strings['offset'] + name_offset + len('_.tmp_')] = ord('1')
                with self.assertRaisesRegex(ValueError, 'BSS object ownership differs'):
                    verify_unit(self.original, Elf32(data), unit)

    def test_readonly_subsection_cannot_be_remapped_to_code(self):
        unit = copy.deepcopy(self.by_name['lcode'])
        prefix = next(s for s in unit['sections'] if s['name'] == '.rodata.prefix')
        prefix['target_name'] = '.text'
        with self.assertRaisesRegex(ValueError, 'Unsupported source section mapping'):
            validate_units(self.original, [unit])

    def test_native_vtable_must_own_the_complete_original_object(self):
        for field, value in [('size', 180), ('address', '0x802ecb7c')]:
            with self.subTest(field=field):
                unit = copy.deepcopy(self.by_name['eagl_anim_delta_f1'])
                section = next(s for s in unit['sections'] if s['name'].startswith('.gnu.linkonce.d.'))
                section[field] = value
                with self.assertRaisesRegex(ValueError, 'Native vtable object ownership differs'):
                    validate_units(self.original, [unit])

    def test_native_vtable_linked_metadata_is_verified(self):
        unit = self.by_name['eagl_anim_delta_f1']
        for mutation in ('name', 'size', 'binding', 'address'):
            with self.subTest(mutation=mutation):
                data = bytearray(self.linked(unit['id']))
                offset = self.symbol_offset(data, '_vt.Q28EAGLAnim9FnDeltaF1')
                if mutation == 'name':
                    struct.pack_into('>I', data, offset, 0)
                elif mutation == 'size':
                    struct.pack_into('>I', data, offset + 8, 180)
                elif mutation == 'binding':
                    data[offset + 12] = 0x21  # Weak after linking, unlike the original.
                else:
                    struct.pack_into('>I', data, offset + 4, 0x802ecb7c)
                with self.assertRaisesRegex(ValueError, 'Native vtable object ownership differs'):
                    verify_unit(self.original, Elf32(data), unit)

    def symbol_offset(self, data, name):
        elf = Elf32(data)
        for section in elf.sections:
            if section['type'] != 2:
                continue
            strings = elf.contents(elf.sections[section['link']])
            for offset in range(section['offset'], section['offset'] + section['size'], 16):
                string_offset = struct.unpack_from('>I', data, offset)[0]
                if cstring(strings, string_offset) == name:
                    return offset
        self.fail(f'Symbol not found: {name}')

    def test_anonymous_tree_comparator_keeps_the_file_type_and_scope(self):
        unit = self.by_name['ai_SkeletonData']
        obj = (self.build / 'units' / unit['id'] / 'compiled.o').read_bytes()
        validate_object(Elf32(obj), unit)
        prefix = b'_GLOBAL_.N.source_Character_SkeletonData.cpp'
        offset = obj.index(prefix) + len(prefix)
        nonce = obj[offset:offset + 6]
        other = b'abcdef' if nonce != b'abcdef' else b'ghijkl'
        one = obj.index(prefix + nonce, obj.index(b'\0_M_erase__')) + len(prefix)  # In one function's name only.
        # The unit records the original compiler's process number, so another one is wrong even throughout.
        for damaged in (obj.replace(prefix + nonce, prefix + other),
                        obj[:one] + other + obj[one + 6:],
                        obj.replace(b'7Compare', b'7Changed'),
                        obj.replace(b'SkeletonData.cpp', b'SkeletonFile.cpp'),
                        obj.replace(prefix + nonce, prefix + b'!!!!!!')):
            with self.assertRaises(ValueError):
                validate_object(Elf32(damaged), unit)
        wrong_source = dict(unit, source_path="source/system/EAGLLoader.cpp")
        with self.assertRaises(ValueError):
            validate_units(self.original, [wrong_source])
        altered = self.linked(unit['id']).replace(b'7Compare', b'7Changed')
        with self.assertRaises(ValueError):
            verify_unit(self.original, Elf32(altered), unit)

    def test_native_destructor_needs_its_own_weak_code_and_class_table(self):
        units = [u for u in self.units if u.get('linkonce_destructor')]
        # The files they belong to keep absorbing these units, so none is named here.
        self.assertTrue(units)
        for unit in units:
            obj = (self.build / 'units' / unit['id'] / 'compiled.o').read_bytes()
            validate_object(Elf32(obj), unit)
            name = unit['functions'][0]['name']
            offset = self.symbol_offset(obj, name)
            for mutation in ('binding', 'offset', 'size', 'extra_body', 'class', 'option'):
                with self.subTest(unit=unit['id'], mutation=mutation):
                    damaged = bytearray(obj)
                    candidate = copy.deepcopy(unit)
                    if mutation == 'binding':
                        damaged[offset + 12] = 0x12  # STB_GLOBAL, STT_FUNC
                    elif mutation == 'offset':
                        struct.pack_into('>I', damaged, offset + 4, 4)
                    elif mutation == 'size':
                        struct.pack_into('>I', damaged, offset + 8, unit['functions'][0]['size'] - 4)
                    elif mutation == 'extra_body':
                        if unit['discarded_functions']:
                            other_name = unit['discarded_functions'][0]
                        elif len(unit['functions']) > 1:
                            other_name = unit['functions'][1]['name']
                        else:
                            # A lone destructor has no other body to move. Reuse the file
                            # symbol's slot to define a second function with its own name.
                            other_name = next(s['name'] for s in Elf32(obj).symbols() if s['type'] == 4)
                            other = self.symbol_offset(damaged, other_name)
                            damaged[other + 4:other + 16] = damaged[offset + 4:offset + 16]
                            with self.assertRaisesRegex(ValueError, 'Unexpected compiler function set'):
                                validate_object(Elf32(damaged), candidate)
                            continue
                        other = self.symbol_offset(damaged, other_name)
                        damaged[other + 14:other + 16] = damaged[offset + 14:offset + 16]
                    elif mutation == 'class':
                        table = next(s for s in candidate['sections'] if s['name'].startswith('.gnu.linkonce.d.'))
                        table['name'] += 'Other'
                    else:
                        del candidate['linkonce_destructor']
                    with self.assertRaises(ValueError):
                        validate_object(Elf32(damaged), candidate)

    def test_destructor_group_requires_original_native_section_order(self):
        # Every group of destructors is now part of a whole file, so compile one of the game's own here.
        kinds = 'CHierObject', 'CAnimObject'
        symbols = {s['name']: s for s in self.original.symbols() if s['section']}
        unit = {'id': 'destructor_group', 'compiler_version': '3.8.1', 'strip_unused': True,
                'compiler_flags': ['-O2', '-G0', '-ffast-math', '-fno-exceptions', '-fno-implicit-templates'],
                'include_dirs': ['include/game-containers', 'include/stlport-runtime', 'include/newlib-compiler',
                                 'include/newlib', 'include/stlport-containers'],
                'category': 'reconstructed_game', 'linkonce_destructor': True,
                'sections': [{'name': '.text', 'address': '0x80288488', 'size': 232}],
                'functions': [], 'discarded_functions': [], 'undefined_in_discarded_code': []}
        names = ['MarkForDestruction__8ISubjecti', 'Destroy__13IDestructible', '_._9IObserver']
        for kind in kinds:
            name = f't7WeakPtr2Z{len(kind)}{kind}i8'
            names.append(f'HandleEvent__{name}P8ISubject13ESubjectEvent')
            destructor, table = symbols['_._' + name], symbols['_vt.' + name]
            unit['functions'].append({'name': destructor['name'], 'address': hex(destructor['address']),
                                      'size': destructor['size'], 'binding': 1})
            unit['sections'].append({'name': '.gnu.linkonce.d._vt.' + name, 'address': hex(table['address']),
                                     'size': table['size'], 'target_name': '.data'})
        unit['externals'] = {name: hex(symbols[name]['address']) for name in names}
        compilers = {'ProDG/3.8.1': setup_compiler('3.8.1', 'ProDG')}
        with tempfile.TemporaryDirectory(dir=ROOT / 'build') as tmp:
            def build(order):
                work = Path(tmp) / order[0]
                work.mkdir()
                source = Path(tmp) / (order[0] + '.cpp')
                source.write_text('#include "TargetTypes.h"\n' + ''.join(
                    f'class {kind};\nextern template void WeakPtr<{kind}, 8>::HandleEvent(ISubject *, ESubjectEvent);\n'
                    f'inline template class WeakPtr<{kind}, 8>;\n' for kind in order))
                compile_unit(dict(unit, source=str(source)), self.original, setup(), compilers, work)
                return (work / 'compiled.o').read_bytes()

            obj = build(kinds[::-1])  # The original's order, which also links.
            validate_object(Elf32(obj), unit)
            with self.assertRaisesRegex(ValueError, 'destructor order'):
                build(kinds)
        first, second = unit['functions']
        first['address'], second['address'] = second['address'], first['address']
        with self.assertRaisesRegex(ValueError, 'destructor order'):
            validate_object(Elf32(obj), unit)

    def test_bss_object_size_change_rejected(self):
        damaged = bytearray(self.linked('OSThread'))
        offset = self.symbol_offset(damaged, 'RunQueue')
        size = struct.unpack_from('>I', damaged, offset + 8)[0]
        struct.pack_into('>I', damaged, offset + 8, size + 4)
        with self.assertRaisesRegex(ValueError, 'BSS object ownership differs'):
            verify_unit(self.original, Elf32(damaged), self.by_name['OSThread'])

    def test_small_data_anchor_value_change_rejected(self):
        for unit, symbol in [('GXBump', '__GXData'), ('newlib_vprintf', '_impure_ptr')]:
            with self.subTest(unit=unit):
                damaged = bytearray(self.linked(unit))
                offset = self.symbol_offset(damaged, symbol)
                value = struct.unpack_from('>I', damaged, offset + 4)[0]
                struct.pack_into('>I', damaged, offset + 4, value + 4)
                with self.assertRaisesRegex(ValueError, 'Resolved small-data anchor differs'):
                    verify_unit(self.original, Elf32(damaged), self.by_name[unit])

    def test_global_function_cannot_be_discarded_as_local(self):
        unit = copy.deepcopy(self.by_name['EXIBios'])
        damaged = bytearray((self.build / 'units/EXIBios/compiled.o').read_bytes())
        offset = self.symbol_offset(damaged, 'CompleteTransfer')
        damaged[offset + 12] = (1 << 4) | 2  # Change STB_LOCAL to STB_GLOBAL.
        with self.assertRaisesRegex(ValueError, 'Discarded function is not local'):
            validate_object(Elf32(damaged), unit)

    def test_compiled_instruction_change_rejected(self):
        damaged = bytearray(self.linked('MathFun'))
        text = next(s for s in Elf32(damaged).sections if s['name'] == '.text')
        damaged[text['offset']] ^= 1
        with self.assertRaisesRegex(ValueError, 'Compiled source bytes differ'):
            verify_unit(self.original, Elf32(damaged), self.by_name['MathFun'])

    def test_startup_separates_assembly_instructions_from_constants(self):
        unit = self.by_name['OSInitHardware']
        self.assertEqual(validate_units(self.original, [unit]),
                         [(0x80035668, 0x8003568c, 'OSInitHardware', '.init')])
        report = json.loads((self.build / 'report.json').read_text())
        blobs = report['source_blobs']
        self.assertCountEqual([(b['unit'], b['size']) for b in blobs if b['section'] == '.init'],
                              [('OSInitHardware', 36), ('sn_startup', 872)])
        startup = {u['id']: (u['functions'], u['code_bytes']) for u in report['units']
                   if u['id'] in ('OSInitHardware', 'sn_startup')}
        self.assertEqual(startup, {'OSInitHardware': (1, 36), 'sn_startup': (0, 860)})
        self.assertEqual(report['source_data_bytes'], sum(
            b['size'] for b in blobs if b['type'] != 8 and b['section'] not in ('.init', '.text')))
        damaged = copy.deepcopy(unit)
        damaged['sections'][0].update(address='0x80035300', size=908)
        with self.assertRaisesRegex(ValueError, 'gaps or overlaps'):
            validate_units(self.original, [damaged])
        for change in ({'name': '.text'}, {'target_name': '.text'}):
            damaged = copy.deepcopy(unit)
            damaged['sections'][0].update(change)
            with self.assertRaises(ValueError):
                validate_units(self.original, [damaged])
        damaged = copy.deepcopy(unit)
        damaged['sections'].append(dict(name='.text', address='0x8025b500', size=16))
        with self.assertRaisesRegex(ValueError, 'one source code section'):
            validate_units(self.original, [damaged])

    def test_startup_requires_native_code_and_exact_link_permissions(self):
        unit = self.by_name['OSInitHardware']
        work = self.build / 'units' / unit['id']
        anchor = Elf32((work / 'startup.o').read_bytes())
        self.assertFalse(any(s['size'] for s in anchor.sections if s['flags'] & 2))
        obj = Elf32((work / 'compiled.o').read_bytes())
        section, = (s for s in obj.sections if s['name'] == '.init')
        self.assertEqual(section['flags'], 6)
        section['flags'] = 7
        with self.assertRaisesRegex(ValueError, 'Unexpected compiler text'):
            validate_object(obj, unit)
        linked = Elf32(self.linked(unit['id']))
        section, = (s for s in linked.sections if s['name'] == '.init')
        self.assertEqual(section['flags'], 7)
        section['flags'] = 6
        with self.assertRaisesRegex(ValueError, 'section flags or type differ'):
            verify_unit(self.original, linked, unit)
        damaged = bytearray(self.linked(unit['id']))
        damaged[section['offset']] ^= 1
        with self.assertRaisesRegex(ValueError, 'Compiled source bytes differ'):
            verify_unit(self.original, Elf32(damaged), unit)

    def test_compiled_constant_change_rejected(self):
        damaged = bytearray(self.linked('lvm'))
        data = next(s for s in Elf32(damaged).sections if s['name'] == '.rodata')
        damaged[data['offset']] ^= 1
        with self.assertRaisesRegex(ValueError, 'Compiled source bytes differ: lvm .rodata'):
            verify_unit(self.original, Elf32(damaged), self.by_name['lvm'])

    def test_shared_pool_is_verified_for_every_emitter_and_linked_once(self):
        report = json.loads((self.build / 'report.json').read_text())
        for address, owner, size in [(0x802A54E0, 'script_bsbifunc', 3016),
                                     (0x802A6E40, 'scene_objcreate', 1864),
                                     (0x802BDAC0, 'eagl_singledraw', 348)]:
            copies = [(b['unit'], b['size']) for b in report['source_blobs']
                      if b['address'] == address]
            self.assertEqual(copies, [(owner, size)])
        for unit in self.units:
            for pool in unit['sections']:
                if 'shared_from' not in pool:
                    continue
                with self.subTest(unit=unit['id']):
                    damaged = bytearray(self.linked(unit['id']))
                    data = next(s for s in Elf32(damaged).sections if s['name'] == pool['name'])
                    damaged[data['offset']] ^= 1
                    with self.assertRaisesRegex(ValueError, 'Compiled source bytes differ'):
                        verify_unit(self.original, Elf32(damaged), unit)

    def test_duplicate_pool_requires_explicit_sharing(self):
        # Every file is whole now, so split one here: two units with its code between them and one pool.
        whole = next(u for u in self.units if u.get('original_file') and len(u['functions']) > 1
                     and [s['name'] for s in u['sections']] == ['.text', '.rodata']
                     and u.get('compiler_family', 'ProDG') == 'ProDG' and not u.get('local_externals'))
        text, pool = whole['sections']
        functions = sorted(whole['functions'], key=lambda f: int(f['address'], 16))
        last = functions[-1]
        owner, unit = copy.deepcopy(whole), copy.deepcopy(whole)
        owner['functions'], unit['functions'] = functions[:-1], [last]
        start = int(text['address'], 16)
        owner['sections'][0]['size'] = int(last['address'], 16) - start
        unit['sections'][0].update(address=last['address'], size=start + text['size'] - int(last['address'], 16))
        unit['id'] = 'fragment'
        unit['externals'], owner['externals'] = {}, {}
        unit['sections'][1]['shared_from'] = owner['id']
        validate_units(self.original, [owner, unit])
        unit['sections'].append(unit['sections'][1])
        with self.assertRaisesRegex(ValueError, 'Duplicate source section'):
            validate_units(self.original, [owner, unit])
        unit['sections'].pop()
        del unit['sections'][1]['shared_from']
        with self.assertRaisesRegex(ValueError, 'Source ranges overlap'):
            validate_units(self.original, [owner, unit])

    def test_extra_allocated_output_rejected(self):
        damaged = bytearray(self.linked('MathFun'))
        section = next(s for s in Elf32(damaged).sections if s['name'] == '.strtab')
        shoff = struct.unpack_from('>I', damaged, 32)[0]
        struct.pack_into('>I', damaged, shoff + section['index'] * 40 + 8, 2)
        with self.assertRaisesRegex(ValueError, 'Linked source sections differ'):
            verify_unit(self.original, Elf32(damaged), self.by_name['MathFun'])

    def test_wrong_external_rejected(self):
        units = copy.deepcopy(self.units)
        units[0]['externals']['rand'] = units[0]['sections'][0]['address']
        with self.assertRaisesRegex(ValueError, 'External is not an original definition'):
            validate_units(self.original, units)

    def test_private_context_dependency_scope_rejected(self):
        # Files keep absorbing the units they belong to, so none is named here. Without the file's
        # symbol index, only the scope of the private name can reject the damage.
        plain = {'id', 'source', 'category', 'compiler_version', 'compiler_flags', 'include_dirs', 'strip_unused',
                 'sections', 'functions', 'externals', 'discarded_functions', 'undefined_in_discarded_code',
                 'original_file', 'local_externals', 'original_file_index'}
        units = [{k: v for k, v in u.items() if k != 'original_file_index'} for u in self.units
                 if u.get('local_externals') and u.get('original_file') and set(u) <= plain
                 and not any('shared_from' in s for s in u['sections'])][:12]
        self.assertTrue(units)
        for unit in units:
            validate_units(self.original, [unit])
            private = unit['local_externals'][0]
            for change, reason in (('file', 'External is not an original definition'),
                                   ('binding', 'External is not an original definition'),
                                   ('address', 'External is not an original definition'),
                                   ('missing_scope', 'Private external dependency scope is missing')):
                with self.subTest(unit=unit['id'], change=change):
                    damaged = copy.deepcopy(unit)
                    if change == 'file':
                        damaged['original_file'] = 'OSError.c'
                    elif change == 'binding':
                        damaged['local_externals'] = []
                    elif change == 'address':
                        value = int(damaged['externals'][private], 16)
                        damaged['externals'][private] = hex(value + 4)
                    else:
                        del damaged['original_file']
                    with self.assertRaisesRegex(ValueError, reason):
                        validate_units(self.original, [damaged])

    def test_partial_function_range_rejected(self):
        units = copy.deepcopy(self.units)
        units[0]['sections'][0]['size'] -= 4
        with self.assertRaisesRegex(ValueError, 'excludes part of a function'):
            validate_units(self.original, units)

    def test_duplicate_source_credit_rejected(self):
        units = copy.deepcopy(self.units)
        duplicate = copy.deepcopy(units[0])
        duplicate['id'] = 'duplicate'
        units.append(duplicate)
        with self.assertRaisesRegex(ValueError, 'Source ranges overlap'):
            progress(self.original, units, self.project)

    def test_smaller_denominator_rejected(self):
        project = copy.deepcopy(self.project)
        project['progress']['executable_section_bytes'] -= project['progress']['executable_sections'].pop('.init')
        with self.assertRaisesRegex(ValueError, 'denominator differs'):
            progress(self.original, self.units, project)

    def test_absent_dependency_cannot_enter_retained_code(self):
        damaged = bytearray((self.build / 'units/ldebug/compiled.o').read_bytes())
        obj = Elf32(damaged)
        symbols = list(obj.symbols())
        changed = False
        for section in obj.sections:
            if section['type'] != 4:
                continue
            for offset in range(0, section['size'], 12):
                location = section['offset'] + offset
                _, info, _ = struct.unpack_from('>IIi', damaged, location)
                if symbols[info >> 8]['name'] == 'luaA_pushobject':
                    retained = next(s for s in symbols if s['name'] == 'lua_getinfo' and s['type'] == 2)
                    struct.pack_into('>I', damaged, location, retained['address'])
                    changed = True
        self.assertTrue(changed)
        with self.assertRaisesRegex(ValueError, 'Retained code or data references an absent'):
            validate_object(Elf32(damaged), self.by_name['ldebug'])

    def test_executable_sections_have_no_original_fragments(self):
        report = json.loads((self.build / 'report.json').read_text())
        layout = report['executable_layout']
        self.assertEqual(layout['original'], [])
        self.assertEqual(layout['alignment'], [
            dict(section='.text', address=0x801ad06c, size=4),
            dict(section='.text', address=0x801af0d8, size=8),
        ])
        source = sum(b['size'] for b in report['source_blobs'] if b['section'] in ('.text', '.init'))
        self.assertEqual(source, report['progress']['matching_code_bytes'] + 12 + 2 * 16)
        self.assertEqual(source + sum(r['size'] for r in layout['alignment']), 2492032)

    def test_relink_without_original_executable_contents(self):
        from code_map import bounds, sn_layout_groups

        blobs = json.loads((self.build / 'report.json').read_text())['source_blobs']
        sections = {s['name']: s for s in self.original.sections if s['flags'] & 6 == 6}
        ranges = sorted(bounds(r) for group in sn_layout_groups(set(self.by_name)).values() for r in group)
        self.assertEqual([(a, b - a) for a, b in ranges], [
            (0x80035528, 12), (0x801ad06c, 4), (0x801ae438, 16), (0x801ae4e8, 16), (0x801af0d8, 8)])
        with tempfile.TemporaryDirectory() as temporary:
            directory = Path(temporary)
            data = bytearray(self.original_path.read_bytes())
            for start, end in ranges:
                [section] = [s for s in sections.values() if s['address'] <= start < end <= s['address'] + s['size']]
                offset = section['offset'] + start - section['address']
                self.assertEqual(data[offset:offset + end - start], bytes(end - start))
            # Remove every instruction and all five non-code intervals from the
            # temporary input for original fragments. Keep other sections intact.
            self.assertEqual(set(sections), {'.init', '.text'})
            for section in sections.values():
                begin, size = section['offset'], section['size']
                data[begin:begin + size] = b'\xa5' * size
            damaged = directory / 'damaged.elf'
            damaged.write_bytes(data)
            with self.assertRaisesRegex(ValueError, 'SN alignment bytes differ'):
                write_context(damaged, Elf32(data), blobs, directory)
            # Check the pinned image but give .incbin the damaged copy.
            write_context(damaged, self.original, blobs, directory)
            tools = ROOT / 'build/tools'
            run([tools / 'powerpc-eabi-as', 'context.s', '-o', 'context.o'], directory, directory / 'as.log')
            run([tools / 'powerpc-eabi-ld', '-T', 'context.ld', '-o', 'test.elf', 'context.o'],
                directory, directory / 'ld.log')
            linked = Elf32((directory / 'test.elf').read_bytes())
            for name, section in sections.items():
                rebuilt = next(s for s in linked.sections if s['name'] == name)
                self.assertEqual(linked.contents(rebuilt), self.original.contents(section))

    def test_sn_alignment_requires_the_adjacent_source_units(self):
        blobs = json.loads((self.build / 'report.json').read_text())['source_blobs']
        with tempfile.TemporaryDirectory() as temporary:
            for unit in ('startup_MallocInit', 'sn_context'):
                with self.subTest(unit=unit):
                    remaining = [b for b in blobs if b['unit'] != unit]
                    with self.assertRaisesRegex(ValueError, 'SN alignment boundaries differ'):
                        write_context(self.original_path, self.original, remaining, Path(temporary))

    def test_context_really_includes_generated_code_and_data(self):
        # A bad source result must not be hidden by retaining original bytes.
        blobs = json.loads((self.build / 'report.json').read_text())['source_blobs']
        for unit, section in [('lvm', '.text'), ('lvm', '.rodata'),
                              ('lcode', '.rodata'), ('lcode', '.rodata.prefix')]:
            with self.subTest(unit=unit, section=section), tempfile.TemporaryDirectory() as temporary:
                directory = Path(temporary)
                sources = copy.deepcopy(blobs)
                blob = next(b for b in sources if b['unit'] == unit
                            and b.get('source_section', b['section']) == section)
                damaged = bytearray(Path(blob['path']).read_bytes())
                damaged[0] ^= 1
                target = directory / 'damaged.bin'
                target.write_bytes(damaged)
                blob['path'] = str(target)
                write_context(self.original_path, self.original, sources, directory)
                tools = ROOT / 'build/tools'
                commands = [
                    [tools / 'powerpc-eabi-as', 'context.s', '-o', 'context.o'],
                    [tools / 'powerpc-eabi-ld', '-T', 'context.ld', '-o', 'damaged.elf', 'context.o'],
                    [tools / 'dtk', 'elf2dol', 'damaged.elf', 'damaged.dol'],
                ]
                for i, command in enumerate(commands):
                    run(command, directory, directory / f'{i}.log')
                with self.assertRaisesRegex(ValueError, 'Loaded bytes changed'):
                    verify_load_image(self.original, (directory / 'damaged.dol').read_bytes())


class SharedPoolPolicy(unittest.TestCase):
    def setUp(self):
        # Two former fragments of Moh3SoundEvent.cpp, before it became one unit.
        def fragment(name, address, **shared):
            return dict(id=name, category='reconstructed_game', compiler_version='3.8.1',
                        compiler_flags=['-O2', '-G0', '-fno-exceptions', '-fno-implicit-templates'],
                        include_dirs=['include/game'], original_file='Moh3SoundEvent.cpp', original_file_index=1427,
                        sections=[dict(name='.text', address=address, size=768),
                                  dict(name='.rodata', address='0x802aa878', size=28, **shared)])

        self.owner = fragment('moh_init_script', '0x801602e8')
        self.unit = fragment('moh_init_dialog', '0x801617c4', shared_from='moh_init_script')
        self.pool = next(s for s in self.unit['sections'] if s['name'] == '.rodata')
        self.units = {u['id']: u for u in (self.owner, self.unit)}

    def test_only_a_complete_readonly_pool_may_be_shared(self):
        validate_shared_rodata(self.unit, self.pool, self.units)
        for change in ({'size': 4}, {'address': '0x802aa87c'}, {'name': '.text'},
                       {'name': '.bss'}, {'name': '.data'}, {'target': '.text'},
                       {'shared_from': self.unit['id']}, {'shared_from': 'missing'},
                       {'shared_from': None}):
            with self.subTest(change=change), self.assertRaises(ValueError):
                validate_shared_rodata(self.unit, dict(self.pool, **change), self.units)

    def test_requires_same_source_record_and_compile_profile(self):
        for change in ({'original_file_index': 1428}, {'original_file_index': None},
                       {'original_file': 'other.cpp'}, {'compiler_family': 'MWCC'},
                       {'compiler_version': '3.7'}, {'compiler_flags': []},
                       {'include_dirs': []}, {'category': 'restored_library'}):
            with self.subTest(change=change), self.assertRaises(ValueError):
                validate_shared_rodata(dict(self.unit, **change), self.pool, self.units)

    def test_named_copy_still_needs_the_complete_original_pool(self):
        pool = dict(self.pool, name='.rodata.allocator', target_name='.rodata')
        validate_shared_rodata(self.unit, pool, self.units)
        for change in ({'size': 26}, {'address': '0x802aa87c'}, {'target_name': '.data'},
                       {'name': '.text'}, {'name': '.rodata'}):
            with self.subTest(change=change), self.assertRaises(ValueError):
                validate_shared_rodata(self.unit, dict(pool, **change), self.units)

    def test_named_owner_requires_the_same_independent_section(self):
        # Two former fragments of bsbifunc.cpp, before it became one unit.
        def pools(**shared):
            return [dict(name='.rodata.' + name, address=address, size=8, target_name='.rodata', **shared)
                    for name, address in (('left_hand', '0x802a5d18'), ('right_hand', '0x802a55fc'))]

        scope = dict(category='reconstructed_game', compiler_version='3.8.1', original_file='bsbifunc.cpp',
                     original_file_index=1146, include_dirs=['include/game'], compiler_flags=['-O2', '-G0'])
        units = {'script_soldier_attach': dict(scope, id='script_soldier_attach', sections=pools()),
                 'script_mmg_props': dict(scope, id='script_mmg_props',
                                          sections=pools(shared_from='script_soldier_attach'))}
        unit = units['script_mmg_props']
        pool = next(s for s in unit['sections'] if s['name'] == '.rodata.left_hand')
        owner = units[pool['shared_from']]
        validate_shared_rodata(unit, pool, units)
        for change in ({'size': 4}, {'address': '0x802a55fc'}, {'target_name': '.data'},
                       {'name': '.rodata.right_hand'}, {'name': '.rodata.other'}):
            with self.subTest(change=change), self.assertRaises(ValueError):
                validate_shared_rodata(unit, dict(pool, **change), units)
        original = next(s for s in owner['sections'] if s['name'] == pool['name'])
        original['shared_from'] = unit['id']
        with self.assertRaises(ValueError):
            validate_shared_rodata(unit, pool, units)
        del original['shared_from']
        owner['sections'].append(original)
        with self.assertRaises(ValueError):
            validate_shared_rodata(unit, pool, units)

    def test_owner_may_not_share_or_duplicate_the_pool(self):
        owner_pool = next(s for s in self.owner['sections'] if s['name'] == '.rodata')
        owner_pool['shared_from'] = self.unit['id']
        with self.assertRaises(ValueError):
            validate_shared_rodata(self.unit, self.pool, self.units)
        del owner_pool['shared_from']
        self.owner['sections'].append(owner_pool)
        with self.assertRaises(ValueError):
            validate_shared_rodata(self.unit, self.pool, self.units)


class SectionMappingPolicy(unittest.TestCase):
    def test_only_named_native_vtables_can_map_to_data(self):
        section = dict(name='.gnu.linkonce.d._vt.Q28EAGLAnim9FnDeltaF1', target_name='.data')
        self.assertEqual(target_section(section), '.data')
        for changes in [dict(target_name='.text'), dict(target_name='.bss'), dict(type=8),
                        dict(name='.gnu.linkonce.d.arbitrary'),
                        dict(name='.gnu.linkonce.t._vt.Q28EAGLAnim9FnDeltaF1')]:
            with self.subTest(changes=changes), self.assertRaisesRegex(ValueError, 'Unsupported source section mapping'):
                target_section(dict(section, **changes))




class CompilerStaticNames(unittest.TestCase):
    def test_guard_suffix_normalization_preserves_ownership(self):
        original = dict(name='_.tmp_0.3409', address=0x803f503c, size=4, binding=0)
        native = dict(original, name='_.tmp_0.241')
        self.assertEqual(object_record(original), object_record(native))
        for changes in [dict(name='_.tmp_1.241'), dict(name='_.other_0.241'),
                        dict(address=0x803f5038), dict(size=8), dict(binding=1)]:
            with self.subTest(changes=changes):
                self.assertNotEqual(object_record(original), object_record(dict(native, **changes)))
        # The suffix exception applies only to private objects.
        self.assertNotEqual(object_record(dict(original, binding=1)), object_record(dict(native, binding=1)))


if __name__ == '__main__':
    unittest.main()
