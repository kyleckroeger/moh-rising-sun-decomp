"""Isolated CPT light setup. Stub the GPU, external transforms and GQR2 conversion.

Use the original and native images with one display-list submission. The
conversion fixture models finite inputs with unsigned bytes and zero scale.
"""
import unittest

import test_explosion_grenade as ppc
from test_sound_controls import Run, memory, native
from comparisons import function_bytes, inspect_comparison, load_comparisons

SLOTS = dict(color=8, texture1=12, texture1_env=13, texture1_lightmap=14,
             texture2=14, texture2_env=14, texture2_lightmap=16, falloff_texture1_env=12)
DATA, STATE, PARAMS, LIGHTS, INDICES = [0x10100000 + i * 0x10000 for i in range(5)]


def calls(body, start):
    targets = []
    for offset in range(0, len(body), 4):
        w = int.from_bytes(body[offset:offset + 4], 'big')
        if w & 0xfc000003 == 0x48000001:
            disp = (w & 0x03fffffc) - (0x4000000 if w & 0x2000000 else 0)
            targets.append(start + offset + disp)
    return targets


class LightingRun(Run):
    def hook(self, u, pc, size, data):
        # Unicorn lacks the Gekko single-element psq_st. Decode the source FPR
        # and effective destination independently for both implementations.
        word = self.rd(pc)
        if word & 0xfc00f000 == 0xf000a000:
            disp = (word & 0xfff) - (0x1000 if word & 0x800 else 0)
            base = (word >> 16) & 31
            dst = (self.rr(base) if base else 0) + disp
            value = self.fr((word >> 21) & 31)
            u.mem_write(dst, bytes([max(0, min(255, int(value)))]))
            u.reg_write(ppc.R.UC_PPC_REG_PC, pc + 4)
            return
        super().hook(u, pc, size, data)

    def setup(self, unit, slot, indices):
        self.wr(DATA, PARAMS)
        for i in range(20):
            self.wr(PARAMS + 8 * i + 4, PARAMS + 0x1000 + 0x100 * i)
        self.wr(PARAMS + 8 * 3 + 4, LIGHTS)
        self.wr(PARAMS + 8 * slot + 4, INDICES)
        self.wr(INDICES, *indices)
        for i in range(4):
            self.wf(LIGHTS + 32 * i, 10.75 + i, 200 - i, 255, 32 + i, 1 + i, -2, 3, 0)

        def transform():
            point = self.rf(self.rr(4), 4)
            self.tracecall('point', *point)
            self.wf(self.rr(5), *point)

        for symbol, address in unit['externals'].items():
            self.hooks[int(address, 16)] = lambda: 0
            if symbol.startswith('TransformPoint__'):
                self.at(symbol, transform)
            elif symbol.startswith('GetFogEnable__'):
                self.at(symbol, lambda: self.wr(self.rr(4), 0))
        self.at('GXInitLightColor', lambda: self.tracecall('rgb', memory(self, self.rr(4), 4)))
        for name in ('GXInitLightPos', 'GXInitLightDir'):
            self.at(name, lambda n=name: self.tracecall(n, self.fr(1), self.fr(2), self.fr(3)))
        self.at('GXInitLightSpot', lambda: self.tracecall('spot', self.fr(1), self.rr(4)))
        self.at('GXInitLightDistAttn', lambda: self.tracecall('attenuation', self.fr(1), self.fr(2), self.rr(4)))
        self.at('GXLoadLightObjImm', lambda: self.tracecall('light', self.rr(4)))
        self.at('GXSetChanCtrl', lambda: self.tracecall('channel', *(self.rr(i) for i in range(3, 10))))
        self.at('GXCallDisplayList', lambda: self.tracecall('display'))
        self.call(unit['functions'][0]['name'], DATA, STATE)
        return self.trace


@unittest.skipUnless(ppc.Uc, 'Install Unicorn to run PowerPC checks')
class PointLighting(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not all((native('eagl_cpt_' + key + '_lit')/'compiled.elf').exists() for key in SLOTS):
            raise unittest.SkipTest('Run comparisons.py first')
        _, ppc.original = ppc.load_target()
        ppc.symbols = {s['name']: s for s in ppc.original.symbols() if s['section']}
        cls.units = {u['id']: u for u in load_comparisons(ppc.ROOT)}

    def test_point_lighting(self):
        for key, slot in SLOTS.items():
            path = native('eagl_cpt_' + key + '_lit')
            unit = self.units[path.name]
            f = unit['functions'][0]
            linked = ppc.Elf32((path/'compiled.elf').read_bytes())
            records = inspect_comparison(ppc.original, ppc.Elf32((path/'compiled.o').read_bytes()), linked, unit)
            start = int(f['address'], 16)
            self.assertEqual(calls(function_bytes(ppc.original, f), start),
                             calls(function_bytes(linked, dict(f, size=records[0]['compiled_size'])), start))
            for indices in [(-1, 3), (2, -1, 1), (3, 0, 3, -1), (1, 3, 2, 0, 1)]:
                with self.subTest(material=key, indices=indices):
                    original = LightingRun().setup(unit, slot, indices)
                    candidate = LightingRun(path).setup(unit, slot, indices)
                    self.assertEqual(candidate, original)
                    active = indices[:indices.index(-1)] if -1 in indices else indices[:4]
                    self.assertEqual([t[1] for t in candidate if t[0] == 'rgb'],
                                     [bytes([10 + i, 200 - i, 255, 255]) for i in active])
                    self.assertEqual([t[1:] for t in candidate if t[0] == 'point'],
                                     [(1 + i, -2, 3, 1) for i in active])
                    self.assertEqual([t[1:] for t in candidate if t[0] == 'attenuation'],
                                     [((32 + i) * 0.5, 0.25, 3) for i in active])
                    self.assertEqual([t[1] for t in candidate if t[0] == 'light'],
                                     [1 << i for i in range(len(active))])
                    self.assertEqual([t[5] for t in candidate if t[0] == 'channel'],
                                     [(1 << len(active)) - 1] * 2)
                    self.assertEqual(candidate[-1], ('display',))
