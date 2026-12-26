"""Verify complete native mesh lighting and run the directional-light calls in isolation.

The PowerPC fixture stubs GPU and state calls and uses an identity transform.
"""
import json
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, memory, native
from project_build import validate_object, verify_unit

MATERIALS = ('color', 'texture1', 'texture2', 'texture1lightmap',
             'texture2lightmap', 'texture1envmap', 'texture2envmap', 'falloff_texture1envmap')
DATA, STATE, PARAMS, LIGHTS = [0x10100000 + i * 0x10000 for i in range(4)]


def lit_function(unit):
    """The block that uploads the lights, one of the functions of the material's file."""
    function, = [f for f in unit['functions'] if f['name'].startswith('CompBlock004')]
    return function


def exercise(r, unit, mask):
    r.wr(DATA, PARAMS)
    for i in range(20):
        r.wr(PARAMS + 8 * i + 4, PARAMS + 0x1000 + 0x100 * i)
    r.wr(PARAMS + 8 * 3 + 4, LIGHTS)
    for i in range(3):
        r.wf(LIGHTS + 16 * i, i + 1, -2, 0.5, 0)
        # Use one different RGB component for each slot to exercise short-circuiting.
        rgb = [float(i == j and mask & (1 << i) != 0) for j in range(3)]
        r.wf(LIGHTS + 48 + 16 * i, *rgb)
    r.wf(LIGHTS + 96, 0.5, 1, 0)

    def transform():
        point = r.rf(r.rr(4), 4)
        r.tracecall('point', *point)
        r.wf(r.rr(5), *point)

    for name, address in unit['externals'].items():
        r.hooks[int(address, 16)] = lambda: 0
        if name.startswith('TransformPoint__'):
            r.at(name, transform)
        elif name.startswith('GetFogEnable__'):
            r.at(name, lambda: r.wr(r.rr(4), 0))
    r.at('GXSetChanAmbColor', lambda: r.tracecall('ambient', memory(r, r.rr(4), 4)))
    r.at('GXInitLightColor', lambda: r.tracecall('color', memory(r, r.rr(4), 4)))
    r.at('GXInitLightPos', lambda: r.tracecall('position', r.fr(1), r.fr(2), r.fr(3)))
    r.at('GXLoadLightObjImm', lambda: r.tracecall('load', r.rr(4)))
    r.at('GXSetChanCtrl', lambda: r.tracecall('mask', r.rr(7)))
    r.at('GXCallDisplayList', lambda: r.tracecall('display'))
    r.call(lit_function(unit)['name'], DATA, STATE)
    return r.trace


class MeshLighting(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.names = ['eagl_moh3_msh_' + material for material in MATERIALS]
        if not all((native(name) / 'compiled.elf').exists() for name in cls.names):
            raise unittest.SkipTest('Build the mesh-lighting sources first')
        _, ppc.original = ppc.load_target()
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}
        cls.units = [json.loads((ppc.ROOT / 'config/GR8E69' / (name + '.json')).read_text())
                     for name in cls.names]

    def test_complete_outputs_and_target_extent(self):
        self.assertEqual(len(self.units), 8)
        self.assertEqual(sum(lit_function(u)['size'] for u in self.units), 27264)
        for unit in self.units:
            with self.subTest(unit=unit['id']):
                work = native(unit['id'])
                self.assertEqual(lit_function(unit)['binding'], 0)
                validate_object(ppc.Elf32((work / 'compiled.o').read_bytes()), unit)
                linked = ppc.Elf32((work / 'compiled.elf').read_bytes())
                blobs = verify_unit(ppc.original, linked, unit)
                self.assertEqual([(b['section'], b['size']) for b in blobs if b['section'] in ('.text', '.rodata', '.data')],
                                 [(s['name'], s['size']) for s in unit['sections'] if s['name'] in ('.text', '.rodata', '.data')])

    @unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
    def test_all_light_masks(self):
        for unit in self.units:
            for mask in range(8):
                with self.subTest(unit=unit['id'], mask=mask):
                    expected = [('ambient', bytes([127, 255, 0, 255]))]
                    for i in range(3):
                        if mask & (1 << i):
                            color = bytes([255 * (j == i) for j in range(3)] + [255])
                            expected.extend([('color', color), ('point', i + 1, -2, 0.5, 0),
                                             ('position', (i + 1) * 1048576, -2097152, 524288),
                                             ('load', 1 << i)])
                    expected.extend([('mask', mask), ('mask', 0), ('display',)])
                    self.assertEqual(exercise(Run(), unit, mask), expected)
                    self.assertEqual(exercise(Run(native(unit['id'])), unit, mask), expected)


if __name__ == '__main__':
    unittest.main()
