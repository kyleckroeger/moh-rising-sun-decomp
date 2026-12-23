"""Original/native PPC checks for card startup, message delivery and REAL helpers.

Hardware, allocation and scheduling services are stubbed; this is not a game boot.
"""
import itertools
import struct
import unittest
from pathlib import Path
import test_explosion_grenade as ppc
from test_shortlist_partials import Run
from test_frontend_screens import addr, memory
from test_feng_animation_lists import copy_stubs

ROOT=Path(__file__).resolve().parents[1]
OBJ,DATA,CFG,OTHER=[0x10100000+n*0x10000 for n in range(4)]

def native(name):
    return ppc.built_unit(name)

def setup(r):
    r.rw(13,addr('_SDA_BASE_'));r.rw(2,addr('_SDA2_BASE_'));copy_stubs(r);r.string_stubs()

def interface(r,case):
    kind,flag=case;setup(r);r.u.mem_write(OBJ,b'\xa5'*60);r.wr(CFG,1,2,3,4)
    def mutex(label):r.tracecall(label,r.rr(3),memory(r,OBJ,60));r.u.mem_write(r.rr(3),bytes(range(28)));return 0
    r.at('MUTEX_create',lambda:mutex('create'));r.at('MUTEX_destroy',lambda:mutex('destroy'))
    r.at('FreeMemSize__6RealmcPvi',lambda:r.tracecall('free_size',r.rr(3),r.rr(4),memory(r,OBJ,60)))
    r.at('__builtin_delete',lambda:r.tracecall('delete',r.rr(3),memory(r,OBJ,60)))
    if kind=='ctor':r.call('__Q26Realmc12InterfaceImpRCQ26Realmc14ConfigSettings',OBJ,CFG)
    else:r.call('_._Q26Realmc'+('13BaseInterface' if kind=='base' else '12InterfaceImp'),OBJ,flag)
    return memory(r,OBJ,60),r.trace

def constructor(r,case):
    null_alloc,redirect=case;setup(r);r.u.mem_write(OBJ,b'\xa5'*60);r.wr(CFG,11,22,33,44)
    names={'mCardName':192,'mMCardThread':792,'mMutex':28,'mMsgTimer':16,'mStackBuffer':4,'mStackSize':4,'mExitThread':4,'mReadFailed':4,'mWriteFailed':4,'mpDriver':4,'mpLocale':4,'mUserMsg':4,'mTaskMsg':148,'mFindResult':184,'mBlockCalculator':24}
    def pointer(n):return addr('_Q26Realmc11GCInterface.'+n)
    def snapshot():return {n:memory(r,pointer(n),size) for n,size in names.items()}
    for n,size in names.items():r.u.mem_write(pointer(n),b'\xa5'*size)
    def mutex():
        r.tracecall('mutex',r.rr(3),memory(r,OBJ,60));r.u.mem_write(r.rr(3),bytes(range(28)));return 0
    r.at('MUTEX_create',mutex)
    def alloc(label):
        r.tracecall(label,r.text(r.rr(3)) if r.rr(3) else None,*[r.rr(i) for i in range(4,8)])
        return 0 if null_alloc else (DATA if label=='size_alloc' else DATA+4096)
    r.at('AllocateMemSize__6RealmcPCciiii',lambda:alloc('size_alloc'))
    r.at('AllocateMem__6RealmcPCciiii',lambda:alloc('alloc'))
    def driver():r.tracecall('driver',r.rr(3),r.rr(4),memory(r,r.rr(4),16));return r.rr(3)
    r.at('__Q26Realmc8GCDriverPCQ26Realmc14ConfigSettings',driver)
    def thread():
        r.tracecall('thread',*[r.rr(i) for i in range(3,8)],snapshot())
        if redirect:r.wr(pointer('mpDriver'),OTHER)
        return 1
    r.at('THREAD_create',thread)
    def sector():r.tracecall('sector',r.rr(3),memory(r,r.rr(4),4));return 8192
    r.at('GetSectorSize__Q26Realmc8GCDriverRCQ26Realmc6CardID',sector)
    r.at('Init__Q26Realmc18BlockCalculatorImpPQ26Realmc8GCDriverUi',lambda:r.tracecall('block_init',r.rr(3),r.rr(4),r.rr(5)))
    ret=r.call('__Q26Realmc11GCInterfaceRCQ26Realmc14ConfigSettings',OBJ,CFG)
    return ret,memory(r,OBJ,60),snapshot(),r.trace

def delivery(r,case):
    initialized,active,delta,pending,atexit_result=case;setup(r)
    msg=addr('sMsg.551');guard=addr('_.tmp_0.552');timer=addr('_Q26Realmc11GCInterface.mMsgTimer');new=addr('_Q26Realmc11GCInterface.mpNewTaskMsg')
    r.u.mem_write(msg,b'\xa5'*148);r.wr(guard,initialized);r.wr(timer,active,100,8,3)
    r.u.mem_write(DATA,bytes(range(148)));r.u.mem_write(OTHER,bytes(255-i for i in range(148)))
    r.wr(new,DATA if pending in (1,2) else 0)
    def atexit():
        r.tracecall('atexit',r.rr(3),r.rd(guard),memory(r,msg,148))
        if pending==3:r.wr(new,DATA)
        return atexit_result
    def lock():
        r.tracecall('lock',r.rr(3),r.rd(new),memory(r,msg,148))
        if pending==2:r.wr(new,OTHER)
        return 0
    r.at('atexit',atexit);r.at('MUTEX_lock',lock)
    r.at('MUTEX_unlock',lambda:r.tracecall('unlock',r.rr(3),r.rd(new),memory(r,msg,148)))
    result=[]
    for change in [delta,0]:
        result.append(r.call('GetMessage__Q26Realmc11GCInterfacei',OBJ,change))
        result.append((memory(r,msg,148),memory(r,timer,16),r.rd(new),r.rd(guard)))
    # The original has several unrelated __tcf_0 symbols; pin this local helper.
    r.entries['__tcf_0']={'address':0x8020dd24}
    r.call('__tcf_0')
    return result,memory(r,msg,148),r.trace

def devices(r,case):
    kind,index,slot=case;setup(r);r.u.mem_write(OBJ,b'\xa5'*160)
    r.at('__builtin_delete',lambda:r.tracecall('delete',r.rr(3),memory(r,OBJ,160)))
    if kind=='default':r.call('__9CMCDevice',OBJ)
    elif kind=='params':r.call('__9CMCDevicePQ26Realmc9InterfaceUiUi',OBJ,DATA,index,slot)
    else:r.call('_._9CMCDevice',OBJ,index)
    return memory(r,OBJ,160),r.trace

def device_init(r,case):
    setup(r);cards=addr('gs_cards');r.u.mem_write(cards,b'\xa5'*320);r.wr(cards,0x12345678);r.wr(cards+160,0x87654321)
    def construct():
        p=r.rr(3);r.tracecall('construct',r.rr(4),r.rr(5),r.rr(6))
        # Seed the whole temporary: the real ctor leaves name bytes unspecified.
        r.u.mem_write(p,bytes((case+i+r.rr(6))%256 for i in range(160)));r.wr(p,addr('_vt.9CMCDevice'))
        return p
    r.at('__9CMCDevicePQ26Realmc9InterfaceUiUi',construct)
    r.at('__builtin_delete',lambda:r.tracecall('unexpected_delete',r.rr(3)))
    r.call('Init__9CMCDevicePQ26Realmc9Interface',DATA)
    return memory(r,cards,320),r.trace

def find(r,case):
    initialized,first,pattern,filenames,error=case;setup(r)
    info=addr('findFileInfo.578');guard=addr('_.tmp_0.579');result=addr('_Q26Realmc11GCInterface.mFindResult')
    r.u.mem_write(result,b'\xa5'*184);r.u.mem_write(info,b'\x55'*28);r.wr(guard,initialized)
    r.wr(addr('_Q26Realmc11GCInterface.mpDriver'),OBJ);r.wr(CFG,0x10002);r.cstring(DATA,pattern)
    index=[0]
    def next_entry(label):
        assert r.rr(3)==OBJ
        if label=='first':assert r.rr(4)==CFG and r.rr(5)==info
        r.tracecall(label,memory(r,info,28),memory(r,result,184))
        n=index[0];index[0]+=1
        if n==len(filenames):return error
        at=OTHER+n*64;r.cstring(at,filenames[n]);r.wr(info+4,at,100+n,0x12345678+n,n,0x41424344+n)
        r.u.mem_write(info+24,struct.pack('>H',0x4546+n));return 0
    r.at('FindFirst__Q26Realmc8GCDriverRCQ26Realmc6CardIDPQ26Realmc14FindInfoStruct',lambda:next_entry('first'))
    r.at('FindNext__Q26Realmc8GCDriver',lambda:next_entry('next'))
    ret=r.call('Find__Q26Realmc11GCInterfaceRCQ26Realmc6CardIDPCcb',CFG,DATA,pattern is not None and first)
    return ret,memory(r,info,28),memory(r,result,184),r.rd(guard),r.trace

def wildcard(r,case):
    setup(r);pattern,text=case;r.u.mem_write(DATA,pattern+b'\0');r.u.mem_write(OTHER,text+b'\0')
    return r.call('WildCardCompare__FPcT0',DATA,OTHER)

def ustr(r,case):
    mode,values,length,alias=case;setup(r)
    r.u.mem_write(DATA,b'\xa5'*256);r.u.mem_write(OTHER,struct.pack('>'+str(len(values)+1)+'H',*values,0)+b'\x55'*128)
    destination=OTHER+2*alias if alias>=0 else DATA
    if mode=='length':ret=r.call('USTR_length',OTHER)
    elif mode=='copy':r.call('USTR_copy',destination,OTHER);ret=None
    else:r.call('USTR_ncopy',destination,OTHER,length);ret=None
    return ret,memory(r,DATA,256),memory(r,OTHER,160)

def exits(r,case):
    remove,layout,callback=case;setup(r);array=addr('exitfunctions')
    r.wr(array,*layout);r.call('REAL_removeexit' if remove else 'REAL_addexit',callback)
    return memory(r,array,256)

def cpu(r,clock):
    setup(r);p=addr('cpuinfo');r.wr(0x800000fc,clock);r.u.mem_write(p,b'\xa5'*24)
    r.call('CPU_detect');return memory(r,p,24)

def pads(r,case):
    started,mutate=case;setup(r);a=addr('vgPadStatus');b=addr('gPadStatus');flag=addr('giPADStarted')
    r.u.mem_write(a,b'\xa5'*48);r.u.mem_write(b,b'\x55'*48);r.wr(flag,started);r.wr(addr('OldCallBack'),DATA)
    def callback():
        r.tracecall('callback',r.rr(3))
        if mutate:r.wr(flag,17)
        return OTHER
    def fill():
        r.tracecall('fill',r.rr(3),r.rr(4),r.rr(5));r.u.mem_write(r.rr(3),bytes([r.rr(4)])*r.rr(5))
    r.at('PADSetSamplingCallback',callback);r.at('SISetSamplingRate',lambda:r.tracecall('rate',r.rr(3)));r.at('MEM_fill',fill)
    ret=r.call('iPAD_restore__Fv')
    return ret,r.rd(flag),memory(r,a,48),memory(r,b,48),r.trace

def codec(r,flag):
    setup(r);r.u.mem_write(OBJ,b'\xa5'*24);r.wr(addr('_4RCMP.rcmp_sys')+4,0x80001800)
    r.callback(0x80001800,lambda:r.tracecall('free',r.rr(3),memory(r,OBJ,24)))
    r.call('_._Q24RCMP5CODEC',OBJ,flag);return memory(r,OBJ,24),r.trace

@unittest.skipIf(ppc.Uc is None,'Optional Unicorn not installed')
class CardLifecycleTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:_,ppc.original=ppc.load_target();ppc.symbols={s['name']:s for s in ppc.original.symbols() if s['section']}
        except (FileNotFoundError,ValueError) as exc:raise unittest.SkipTest(str(exc))
    def cases(self,unit,body,cases):
        path=native(unit)
        if not (path/'compiled.elf').exists():self.skipTest('Build card lifecycle units first')
        for case in cases:
            with self.subTest(unit=unit,case=case):self.assertEqual(ppc.normalized(body(Run(),case)),ppc.normalized(body(Run(path),case)))
    def test_interface(self):
        self.cases('interface_lifecycle',interface,itertools.product(['ctor','dtor'],range(4)))
        self.cases('base_interface_destructor',interface,[('base',i) for i in range(4)])
    def test_constructor(self):self.cases('gc_interface_constructor',constructor,itertools.product([False,True],repeat=2))
    def test_delivery(self):self.cases('gc_message_delivery',delivery,itertools.product([0,1],[0,1,2],[0,5,-3,0x7fffffff],range(4),[0,1]))
    def test_devices(self):
        self.cases('device_constructors',devices,itertools.product(['default','params'],[0,1,0xffffffff],[0,1,65535,65536]))
        self.cases('device_destructor',devices,[('dtor',i,0) for i in range(4)])
    def test_device_init(self):self.cases('mcdevice_init',device_init,[0,17,253])
    def test_find(self):self.cases('gc_interface_find',find,itertools.product([0,1],[False,True],['*.sav','p?','*','','none','x'*35],[[],['a','p1','b.sav'],['x'*35]],[-4,4,15]))
    def test_wildcard(self):
        patterns=[b'',b'*',b'?',b'a',b'*a*',b'a*b?c',b'**ab**',b'?.sav',b'\xff*',b'*\xff']
        texts=[b'',b'a',b'abc',b'xxabzz',b'a.sav',b'\xff',b'x\xff']
        self.cases('wildcard',wildcard,itertools.product(patterns,texts))
    def test_ustr(self):
        cases=list(itertools.product(['length','copy','ncopy'],[[],[65],[0x3a9,0x65e5,0xffff]],[-1,0,1,2,8],[-1,0]))
        cases += [('ncopy',[65,66,67],2,1)]
        self.cases('ustr',ustr,cases)
    def test_exits(self):
        layouts=[[0]*64,list(range(1,65)),[0 if i%2 else i+1 for i in range(64)],[7]*64,[1]*63+[0]]
        self.cases('real_exit_callbacks',exits,itertools.product([False,True],layouts,[0,1,7,64,0x80001000]))
    def test_cpu(self):self.cases('cpu_detect',cpu,[0,1,486000000,0xffffffff])
    def test_pads(self):self.cases('ipad_restore',pads,itertools.product([0,1,-1],[False,True]))
    def test_codec(self):self.cases('codec_destructor',codec,range(4))

if __name__=='__main__':unittest.main()
