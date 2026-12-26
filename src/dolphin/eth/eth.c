// AI-assisted adaptation of bfbbdecomp/bfbb. See docs/Network.md.
#include <string.h>
#include <dolphin/eth/eth.h>
#include <dolphin/exi.h>
#include <dolphin/os.h>

extern u8 private_macaddr[6];
extern u8 __revid;
extern u16 __devid;
extern u8 __acstart;
static void recvsub1(void);

extern BOOL __sendbusy;
extern u16* protoarray;
extern s32 protonum;
extern void* (*recvcallback0)(u16, s32, u8);
extern void (*recvcallback1)(u8*, s32);
extern void (*__sendcallback)(u8);
static ETHStat ethstat;
static BOOL __recvpriorityflag;
static u8* __sendadr;
static s32 __sendlen;
static s32 __senddmalen;
static s32 __sendimmlen;
static OSAlarm rcvchk_alarm;

typedef struct Descriptor {
    u8 nextpacketL;
    u8 lengthAndNext;
    u8 packetLengthH;
    u8 status;
} Descriptor;

typedef struct Descriptor2 {
    u16 nextpacket;
    u16 packetlength;
    u8 status;
} Descriptor2;

static u8 tmppool0[1536] ATTRIBUTE_ALIGN(32);
static u8 tmppool1[1536] ATTRIBUTE_ALIGN(32);
extern u32 recvlen0;
extern u32 recvlen1;
extern Descriptor2 d2;
extern u8* recvaddr;
extern u16 rwp;
extern u16 rrp;

static void readbuffer0(u16 cmd);
static void readbuffer1(s32 chan, OSContext* context);
static void readbuffersub(s32 chan, OSContext* context);
static void sendsub0(s32 chan, OSContext* context);
static void sendsub1(s32 chan, OSContext* context);
static BOOL OnReset(BOOL final);

static inline u16 swap16(u16 val) {
    u16 ret = __lhbrx(&val, 0);
    return ret;
}

static inline u8 readEXIcmd(u8 cmd) {
    u16 ethcmd;
    u8 rdata;

    ethcmd = 0x0000 | (cmd << 8);
    EXISelect(0, 2, 5);
    EXIImm(0, &ethcmd, sizeof(ethcmd), EXI_WRITE, NULL);
    EXISync(0);
    EXIImm(0, &rdata, sizeof(rdata), EXI_READ, NULL);
    EXISync(0);
    EXIDeselect(0);
    return rdata;
}

static inline void writeEXIcmd(u8 cmd, u8 imr) {
    BOOL ret;
    u16 ethcmd;

    ethcmd = 0x4000 | (cmd << 8);
    ret = EXISelect(0, 2, 5);
    EXIImm(0, &ethcmd, sizeof(ethcmd), EXI_WRITE, NULL);
    EXISync(0);
    EXIImm(0, &imr, sizeof(imr), EXI_WRITE, NULL);
    EXISync(0);
    EXIDeselect(0);
}

static inline void readEXIcmdLong(u8 cmd, void* address, s32 length) {
    u16 ethcmd;

    ethcmd = cmd << 8;
    EXISelect(0, 2, 5);
    EXIImm(0, &ethcmd, sizeof(ethcmd), EXI_WRITE, NULL);
    EXISync(0);
    EXIImmEx(0, address, length, EXI_READ);
    EXIDeselect(0);
}

static inline void writeEXIcmdLong(u8 cmd, void* address, s32 length) {
    BOOL ret;
    u16 ethcmd;

    ethcmd = 0x4000 | (cmd << 8);
    ret = EXISelect(0, 2, 5);
    EXIImm(0, &ethcmd, sizeof(ethcmd), EXI_WRITE, NULL);
    EXISync(0);
    EXIImmEx(0, address, length, EXI_WRITE);
    EXIDeselect(0);
}

static inline void readcmdLong(u16 cmd, void* addr, s32 length) {
    u32 ethcmd;

    ethcmd = 0x80000000 | (cmd << 8);
    EXISelect(0, 2, 5);
    EXIImm(0, &ethcmd, sizeof(ethcmd), EXI_WRITE, NULL);
    EXISync(0);
    EXIImmEx(0, addr, length, EXI_READ);
    EXIDeselect(0);
}

static inline void writecmdLong(u16 cmd, void* addr, s32 length) {
    u32 ethcmd = 0xC0000000 | (cmd << 8);
    EXISelect(0, 2, 5);
    EXIImm(0, &ethcmd, sizeof(ethcmd), EXI_WRITE, NULL);
    EXISync(0);
    EXIImmEx(0, addr, length, EXI_WRITE);
    EXIDeselect(0);
}

static inline u8 readcmd(u16 cmd) {
    u8 val;

    readcmdLong(cmd, &val, sizeof(val));
    return val;
}

static inline void writecmd(u16 cmd, u8 val) {
    writecmdLong(cmd, &val, sizeof(val));
}

static inline Descriptor2 getdescriptor(u16 address) {
    // The original reloads all six bytes of the static descriptor before
    // copying them to d2, including the trailing byte. See docs/Network.md.
    static volatile Descriptor2 tmpd2;
    Descriptor d;

    readcmdLong(address, &d, sizeof(d));
    tmpd2.nextpacket = ((d.lengthAndNext & 0x0F) << 8) | d.nextpacketL;
    tmpd2.packetlength = (d.packetLengthH << 4) | ((d.lengthAndNext >> 4) & 0x0F);
    tmpd2.status = d.status;
    return tmpd2;
}

static inline u16 readcmd16(u8 cmd) {
    u16 tmp16;

    readcmdLong(cmd, &tmp16, sizeof(tmp16));

    return swap16(tmp16);
}

static inline void writecmd16(u8 cmd, u16 val) {
    u16 tmp16;

    tmp16 = swap16(val);
    writecmdLong(cmd, &tmp16, sizeof(tmp16));
}

static inline void recvsub0(void) {
    rwp = readcmd16(0x16);
    rrp = readcmd16(0x18);
    recvsub1();
}

static void recvsub1(void) {
    u16 packettype;
    s32 i;
    u8 lrps;
    u16 address;

    recvlen0 = recvlen1 = 0;
    while (rrp != rwp) {
        address = (rrp & 0xFF) << 8;
        d2 = getdescriptor(address);
        readcmdLong(address + 0x10U, &packettype, sizeof(packettype));

        if (protonum > 0) {
            for (i = 0; i < protonum; i++) {
                if (packettype == protoarray[i]) {
                    break;
                }
            }

            if (i == protonum) {
                goto update_pointers;
            }
        }

        if (recvcallback0) {
            lrps = d2.status;
            recvaddr = (*recvcallback0)(packettype, d2.packetlength, lrps);

            if (recvaddr != NULL) {
                if (address + 4U + d2.packetlength > 0x1000U) {
                    recvlen1 = address - 0x0FFCU + d2.packetlength;
                    recvlen0 = d2.packetlength - recvlen1;
                } else {
                    recvlen0 = d2.packetlength;
                    recvlen1 = 0;
                }

                readbuffer0(address + 4U);
                return;
            }
        }

update_pointers:
        rrp = d2.nextpacket;
        rwp = readcmd16(0x16);
    }

    writecmd16(0x18, rwp);
    writecmd(0x0009, 0x02);

    writeEXIcmd(0x02, 0xF8);
    EXIUnlock(0);
}

static void readbuffer0(u16 cmd) {
    u32 etcmd;
    u32 length;

    length = OSRoundUp32B(recvlen0);
    etcmd = 0x80000000 | (cmd << 8);

    EXISelect(0, 2, 5);
    EXIImm(0, &etcmd, sizeof(etcmd), EXI_WRITE, NULL);
    EXISync(0);
    EXIDma(0, tmppool0, length, EXI_READ, recvlen1 != 0 ? &readbuffersub : &readbuffer1);
}

static void readbuffersub(s32 chan, OSContext* context) {
    u32 etcmd;
    u32 length;

    length = OSRoundUp32B(recvlen1);
    EXIDeselect(0);

    etcmd = 0x80000000 | (0x0100 << 8);
    EXISelect(0, 2, 5);
    EXIImm(0, &etcmd, sizeof(etcmd), EXI_WRITE, NULL);
    EXISync(0);
    EXIDma(0, tmppool1, length, EXI_READ, readbuffer1);

}

static void readbuffer1(s32 chan, OSContext* context) {
    EXIDeselect(0);

    DCInvalidateRange(tmppool0, OSRoundUp32B(recvlen0));
    if (recvlen1 != 0) {
        DCInvalidateRange(tmppool1, OSRoundUp32B(recvlen1));
    }

    if (recvcallback1) {
        memcpy(recvaddr, tmppool0, recvlen0);
        if (recvlen1 != 0) {
            memcpy(recvaddr + recvlen0, tmppool1, recvlen1);
        }
        __ETHFilter(recvaddr, d2.packetlength);
        (*recvcallback1)(recvaddr, d2.packetlength);
    }

    rrp = d2.nextpacket;
    rwp = readcmd16(0x16);
    recvsub1();

}

// From bfbbdecomp/bfbb, src/dolphin/include/dolphin/eth/hashfunc.c.
static inline u32 hashfunc(u32 seccode) {
    u8 p;
    u8 q;
    u8 r;
    u8 s;
    u8 a[sizeof(seccode)];
    u8 dev[sizeof(__devid)];

    memcpy(a, &seccode, sizeof(seccode));
    memcpy(dev, &__devid, sizeof(__devid));

    p = (a[0] + a[1] * 0xC1 + 0x18 + __revid) ^ (a[3] * a[2] + 0x90);
    q = (a[1] + a[2] + 0x90) ^ (p - 0xC1 + a[0]);
    r = (a[2] + 0xC8) ^ (p + ((dev[0] + __revid * 0x23) ^ 0x19));
    s = (a[0] + 0xC1) ^ (a[3] + ((dev[1] + 0xC8) ^ 0x90));

    return (p << 24) | (q << 16) | (r << 8) | s;
}

static inline void patchthru(void) {
    u32 rnda;
    u32 fa;

    writeEXIcmd(0x05, __acstart);
    readEXIcmdLong(0x08, &rnda, sizeof(rnda));
    fa = hashfunc(rnda);
    writeEXIcmdLong(0x09, &fa, sizeof(fa));
}

static void exiinthandler(s32 chan, OSContext* context) {
    u8 ir;
    u8 exiisr;
    BOOL ret;
    BOOL sendcbflag;
    u8 ltps;
    u8 lrps;
    u8 result;
    void (*callback)(u8);

    sendcbflag = FALSE;
    ret = EXILock(0, 2, &exiinthandler);
    if (ret != FALSE) {
        exiisr = readEXIcmd(0x03);
        writeEXIcmd(0x02, 0x00);

        switch (__cntlzw(exiisr)) {
            case 0x18: {
                writeEXIcmd(0x03, 0x80);
                break;
            }

            case 0x1A: {
                writeEXIcmd(0x03, 0x20);
                writeEXIcmd(0x02, 0xF8);
                EXIUnlock(0);
                #ifdef DEBUG
                OSPanic(__FILE__, 765, "exi cmderr\n");
                #endif
                return;
            }

            case 0x19: {
                writeEXIcmd(0x03, 0x40);
                writeEXIcmd(0x02, 0xF8);
                EXIUnlock(0);
                return;
            }

            case 0x1B: {
                patchthru();
                writeEXIcmd(0x03, 0x10);
                writeEXIcmd(0x02, 0xF8);
                EXIUnlock(0);
                return;
            }

            case 0x1C: {
                result = readEXIcmd(0x0B);
                writeEXIcmd(0x03, 0x08);
                writeEXIcmd(0x02, 0xF8);
                EXIUnlock(0);

                if (result != 1) {
                    #ifdef DEBUG
                    OSPanic(__FILE__, 785, "ETHLIB: hash func error\n");
                    #endif
                }

                return;
            }
        }

        ir = readcmd(0x0009);
        if (__recvpriorityflag == TRUE && (ir & 2) != 0) {
            ethstat.rcvcount++;
            recvsub0();
        } else {
            switch (__cntlzw(ir)) {
                case 0x18: {
                    ethstat.rbf++;
                    writecmd(0x0009, 0x80);
                    break;
                }

                case 0x19: {
                    writecmd(0x0009, 0x40);
                    break;
                }

                case 0x1A: {
                    ethstat.fifoe++;
                    writecmd(0x0009, 0x20);
                    break;
                }

                case 0x1B: {
                    ethstat.te++;
                    //ASSERTLINE(816, __sendbusy);
                    __sendbusy = FALSE;
                    ltps = readcmd(0x0004);

                    if ((ltps & 0x10) != 0) {
                        ethstat.tx_crs++;
                    }

                    if ((ltps & 0x20) != 0) {
                        ethstat.tx_uf++;
                    }

                    if ((ltps & 0x40) != 0) {
                        ethstat.tx_owc++;
                    }

                    sendcbflag = TRUE;
                    writecmd(0x0009, 0x10);
                    break;
                }

                case 0x1C: {
                    ethstat.re++;

                    lrps = readcmd(0x0005);
                    if ((lrps & 1) != 0) {
                        ethstat.rx_bf++;
                    }

                    if ((lrps & 2) != 0) {
                        ethstat.rx_crc++;
                    }

                    if ((lrps & 4) != 0) {
                        ethstat.rx_fae++;
                    }

                    if ((lrps & 8) != 0) {
                        ethstat.rx_fo++;
                    }

                    if ((lrps & 0x10) != 0) {
                        ethstat.rx_rw++;
                    }

                    if ((lrps & 0x40) != 0) {
                        ethstat.rx_rf++;
                    }

                    writecmd(0x0009, 0x08);
                    break;
                }

                case 0x1D: {
                    //ASSERTLINE(868, __sendbusy);
                    ethstat.sendcount++;
                    __sendbusy = FALSE;
                    sendcbflag = TRUE;
                    ltps = readcmd(0x0004);
                    writecmd(0x0009, 0x04);
                    break;
                }

                case 0x1E: {
                    ethstat.rcvcount++;
                    recvsub0();
                    return;
                }

                case 0x1F: {
                    ethstat.cntof++;
                    writecmd(0x0009, 0x01);
                    break;
                }
            }

            writeEXIcmd(0x02, 0xF8);
            EXIUnlock(0);

            if (sendcbflag) {
                callback = __sendcallback;
                __sendcallback = NULL;
                __ETHPostSend(ltps, callback, __sendadr);
            }

        }
    }
}

void ETHSendAsync(void* addr, s32 length, void (*callback2)(u8)) {
    __sendadr = addr;
    __sendlen = length;
    __sendbusy = TRUE;
    __sendcallback = callback2;
    sendsub0(0, NULL);
}

static void sendsub0(s32 chan, OSContext* context) {
    u32 etcmd;
    if (EXILock(0, 2, sendsub0)) {
        if (__sendlen < 60)
            __sendlen = 60;
        __senddmalen = OSRoundDown32B(__sendlen);
        __sendimmlen = __sendlen - __senddmalen;
        DCStoreRange(__sendadr, __senddmalen);

        etcmd = 0xC0000000 | (0x0048 << 8);
        EXISelect(0, 2, 5);
        EXIImm(0, &etcmd, sizeof(etcmd), EXI_WRITE, NULL);
        EXISync(0);
        EXIDma(0, __sendadr, __senddmalen, EXI_WRITE, &sendsub1);
    }
}

static void sendsub1(s32 chan, OSContext* context) {
    u8 ncra;

    if (__sendimmlen != 0) {
        EXIImmEx(0, __sendadr + __senddmalen, __sendimmlen, EXI_WRITE);
    }

    EXIDeselect(0);
    ncra = readcmd(0x0000);
    //ASSERTLINE(1033, (ncra & ME_NCRA_TXFIFO) == 0);
    ncra |= ME_NCRA_TXFIFO;
    writecmd(0x0000, ncra);
    EXIUnlock(0);
}

void ETHGetMACAddr(u8* macaddr) {
    memcpy(macaddr, private_macaddr, sizeof(private_macaddr));
}

static BOOL OnReset(BOOL final) {
    if (!final)
        OSCancelAlarm(&rcvchk_alarm);
    return TRUE;
}
