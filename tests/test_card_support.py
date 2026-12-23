"""Original/native PPC checks for Realmc driver and localization support.

External allocation, card hardware and UI services are stubbed. These checks do
not constitute gameplay or physical-card validation.
"""
import itertools
import struct
import unittest
from pathlib import Path
import test_explosion_grenade as ppc
from test_shortlist_partials import Run as PartialRun
from test_frontend_screens import addr, memory, signed
from test_feng_animation_lists import copy_stubs

ROOT=Path(__file__).resolve().parents[1]
OBJ,DATA,VT,FILE,INFO,OUT,CFG=[0x10100000+n*0x10000 for n in range(7)]

class Run(PartialRun):
    def hook(self, u, address, size, data):
        # OpenFile's longer native epilogue overlaps the original WriteHeaderData
        # entry. A local non-link branch to that epilogue is not a helper call.
        if address in self.hooks and self.previous_pc is not None:
            previous = self.rd(self.previous_pc)
            if (previous >> 26 in (16, 18) and not previous & 1
                    and any(lo <= self.previous_pc < hi and lo <= address < hi
                            for lo, hi in self.candidate_ranges)):
                self.previous_pc = address
                return
        super().hook(u, address, size, data)

def native(unit):
    return ppc.built_unit(unit)

def prepare(r):
    r.rw(13,addr('_SDA_BASE_'));r.rw(2,addr('_SDA2_BASE_'));copy_stubs(r);r.string_stubs()

def wide(r,p,text):
    r.u.mem_write(p,struct.pack('>'+str(len(text)+1)+'H',*[ord(c) for c in text],0))

def locale_string(r,case):
    signature,arguments,template,index=case;prepare(r)
    ring=addr('_6Realmc.gTrcMsgBuffer');idx=addr('_6Realmc.gTrcMsgBufferIndex')
    r.u.mem_write(ring,b'\x55'*20480);r.wr(idx,index);r.wr(OBJ,DATA+4096,0x12345678)
    if signature is not None:r.cstring(DATA,signature)
    wide(r,DATA+256,'Hello');wide(r,DATA+512,'\u03a9\u65e5');wide(r,DATA+768,'')
    values=[DATA+{'s':256,'u':512,'e':768}[x] if isinstance(x,str) else x for x in arguments]
    if template is not None:wide(r,DATA+1024,template)
    def lookup():
        r.tracecall('lookup',r.rr(3),r.rr(4));return DATA+1024 if template is not None else 0
    r.at('LOCALE_getstr',lookup)
    def atoi():
        s=r.text(r.rr(3));prefix=''
        for c in s:
            if c not in '0123456789':break
            prefix+=c
        return int(prefix or '0')
    r.at('atoi',atoi)
    # This legacy varargs ABI uses r6-r10, then the caller's stack at +8.
    r.wr(0x10ff0008,*values[5:])
    result=r.call('GetString__Q26Realmc6LocaleiPce',OBJ,31,DATA if signature is not None else 0,*values[:5])
    return result,r.rd(idx),memory(r,ring,20480),memory(r,OBJ,8),r.trace

def options(r,case):
    mask,task,count,mutate=case;prepare(r)
    r.u.mem_write(OBJ,b'\xa5'*148);r.wr(OBJ+8,44);r.wr(OBJ+108,DATA);r.wr(OBJ+112,count,*range(101,108))
    r.cstring(DATA+256,'ssddsdd')
    def get():
        assert r.rr(3)==DATA
        ident=r.rr(4);args=[]
        if ident==44 and count:
            args=[r.rr(i) for i in range(6,6+min(count,5))]
            if count>5:args += [r.rd(r.rr(1)+8+4*i) for i in range(count-5)]
        r.tracecall('get',ident,r.rr(5),args)
        if mutate and ident==44:r.wr(OBJ+16,2)
        return DATA+0x1000+ident*8
    r.at('GetString__Q26Realmc6LocaleiPce',get)
    r.call('LC_SetOptions__Q26Realmc9GCMessageiiPc',OBJ,mask,task,DATA+256)
    return memory(r,OBJ,148),r.trace

def simple(r,case):
    kind,value=case;prepare(r);r.u.mem_write(OBJ,b'\xa5'*768)
    r.at('__builtin_delete',lambda:r.tracecall('delete',r.rr(3),memory(r,OBJ,160)))
    r.at('FreeMemSize__6RealmcPvi',lambda:r.tracecall('free_size',r.rr(3),r.rr(4),memory(r,OBJ,160)))
    result=None
    if kind=='locale_ctor':r.call('__Q26Realmc6Locale',OBJ)
    elif kind=='locale_dtor':r.call('_._Q26Realmc6Locale',OBJ,value)
    elif kind=='message_dtor':r.call('_._Q26Realmc9GCMessage',OBJ,value)
    elif kind=='device_dtor':r.call('_._Q26Realmc12DeviceDriver',OBJ,value)
    elif kind=='block_ctor':r.call('__Q26Realmc18BlockCalculatorImp',OBJ)
    elif kind=='block_dtor':r.call('_._Q26Realmc18BlockCalculatorImp',OBJ,value)
    elif kind=='block_base_dtor':r.call('_._Q26Realmc15BlockCalculator',OBJ,value)
    elif kind=='file':r.call('SetTrcFile__Q26Realmc6LocalePCv',OBJ,value)
    elif kind=='length':
        if value is not None:r.wr(DATA,*value,0)
        result=r.call('GetWstrLength__Q26Realmc6LocalePCw',DATA if value is not None else 0)
    elif kind=='slot':result=r.call('LcGetSlotString__Q26Realmc9GCMessagei',OBJ,value)
    return result,memory(r,OBJ,768),r.trace

def card_name(r,case):
    wrapper,slot,length,source_length=case;prepare(r)
    output=addr('_6Realmc.sCardName') if wrapper else OUT
    r.u.mem_write(output,b'\xa5'*800);r.u.mem_write(DATA+256,bytes(range(256))*4);r.wr(INFO,slot<<16)
    r.at('MUTEX_lock',lambda:r.tracecall('lock',r.rr(3)))
    r.at('MUTEX_unlock',lambda:r.tracecall('unlock',r.rr(3)))
    def clear():r.tracecall('clear',r.rr(3),r.rr(4));r.u.mem_write(r.rr(3),bytes(r.rr(4)))
    r.at('MEM_clear',clear)
    r.wr(addr('_Q26Realmc11GCInterface.mpLocale'),DATA)
    def get():
        r.tracecall('get',r.rr(3),r.rr(4),r.text(r.rr(5)),memory(r,r.rr(6),4));return DATA+256
    r.at('GetString__Q26Realmc6LocaleiPce',get)
    r.at('GetWstrLength__Q26Realmc6LocalePCw',lambda:(r.tracecall('length',r.rr(3)),source_length)[1])
    if wrapper:ret=r.call('GetCardName__Q26Realmc11GCInterfaceRCQ26Realmc6CardID',OBJ,INFO)
    else:ret=r.call('GetCardName__Q26Realmc11GCInterfaceRCQ26Realmc6CardIDPwi',INFO,output,length)
    return ret,memory(r,output,800),r.trace

def lifecycle(r,case):
    destroy,flag,zero,redirect=case;prepare(r);r.u.mem_write(OBJ,b'\xa5'*712)
    r.wr(CFG,0x80001800,0x80001820,0,0);r.wr(CFG+64,0,0x80001840,0,0)
    def alloc():
        r.tracecall('alloc',r.text(r.rr(3)),*[r.rr(i) for i in range(4,8)],memory(r,OBJ,712))
        return 0 if zero else DATA+(0 if r.rr(4)==0xa000 else 128)
    r.callback(0x80001800,alloc)
    def free(other=False):
        r.tracecall('free_other' if other else 'free',r.rr(3),memory(r,OBJ,712))
        if redirect:r.wr(OBJ+696,CFG+64)
    r.callback(0x80001820,free);r.callback(0x80001840,lambda:free(True))
    r.at('CARDInit',lambda:r.tracecall('card_init',memory(r,OBJ,712)))
    r.at('FreeMemSize__6RealmcPvi',lambda:r.tracecall('free_size',r.rr(3),r.rr(4),memory(r,OBJ,712)))
    r.wr(addr('_Q26Realmc8GCDriver.MEMCARD_SECTOR_SIZE'),8192)
    r.wr(addr('_Q26Realmc8GCDriver.mMounted'),17);r.wr(addr('_Q26Realmc8GCDriver.mIsCardPresent'),19)
    if destroy:
        r.wr(OBJ+696,CFG,0 if zero else DATA,0 if zero else DATA+128)
        r.call('_._Q26Realmc8GCDriver',OBJ,flag)
    else:r.call('__Q26Realmc8GCDriverPCQ26Realmc14ConfigSettings',OBJ,CFG)
    return memory(r,OBJ,712),[r.rd(addr('_Q26Realmc8GCDriver.'+n)) for n in ['mMounted','mIsCardPresent']],r.trace

def references(r,case):
    release,count,adjust,change,global_match=case;prepare(r)
    r.u.mem_write(OBJ,b'\x55'*64);r.wr(OBJ,VT);r.wr(OBJ+28,count)
    globalp=addr('_6Realmc.gInterface');r.wr(globalp,OBJ if global_match else DATA)
    def before():
        assert r.rr(3)==OBJ+adjust;r.tracecall('before',r.rd(OBJ+28));r.wr(OBJ+28,count+change)
    def destroy():
        assert r.rr(3)==OBJ+adjust and r.rr(4)==3
        r.tracecall('destroy',r.rd(OBJ+28),r.rd(globalp));r.wr(OBJ+28,37)
    r.slot(VT,248,before,adjust);r.slot(VT,224,destroy,adjust)
    ret=r.call(('Release' if release else 'AddRef')+'__Q26Realmc12InterfaceImp',OBJ)
    return ret,memory(r,OBJ,64),r.rd(globalp),r.trace

def enumeration(r,case):
    first,index,mode=case;prepare(r)
    stat=addr('statInfo.626');r.u.mem_write(stat,b'\x55'*108);r.u.mem_write(INFO,b'\xa5'*28)
    r.wr(OBJ+4,INFO);r.wr(INFO,0x10000);r.wr(INFO+16,index);r.wr(DATA,0x10001)
    busy=[-1,-4,0] if mode=='busy_skip' else [0] if mode=='found' else [-4]
    calls=[0]
    def status():
        result=busy[min(calls[0],len(busy)-1)];calls[0]+=1
        r.tracecall('status',r.rr(3),r.rr(4),r.rr(5),result)
        if not result:
            r.cstring(stat,'save.dat');r.wr(stat+32,12345,0x87654321,0x41424344);r.u.mem_write(stat+44,b'EF')
        return result
    r.at('CARDGetStatus',status);r.at('THREAD_yield',lambda:r.tracecall('yield',r.rr(3)))
    if first:ret=r.call('FindFirst__Q26Realmc8GCDriverRCQ26Realmc6CardIDPQ26Realmc14FindInfoStruct',OBJ,DATA,INFO)
    else:ret=r.call('FindNext__Q26Realmc8GCDriver',OBJ)
    return ret,memory(r,INFO,28),memory(r,stat,108),r.trace

def open_file(r,config):
    prepare(r);r.u.mem_write(OBJ,b'\x55'*712);r.u.mem_write(FILE,b'\xa5'*228)
    card,info=INFO,INFO+128;r.wr(card,0x10000+config.get('sports',0));r.wr(info,DATA,100,*range(10,20));r.cstring(DATA,'save.dat')
    r.wr(OUT,0xabcdef01);r.wr(OBJ+692,8192);r.wr(FILE+68,VT)
    r.at('FindFreeFileDescriptor__Q26Realmc8GCDriver',lambda:0 if config.get('full') else FILE)
    def init():
        assert r.rr(3)==FILE+8 and (r.rr(4),r.rr(5),r.rr(6))==(card,info,config.get('mode',1))
        r.u.mem_write(FILE,bytes(228));r.wr(FILE+68,VT);r.wr(FILE+8,r.rd(card));r.u.mem_write(FILE+12,memory(r,info,48));r.wr(FILE+60,r.rr(6))
        r.tracecall('init',memory(r,FILE,228))
    r.slot(VT,16,init,8)
    def blocks():
        assert (r.rr(3),r.rr(4),r.rr(5),r.rr(6))==(OBJ,card,FILE+12,FILE+208)
        r.wr(FILE+208,72);r.tracecall('blocks');return 3
    r.at('GetFileBlocks__Q26Realmc8GCDriverRCQ26Realmc6CardIDPCQ26Realmc8FileInfoPUi',blocks)
    def lookup():
        r.tracecall('lookup',r.rr(3),r.text(r.rr(4)),r.rd(r.rr(5)));r.wr(r.rr(5),17);return config.get('lookup',0)
    r.at('FindFileNumber__Q26Realmc8GCDriverPcPi',lookup)
    def delete():r.tracecall('delete',r.rr(3),r.rr(4),r.rr(5));return config.get('delete',0)
    r.at('DeleteFile__Q26Realmc8GCDriverRCQ26Realmc6CardIDPCQ26Realmc8FileInfo',delete)
    calls=[0]
    def card_call(label,n):
        calls[0]+=1;result=-1 if config.get('busy') and calls[0]==1 else config.get('card',0)
        r.tracecall(label,*[r.rr(i) for i in range(3,3+n)],result)
        if not result:r.wr(FILE+72,1,17)
        return result
    r.at('CARDOpen',lambda:card_call('open',3));r.at('CARDFastOpen',lambda:card_call('fast_open',3));r.at('CARDCreate',lambda:card_call('create',4))
    r.at('THREAD_yield',lambda:r.tracecall('yield',r.rr(3)))
    def bio():r.tracecall('bio',r.rr(3),r.rr(4));r.wr(FILE+72,1,17);return config.get('card',0)
    r.at('NGCSportsBioCreate__Q26Realmc8GCDriverPQ26Realmc16GcFileDescriptor',bio)
    def status():
        r.tracecall('status',r.rr(3),r.rr(4),r.rr(5),memory(r,FILE,228));return config.get('status',0)
    r.at('CARDGetStatus',status)
    def header(label):r.tracecall(label,r.rr(3),r.rr(4),r.rd(OUT));return config.get(label,0)
    r.at('VerifyHeaderChecksum__Q26Realmc8GCDriverPQ26Realmc16GcFileDescriptor',lambda:header('verify'))
    r.at('WriteHeaderData__Q26Realmc8GCDriverPQ26Realmc16GcFileDescriptor',lambda:header('write'))
    r.at('CARDClose',lambda:r.tracecall('close',r.rr(3),r.rd(OUT),memory(r,FILE,228)))
    ret=r.call('OpenFile__Q26Realmc8GCDriverRCQ26Realmc6CardIDPCQ26Realmc8FileInfoQ26Realmc12FileOpenModePPQ26Realmc18OpenFileDescriptor',OBJ,card,info,config.get('mode',1),OUT)
    return ret,r.rd(OUT),memory(r,FILE,228),r.trace

@unittest.skipIf(ppc.Uc is None,'Optional Unicorn not installed')
class CardSupportTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            _,ppc.original=ppc.load_target();ppc.symbols={s['name']:s for s in ppc.original.symbols() if s['section']}
        except (FileNotFoundError,ValueError) as exc:raise unittest.SkipTest(str(exc))
    def cases(self,unit,body,cases):
        path=native(unit)
        if not (path/'compiled.elf').exists():self.skipTest('Build card support units first')
        for case in cases:
            with self.subTest(unit=unit,case=case):
                self.assertEqual(ppc.normalized(body(Run(),case)),ppc.normalized(body(Run(path),case)))
    def test_locale_format(self):
        cases=[(None,[],'plain',i) for i in range(5)]
        for i,n in itertools.product(range(5),[0,1,-1,10,-123,2147483647,-2147483648]):
            cases.append(('d',[n],'"Number %1"',i))
        cases += [('s',['u'],'[%1]',4),('ss',['s','u'],'%2 %1 %10',0),('s',['e'],'%1',0),
                  ('xs',['u'],'%2',0),('cd',[0x7f000000,-23],'%2/%1',1),('pd',[0x12340000,42],'%1%2',2),
                  ('ddddddd',[1,2,3,4,5,6,7],'%7 %6 %5 %4 %3 %2 %1',4),('sssssss',['s']*7,'%7%1',2),
                  ('s',['s'],None,3),('',[],'',4)]
        self.cases('locale_string',locale_string,cases)
    def test_options(self):
        cases=[(mask,task,2,False) for mask,task in itertools.product(range(1024),[1,5,6])]
        cases += [(mask,task,n,mutate) for mask,task,n,mutate in itertools.product([0,21,68,384,1023],[1,6],[-1,0,1,3,4,5,6,7,8],[False,True])]
        self.cases('message_options',options,cases)
    def test_small_helpers(self):
        for unit,kind,values in [('locale_lifecycle','locale_ctor',[0]),('locale_lifecycle','locale_dtor',range(4)),('locale_file','file',[0,DATA]),('locale_length','length',[None,[],[1],[0x10000,65,0x1ffff]]),('message_options','slot',[-1,0,1,2]),('message_destructor','message_dtor',range(4)),('device_driver_destructor','device_dtor',range(4)),('block_calculator_constructor','block_ctor',[0]),('block_calculator_destructor','block_dtor',range(4)),('block_base_destructor','block_base_dtor',range(4))]:
            self.cases(unit,simple,[(kind,v) for v in values])
    def test_card_names(self):self.cases('card_names',card_name,itertools.product([False,True],[0,1,7],[0,1,4,16,192],[0,1,3,50]))
    def test_driver_lifecycle(self):self.cases('gc_driver_lifecycle',lifecycle,itertools.product([False,True],range(4),[False,True],[False,True]))
    def test_interface_refs(self):self.cases('interface_refs',references,itertools.product([False,True],[0,1,2,17],[-4,0,8],[-1,0,1],[False,True]))
    def test_driver_find(self):self.cases('gc_driver_find',enumeration,itertools.product([False,True],[-1,0,125,126,127],['found','busy_skip','missing']))
    def test_driver_open(self):
        cases=[dict(sports=s,mode=m,busy=b,card=c) for s,m,b,c in itertools.product([0,1],[1,512,513],[0,1],[0,-4,-5,-6])]
        for k,vs in {'full':[1],'lookup':[4,15],'delete':[4,5],'verify':[6,14],'write':[1,5],'status':[-5]}.items():
            for value,s,m in itertools.product(vs,[0,1],[1,512]):cases.append(dict(sports=s,mode=m,**{k:value}))
        self.cases('gc_driver_open',open_file,cases)

if __name__=='__main__':unittest.main()
