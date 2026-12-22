// AI-assisted reconstruction of the SN DVD exception entry. See docs/research/sn-io.md.
struct OSContext;
void DSIHandler(unsigned char, struct OSContext *, unsigned int, unsigned int);

// Context offsets and GQR numbers follow the Dolphin OS exception convention.
#define SAVE_GQR(number, offset) "mfspr 0,912+" #number "\n\tstw 0," #offset "(4)\n\t"

static void __attribute__((naked)) DSIExcHandler(unsigned char exception, struct OSContext *context) {
    // Only the data breakpoint takes the DVD path. The OS already saved r3-r5.
    __asm__ volatile (
        "mfdsisr 5\n\t"
        "rlwinm. 5,5,10,31,31\n\t"
        "beq NotDvdDsi\n\t"
        "stw 0,0(4)\n\t"
        "stw 1,4(4)\n\t"
        "stw 2,8(4)\n\t"
        "stmw 6,24(4)\n\t"
        SAVE_GQR(1, 424)
        SAVE_GQR(2, 428)
        SAVE_GQR(3, 432)
        SAVE_GQR(4, 436)
        SAVE_GQR(5, 440)
        SAVE_GQR(6, 444)
        SAVE_GQR(7, 448)
        "mfdsisr 5\n\t"
        "mfdar 6\n\t"
        "b DSIHandler\n"
        // Other storage exceptions continue through the SN debugger entry.
        "NotDvdDsi:\n\t"
        "lwz 3,128(4)\n\t"
        "mtcr 3\n\t"
        "lwz 3,132(4)\n\t"
        "mtlr 3\n\t"
        "lwz 3,136(4)\n\t"
        "mtctr 3\n\t"
        "lwz 3,140(4)\n\t"
        "mtxer 3\n\t"
        "lwz 3,408(4)\n\t"
        "mtsrr0 3\n\t"
        "lwz 3,412(4)\n\t"
        "mtsrr1 3\n\t"
        "lwz 3,12(4)\n\t"
        "lwz 5,20(4)\n\t"
        "lwz 4,16(4)\n\t"
        "b DSIentry");
    // Neither branch falls through. The original retains this unreachable call.
    DSIHandler(0, 0, 0, 0);
}
