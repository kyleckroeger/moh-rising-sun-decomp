// AI-assisted adaptation of Cuyler36/dolsocketlibrary. See docs/Network.md.
#include <dolphin/ip.h>
#include <dolphin/ip/IPArp.h>
#include <dolphin/private/ip.h>

extern IFDatagram* Sending;
extern IFQueue SendQueue;
extern BOOL Reset;

static BOOL OnReset(BOOL final) {
    Reset = TRUE;
    if (final) {
        return TRUE;
    }

    if (UDPOnReset(final) && TCPOnReset(final)) {
        if (Sending || !IFIsEmptyQueue(&SendQueue)) {
            return FALSE;
        }
        return TRUE;
    }
    return FALSE;
}
