// AI-assisted GR8E69 reconstruction; see docs/research/feng-lifecycle.md.
#include "FEngine.h"
#include "Shell.h"
// Inferred inline helper: gives a package the port its command's mask stands for.
static inline void SetPort(FEPackage *package, unsigned long mask) {
    unsigned long port = mask >> 1;
    if (port == 4 || port == 2 || port == 1 || port == 0) {
        if (port == 4) port = 3;
        package->groupId = g_inputMgr.GetPortNum(port);
    }
}
void FEngine::ProcessPackageCommands() {
    FEPackage *previous = 0;
    const FEPackage *parent = 0;
    FEPackageCommand *command;
    while ((command = (FEPackageCommand *)commandQueue.RemHead()) != 0) {
        FEPackage *source = command->package;
        int priority = source ? source->priority : -1;
        if ((command->type & 1) && priority >= 0) {
            if (!(command->type & 2)) {
                ((FEPackageList *)&packages)->ReplaceParentLinks(source, source->parent);
            } else {
                previous = source;
                parent = previous->parent;
            }
            if (command->package->parent) ((FEPackage *)command->package->parent)->controlMask |= command->mask;
            UnloadPackage(command->package);
            --priority;
        }
        if (command->type & 2) {
            FEPackage *pushed = PushPackage(command->name, priority + 1, command->mask);
            if (pushed && (command->type & 1) == 0 && priority >= 0) {
                pushed->parent = command->package;
                command->package->controlMask &= ~command->mask;
                SetPort(pushed, command->mask);
            } else if (command->type & 1) {
                pushed->parent = parent;
                ((FEPackageList *)&packages)->ReplaceParentLinks(previous, pushed);
                SetPort(pushed, command->mask);
            }
        }
        if (command->type & 4) {
            FEPackage *from = command->package, *to = (FEPackage *)from->parent;
            if (to) {
                unsigned long transfer = from->controlMask & command->mask;
                from->controlMask &= ~transfer; to->controlMask |= transfer;
                QueueMessage(0x334c5493, 0, to, (FEObject *)-4, command->mask);
            }
        }
        if (command->type & 8) {
            FEList &list = packages;
            FEPackage *to;
            for (to = (FEPackage *)list.head; to; to = (FEPackage *)to->next)
                if (to->parent == command->package) break;
            if (to) {
                FEPackage *from = command->package;
                unsigned long transfer = from->controlMask & command->mask;
                from->controlMask &= ~transfer; to->controlMask |= transfer;
                QueueMessage(0x334c5493, 0, to, (FEObject *)-4, command->mask);
            }
        }
        delete command;
    }
}
