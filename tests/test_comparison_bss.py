"""BSS comparison and narrowly scoped ProDG guard ownership checks."""
import copy
import json
import struct
import sys
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace

ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
from project_build import small_bss_guard,validate_units,verify_unit
from comparisons import inspect_comparison,write_target,write_diff_object
from formats import Elf32

class SmallBssGuard(unittest.TestCase):
    def setUp(self):
        self.unit={'compiler_version':'3.8.1','standalone_small_bss_guard':True}
        self.section={'name':'.sbss','index':3,'type':8,'flags':3,'size':4,'alignment':4,'address':0x80451f34}
        self.symbol={'name':'_.tmp_0.19','section':3,'type':0,'binding':0,'size':0,'address':0x80451f34}
    def check(self,symbol=None,section=None,unit=None,extra=None):
        elf=SimpleNamespace(symbols=lambda:iter([self.symbol if symbol is None else symbol]+(extra or [])))
        return small_bss_guard(elf,self.section if section is None else section,self.unit if unit is None else unit)
    def test_dedicated_guard_extent_and_index(self):
        for size in [0,4]:
            self.assertEqual(self.check(symbol=dict(self.symbol,size=size)),[('_.tmp_0',0x80451f34,4,0)])
        self.assertEqual(self.symbol['size'],0) # The native symbol is never rewritten.
    def test_other_labels_shapes_and_profiles_are_rejected(self):
        mutations=[('symbol','name','ordinary_label'),('symbol','name','_.tmp_0'),('symbol','binding',1),
                   ('symbol','type',1),('symbol','size',1),('symbol','address',0x80451f38),
                   ('section','name','.bss'),('section','type',1),('section','flags',7),
                   ('section','size',8),('section','alignment',8),('section','address',0x80451f35),
                   ('unit','standalone_small_bss_guard',False),('unit','standalone_small_bss_guard','yes'),
                   ('unit','compiler_family','GC'),('unit','compiler_version','3.9.3')]
        for target,key,value in mutations:
            with self.subTest(target=target,key=key,value=value),self.assertRaisesRegex(ValueError,'guard'):
                self.check(**{target:dict(getattr(self,target),**{key:value})})
        with self.assertRaisesRegex(ValueError,'guard'):
            self.check(extra=[dict(self.symbol,name='another_label')])

    def test_guard_followed_by_globals_uses_every_byte(self):
        section=dict(self.section,size=12)
        first=dict(self.symbol,name='gFirst',binding=1,address=0x80451f38)
        second=dict(first,name='gSecond',address=0x80451f3c)
        for extra in ([first,second],[second,first]): # Symbol table order carries no meaning.
            self.assertEqual(self.check(section=section,extra=extra),
                             [('_.tmp_0',0x80451f34,4,0),('gFirst',0x80451f38,4,1),('gSecond',0x80451f3c,4,1)])
        for change in (dict(binding=0),dict(type=1),dict(size=8),dict(address=0x80451f34),
                       dict(address=0x80451f36),dict(address=0x80451f3c),dict(address=0x80451f40)):
            with self.subTest(change=change),self.assertRaisesRegex(ValueError,'guard'):
                self.check(section=section,extra=[dict(first,**change),second])
        with self.assertRaisesRegex(ValueError,'guard'): # A guard may not come second.
            self.check(symbol=dict(self.symbol,address=0x80451f38),section=section,
                       extra=[dict(first,address=0x80451f34),second])
        with self.assertRaisesRegex(ValueError,'guard'):
            self.check(section=dict(section,size=10),extra=[first,second])

class NativeBssComparisons(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.work=ROOT/'build/reconstruction/units/realmc_tasks'
        if not (cls.work/'compiled.elf').exists():raise unittest.SkipTest('Run reconstruct.py first')
        from audit import load_target
        try:_,cls.original=load_target()
        except (FileNotFoundError,ValueError) as exc:raise unittest.SkipTest(str(exc))
        # tasks.cpp is exact, and Find holds its BSS and guard. Checking the file as a comparison still exercises the BSS and guard ownership rules.
        cls.unit=json.loads((ROOT/'config/GR8E69/realmc_tasks.json').read_text())
        cls.unit.update(comparison_functions=[f['name'] for f in cls.unit['functions']],context_units=[])
        cls.obj=Elf32((cls.work/'compiled.o').read_bytes());cls.data=(cls.work/'compiled.elf').read_bytes()
    def symbol_offset(self,data,name):
        elf=Elf32(data);table=next(s for s in elf.sections if s['type']==2)
        return table['offset']+16*next(i for i,s in enumerate(elf.symbols()) if s['name']==name)
    def test_comparison_bss_still_requires_full_original_ownership(self):
        rows=inspect_comparison(self.original,self.obj,Elf32(self.data),self.unit)
        self.assertEqual([r['status'] for r in rows],['exact_unlinked']*len(self.unit['functions']))
        for mutation in ['name','address','size','binding','type','object_size','no_opt_in','scope','guard_index']:
            with self.subTest(mutation=mutation):
                data=bytearray(self.data);unit=copy.deepcopy(self.unit);elf=Elf32(data)
                name=next(s['name'] for s in elf.symbols() if s['name'].startswith('_.tmp_'))
                offset=self.symbol_offset(data,name)
                if mutation in ('name','guard_index'):
                    table=next(s for s in elf.sections if s['type']==2);strings=elf.sections[table['link']]
                    pos=strings['offset']+struct.unpack_from('>I',data,offset)[0]
                    data[pos+(len('_.tmp_') if mutation=='guard_index' else 0)]=ord('1' if mutation=='guard_index' else 'x')
                elif mutation=='address':struct.pack_into('>I',data,offset+4,0x80451f40)
                elif mutation=='size':struct.pack_into('>I',data,offset+8,1)
                elif mutation=='binding':data[offset+12]=16
                elif mutation=='type':data[offset+12]=1
                elif mutation=='object_size':
                    name=next(s['name'] for s in elf.symbols() if s['name'].startswith('findFileInfo.'))
                    struct.pack_into('>I',data,self.symbol_offset(data,name)+8,24)
                elif mutation=='no_opt_in':unit.pop('standalone_small_bss_guard')
                elif mutation=='scope':unit['original_file']='gc_interface.cpp'
                with self.assertRaises(ValueError):inspect_comparison(self.original,self.obj,Elf32(data),unit)
        unit=copy.deepcopy(self.unit);unit.pop('original_file_index')
        with self.assertRaisesRegex(ValueError,'guard requires scoped'):validate_units(self.original,[unit])
    def test_diagnostic_wrappers_preserve_nobits_and_symbols(self):
        tools=ROOT/'build/tools'
        with tempfile.TemporaryDirectory() as name:
            work=Path(name);write_target(self.original,self.unit,work,tools)
            # The target holds only what the unit owns, so not the weak copy that tasks.cpp also emits.
            owned={k:v for k,v in self.unit.items() if k!='weak_copies'}
            verify_unit(self.original,Elf32((work/'target.elf').read_bytes()),owned)
            write_diff_object(Elf32(self.data),work,tools)
            wrapper=Elf32((work/'diff-base.o').read_bytes())
            self.assertEqual([(s['name'],s['type'],s['size']) for s in wrapper.sections if s['name'] in ('.bss','.sbss')],
                             [('.bss',8,28),('.sbss',8,4)])
            guard=next(s for s in wrapper.symbols() if s['name'].startswith('_.tmp_'))
            self.assertEqual((guard['type'],guard['binding'],guard['size']),(0,0,0))

if __name__=='__main__':unittest.main()
