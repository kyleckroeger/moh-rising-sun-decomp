"""Isolated PowerPC checks of scene cleanup, cheat reset and property dispatch."""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, addr, memory, native, trace

OBJ, TREE, PROPERTIES = 0x10100000, 0x10110000, 0x10120000


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class SceneCleanup(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _, ppc.original = ppc.load_target()
        except (FileNotFoundError, ValueError):
            raise unittest.SkipTest('Pinned executable unavailable')
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}

    def check(self, unit, case):
        path = native(unit)
        if not (path / 'compiled.elf').exists():
            self.skipTest('Build ' + unit + ' first')
        self.assertEqual(case(Run()), case(Run(path)))

    def test_destructors(self):
        def run(r):
            r.u.mem_write(OBJ, b'\xa5' * 0xc00)
            trace(r, '_._13CStaticObject', 2)
            trace(r, '_._13CAITankDoodad', 2)
            trace(r, '_._11CHierObject', 2)
            r.call('_._' + name, OBJ, flags)
            self.assertEqual(r.rd(OBJ), addr('_vt.' + name))
            self.assertEqual(r.rd(OBJ + 60), addr('_vt.' + name + '.11IGameObject'))
            if name == '11CTankObject':
                for offset in (2960, 2992):
                    self.assertEqual(r.rd(OBJ + offset), addr('_vt.7IVolume'))
                self.assertEqual(r.trace, [('_._13CAITankDoodad', OBJ + 2880, 2),
                                           ('_._11CHierObject', OBJ, 0)])
            else:
                self.assertEqual(r.trace, [('_._13CStaticObject', OBJ, 0)])
            return r.trace, memory(r, OBJ, 0xc00)

        for name, unit in (('17CAttachableObject', 'scene_attachobject'), ('11CTankObject', 'scene_TankDestructor')):
            for flags in (0, 3):
                with self.subTest(name=name, flags=flags):
                    self.check(unit, run)

    def test_reset_shipping_cheats(self):
        def run(r):
            r.u.mem_write(OBJ - 4, b'\xa5' * 64)
            r.call('Reset__15CShippingCheats', OBJ)
            data = memory(r, OBJ - 4, 64)
            self.assertEqual(data, b'\xa5' * 4 + bytes(56) + b'\xa5' * 4)
            return data

        self.check('Moh3', run)

    def test_load_property_and_pbsp(self):
        def run(r):
            for table, data in ((OBJ, PROPERTIES), (OBJ + 128, TREE)):
                r.wr(table + 8, table + 16)
                r.wr(table + 16, table + 32)
                r.wr(table + 32 + 8, data)

            def find():
                r.tracecall('find', r.rr(3), r.rr(4))
                return {7: OBJ, 6: OBJ + 128}[r.rr(3)]

            r.at('TLT_FindNextResourceByType__F13TLTResourceIDP24LevelFileContentsStruct_', find)
            trace(r, 'LoadPropBSPTree__FPcb', 2)
            trace(r, 'LoadPropertyBPD__FPcb', 2)
            r.call('LoadPropertyAndPBSPData__Fb', reset)
            self.assertEqual(r.trace, [('find', 7, 0), ('find', 6, 0),
                                       ('LoadPropBSPTree__FPcb', TREE, reset),
                                       ('LoadPropertyBPD__FPcb', PROPERTIES, reset)])
            return r.trace

        for reset in (0, 1):
            with self.subTest(reset=reset):
                self.check('script_bsutil', run)
