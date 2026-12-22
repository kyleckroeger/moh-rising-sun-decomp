// AI-assisted GR8E69 reconstruction; see docs/research/feng-lifecycle.md.
#include "FEngine.h"
#include "FEJoyPad.h"
#include "ShellManager.h"
// Inferred inline helper.
static inline FEMinNode *Head(const FEMinList &list) { return list.head; }
void FEngine::Update(long elapsed) {
    if (debugMessages) game->DebugMessageBeginUpdate();
    FEList &list = packages;
    if (executing && resetRequested) {
        consumedDirections = 0;
        if (unknown_c) {
            FEMouseInfo info;
            game->GetMouseInfo(info);
            mouse.Update(info, elapsed);
        }
        unsigned char pad;
        for (pad = 0; pad < (unsigned long)joyPadCount; ++pad)
            if ((activeMask >> pad) & 1) joyPads[pad].Update(game->GetJoyPadMask(pad), elapsed);
        StartCheckMovieDemoScreen();
        for (FEPackage *package = (FEPackage *)list.head; package; package = (FEPackage *)package->next) {
            CheckMovieDemoScreen(package->name);
            ProcessPadsForPackage(package);
            if (unknown_c) ProcessMouseForPackage(package);
        }
        for (unsigned long i = 0, mask = 1; i < 19; ++i, mask <<= 1) {
            if (consumedDirections & mask)
                for (pad = 0; pad < (unsigned long)joyPadCount; ++pad)
                    joyPads[pad].DecrementHold(mask, repeatAmounts[i]);
            repeatAmounts[i] = 0;
        }
        unknown_40 = unknown_44;
    }
    if (executing) {
        // Time passes in steps of at most 20.
        long remaining = elapsed;
        do {
            long step = remaining;
            if (step > 20) step = 20;
            if (unknown_5264) FEPackage::uHoldDirtyFlags = 0;
            else FEPackage::uHoldDirtyFlags = 0xffffffff;
            long left = remaining - step;
            FEPackage *package = (FEPackage *)list.head;
            while (package) {
                FEPackage *next = (FEPackage *)package->next;
                package->Update(this, step);
                package = next;
            }
            ProcessMessageQueue();
            ProcessPackageCommands();
            if (Head(messageQueue)) ProcessMessageQueue();
            unknown_5264 = 0;
            remaining = left;
        } while (remaining);
    } else {
        for (FEPackage *package = (FEPackage *)list.head; package; package = (FEPackage *)package->next)
            package->Update(this, elapsed);
    }
    if (debugMessages) game->DebugMessageEndUpdate();
}
