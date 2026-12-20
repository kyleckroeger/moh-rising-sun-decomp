// AI-assisted GR8E69 reconstruction. See docs/research/ea-audio-service.md.
#include "SoundBankAsync.h"

extern "C" {
void SNDSYS_entercritical();
void SNDSYS_leavecritical();
void FILESYS_priorityop(int, int);
}

extern "C" void SNDBANK_asyncpriority(int priority) {
    int ops[6];
    int i;
    SNDSYS_entercritical();
    if (sndbas.load) {
        ops[0] = sndbas.load->openOp;
        ops[5] = sndbas.load->closeOp;
        int next = sndbas.load->issued % 4 + 1;
        for (i = 1; i <= 4; i++, next++) {
            if (next >= 4)
                next = 0;
            SndBankReadView* read = &sndbas.load->reads[next];
            if (read->state == 1)
                ops[i] = read->op;
            else
                ops[i] = 0;
        }
        if (priority > sndbas.priority) {
            for (i = 0; i < 6; ++i)
                if (ops[i])
                    FILESYS_priorityop(ops[i], priority);
        } else {
            for (i = 5; i >= 0; --i)
                if (ops[i])
                    FILESYS_priorityop(ops[i], priority);
        }
    }
    sndbas.priority = priority;
    SNDSYS_leavecritical();
}
