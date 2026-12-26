// FEngine.cpp: FEng's root object. It loads and unloads packages, turns pad and mouse input into messages, queues and
// dispatches those, and renders. See docs/Frontend.md, docs/research/feng-packages.md and
// docs/research/feng-lifecycle.md.
#include "FEListBox.h"
#include "FEGroup.h"
#include "FECodeListBox.h"
#include "FEPackageReader.h"
#include "FEngine.h"
#include "ShellManager.h"
#include "FEJoyPad.h"
#include "FEMessageResponse.h"
#include "FEngMemory.h"
#include "FEScript.h"
#include "Shell.h"
#include <string.h>

unsigned long FEngine::SysGUID = 1;

// The pad directions that make each of the eight impulses, with 255 for no second one, and the button map's direction.
struct FEImpulseDirection {
    unsigned char first, second;
    unsigned short direction;
};
static FEImpulseDirection ImpulseDir[8] = {
    { 0, 2, 7 }, { 0, 3, 1 }, { 1, 2, 5 }, { 1, 3, 3 }, { 0, 255, 0 }, { 2, 255, 6 }, { 1, 255, 4 }, { 3, 255, 2 },
};

// Hashes of the messages for the 19 pad inputs; the first four are the directions. The table names are symbols, and the
// message names are inferred: each hashes to its value.
static unsigned long PadButtonHash[19] = {
    0, 0, 0, 0,
    0x406415e3, // Pad_Accept
    0x911ab364, // Pad_Back
    0xb5af2461, // Pad_Start
    0x5073ef13, // Pad_LTrigger
    0xd9feec59, // Pad_RTrigger
    0xc519bfbf, 0xc519bfc0, 0xc519bfc1, 0xc519bfc2, 0xc519bfc3, // Pad_Button0 to Pad_Button9
    0xc519bfc4, 0xc519bfc5, 0xc519bfc6, 0xc519bfc7, 0xc519bfc8,
};
static unsigned long PadButtonHeldHash[2] = {
    0x447315af, // Pad_LTrigger_Held
    0x20ad4eb5, // Pad_RTrigger_Held
};
static unsigned long PadReleasedHash[19] = {
    0, 0, 0, 0,
    0xc12e9e27, // Pad_Accept_Released
    0xc2f8fcc8, // Pad_Back_Released
    0xebfcda65, // Pad_Start_Released
    0x091dcd57, // Pad_LTrigger_Released
    0x7a39195d, // Pad_RTrigger_Released
    0xd4671f83, 0xd871b0a4, 0xdc7c41c5, 0xe086d2e6, 0xe4916407, // Pad_Button0_Released to Pad_Button9_Released
    0xe89bf528, 0xeca68649, 0xf0b1176a, 0xf4bba88b, 0xf8c639ac,
};

FEngine::FEngine() {
    executing = 1;
    resetRequested = 1;
    unknown_5264 = 0;
    joyPadCount = 0;
    activeMask = 0;
    joyPads = 0;
    unknown_44 = 0;
    unknown_40 = 0;
    unknown_e4 = 0;
    unknown_c = 0;
    debugMessages = 0;
    unknown_10 = 1;
    unknown_14 = 1;
    memset(unknown_98, 0, 76);
    markerCount = 0;
    memset(markers, 0, 4096);
    lastButtonIndex = 0;
    memset(lastButtons, 0, 256);
    typeLib.Startup();
    lastAcceptPad = 0;
}
FEngine::~FEngine() { ReleaseAll(); }

// Inferred inline helper.
static inline void Purge(FEMinList &list) {
    FEMinNode *node = list.RemHead();
    while (node) {
        delete node;
        node = list.RemHead();
    }
}
void FEngine::ReleaseAll() {
    FEPackageList &list = (FEPackageList &)packages;
    while (true) {
        FEPackage *package = (FEPackage *)list.head;
        if (package) {
            package->Shutdown(game);
            list.RemovePackage(package);
            delete package;
        } else break;
    }
    Purge(idlePackages);
    Purge(libraries);
    Purge(messageQueue);
    if (joyPads) delete[] joyPads;
    joyPads = 0;
    joyPadCount = 0;
    unknown_5264 = 0;
    unknown_44 = 0;
    unknown_40 = 0;
    markerCount = 0;
    memset(markers, 0, sizeof(markers));
    lastButtonIndex = 0;
    memset(lastButtons, 0, sizeof(lastButtons));
    Purge(typeLib.types);
}

void FEngine::SetNumJoyPads(unsigned char count) {
    if (count != joyPadCount) {
        if (joyPads) delete[] joyPads;
        if (count) joyPads = new ("source/FEngine/FEngine.cpp:160") FEJoyPad[count];
        joyPadCount = count;
        memset(joyPadState, 0, 76);
        activeMask = 0;
        for (int i = 0; i < count; i++) activeMask |= 1 << i;
    }
}

void FEngine::ResetJoyPad() {
    int zero = 0;
    joyPadCount = zero;
    memset(joyPadState, 0, 76);
    activeMask = zero;
}
unsigned long FEngine::GetCombinedJoyPadActiveMask() const {
    unsigned long mask = activeMask;
    for (FEPackage *p = (FEPackage *)packages.head; p; p = (FEPackage *)p->next) {
        unsigned short control = p->controlMask;
        if (control) mask &= control;
    }
    if (!mask) mask = activeMask;
    return mask;
}
void FEngine::SetExecution(bool execute) {
    executing = execute;
    for (FEPackage *p = (FEPackage *)packages.head; p; p = (FEPackage *)p->next) p->executing = executing;
}

FEPackage *FEngine::LoadPackage(const void *data, bool isLibrary) {
    FEPackageReader reader;
    FEPackage *package = reader.Load(data, game, this, unknown_10, unknown_14, isLibrary);
    if (!package) return 0;
    return package;
}
int FEngine::UnloadPackage(FEPackage *package) {
    for (FEPackage *current = (FEPackage *)packages.head; current; current = (FEPackage *)current->next) {
        if (package == current) {
            int canDelete = game ? game->PackageWillUnload(current) : 1;
            ((FEPackageList *)&packages)->RemovePackage(package);
            FEMinNode *next;
            FEMinList *queue = &commandQueue;
            for (FEPackageCommand *command = (FEPackageCommand *)queue->head; command; command = (FEPackageCommand *)next) {
                next = command->next;
                if (command->package == package) {
                    commandQueue.RemNode(command);
                    delete command;
                }
            }
            if (current->unknown_18) {
                AddToIdleList(package);
            } else {
                for (FENode *node = (FENode *)current->referencedPackages.head; node; node = (FENode *)node->next) {
                    FEPackage *library = FindLibraryPackage(node->hash);
                    if (library) {
                        long references = library->priority - 1;
                        if (references <= 0) UnloadLibraryPackage(library);
                        else library->priority = references;
                    }
                }
                current->Shutdown(game);
                if (canDelete) delete current;
            }
            return 1;
        }
    }
    return 0;
}

void FEngine::UnloadLibraryPackage(FEPackage *package) {
    if (game->UnloadUnreferencedLibrary(package)) {
        RemoveFromLibraryList(package);
        int release = game ? game->PackageWillUnload(package) : 1;
        package->Shutdown(game);
        if (release && package) delete package;
    }
}

FEPackage *FEngine::PushPackage(const char *name, unsigned char priority, unsigned long mask) {
    FEPackage *package = FindIdlePackage(name);
    if (!package) {
        signed char count = strlen(name);
        const char *base = name + count - 1;
        while (*base != '/' && *base != '\\' && count > 0) { --base; --count; }
        if (count) ++base;
        package = FindIdlePackage(base);
    }
    if (package) {
        PackageInitStateCB callback;
        package->unknown_18 = 1;
        package->ForAllObjects(callback);
        idlePackages.RemNode(package);
    } else {
        unsigned char *allocation;
        bool release;
        int data = game->GetPackageData(name, &allocation, release);
        if (!data) return 0;
        package = LoadPackage((const void *)data, false);
        if (game->LocalizePackage(package) < 0) return 0;
        if (release && allocation) delete[] allocation;
        if (!package) return 0;
    }
    package->controlMask = mask; package->priority = priority; package->executing = executing;
    if (game) game->PackageWasLoaded(package);
    ((FEPackageList *)&packages)->AddPackage(package);
    return package;
}

void FEngine::AddToIdleList(FEPackage *package) { idlePackages.AddTail(package); }
FEPackage *FEngine::FindIdlePackage(const char *name) const { return (FEPackage *)idlePackages.FindNode(name); }
FEPackage *FEngine::GetFirstLibrary() const { return (FEPackage *)libraries.head; }
void FEngine::AddToLibraryList(FEPackage *package) { libraries.AddTail(package); }
void FEngine::RemoveFromLibraryList(FEPackage *package) { libraries.RemNode(package); }
FEPackage *FEngine::FindLibraryPackage(unsigned long hash) const {
    for (FEPackage *p = GetFirstLibrary(); p; p = (FEPackage *)p->next) {
        if (FEHashUpper(p->fileName + 2) == hash) return p;
    }
    return 0;
}
FEObject *FEngine::FindObject(unsigned long hash, const char *packageName) const {
    FEPackage *p;
    if (packageName) {
        p = (FEPackage *)packages.FindNode(packageName);
        if (p) return p->FindObjectByHash(hash);
    } else {
        for (p = (FEPackage *)packages.head; p; p = (FEPackage *)p->next) {
            FEObject *object = p->FindObjectByHash(hash);
            if (object) return object;
        }
    }
    return 0;
}
FEObject *FEngine::FindObject(const char *name, const char *packageName) const { return FindObject(FEHashUpper(name), packageName); }
void FEngine::StartCheckMovieDemoScreen() { checkMovieDemoScreen = 0; }

void FEngine::CheckMovieDemoScreen(char *name) {
    if (strcmp(name, "Single_Multiplayer_selection.fng") == 0) checkMovieDemoScreen = 1;
    if (strcmp(name, "MainMenu.fng") == 0) checkMovieDemoScreen = 1;
}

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

// Inferred macro: HeldFor is called again when it gives the longer time.
#define Longer(a, b) ((a) > (b) ? (a) : (b))
// Inferred inline helper.
static inline bool IsActive(const FEJoyPad &pad) { return (pad.previous | pad.current) != 0; }
void FEngine::ProcessPadsForPackage(FEPackage *package) {
    unsigned long control = package->controlMask;
    unsigned long active = control & activeMask;
    if (!active) return;
    bool any = false;
    for (unsigned char pad = 0; pad < (unsigned long)joyPadCount; ++pad)
        if (active & (1 << pad)) any |= IsActive(joyPads[pad]);
    if (!any) return;
    unsigned long held[19];
    unsigned char heldBy[19], pressedBy[19], releasedBy[19];
    FEClearMemory(held, sizeof(held));
    FEClearMemory(heldBy, sizeof(heldBy));
    FEClearMemory(pressedBy, sizeof(pressedBy));
    FEClearMemory(releasedBy, sizeof(releasedBy));
    unsigned long i, bit;
    unsigned long pressed, holding, released;
    for (i = 4; i < 19 && resetRequested; ++i) {
        bit = 1 << i;
        pressed = 0;
        holding = 0;
        released = 0;
        for (unsigned char pad = 0; pad < (unsigned long)joyPadCount; ++pad) {
            if (active & (1 << pad)) {
                if (joyPads[pad].WasPressed(bit)) {
                    pressed |= bit;
                    pressedBy[i] |= 1 << pad;
                }
                if (joyPads[pad].WasReleased(bit)) {
                    released |= bit;
                    releasedBy[i] |= 1 << pad;
                }
                if (joyPads[pad].WasHeld(bit)) {
                    holding |= bit;
                    held[i] = Longer(held[i], joyPads[pad].HeldFor(bit));
                    heldBy[i] |= 1 << pad;
                }
            }
        }
        if (i == 4 && package->unknown_20) {
            for (unsigned char pad = 0; pad < (unsigned long)joyPadCount; ++pad) {
                if (active & (1 << pad)) {
                    if (joyPads[pad].WasPressed(0x40)) {
                        pressed |= bit;
                        pressedBy[i] |= 1 << pad;
                    }
                    if (joyPads[pad].WasReleased(0x40)) {
                        released |= bit;
                        releasedBy[i] |= 1 << pad;
                    }
                    if (joyPads[pad].WasHeld(0x40)) {
                        holding |= bit;
                        held[i] = Longer(held[i], joyPads[pad].HeldFor(0x40));
                        heldBy[i] |= 1 << pad;
                    }
                }
            }
        }
        if (holding | released | pressed) {
            FEObject *current = package->currentButton;
            switch (i) {
            case 4:
                if (pressed & 0x10) {
                    pressedObjects[4] = current;
                    if (current && current->FindResponse(0xc407210)) {
                        QueueMessage(0xc407210, 0, package, package->currentButton, pressedBy[4]);
                        QueueMessage(0xc407210, package->currentButton, package, (FEObject *)-5, pressedBy[4]);
                    } else if (package->FindResponse(0x406415e3)) {
                        QueueMessage(0x406415e3, 0, package, (FEObject *)-3, pressedBy[4]);
                        QueueMessage(0x406415e3, 0, package, (FEObject *)-5, pressedBy[4]);
                    }
                    lastAcceptPad = pressedBy[4] >> 1;
                    if (lastAcceptPad == 4) lastAcceptPad = 3;
                }
                break;
            case 7:
            case 8:
                if (holding & bit) {
                    unsigned long message = PadButtonHeldHash[i - 7];
                    unsigned char ports = pressedBy[i];
                    if (current && current->FindResponse(message)) {
                        QueueMessage(message, 0, package, current, ports);
                        QueueMessage(message, current, package, (FEObject *)-5, ports);
                    } else if (package->FindResponse(message)) {
                        QueueMessage(message, 0, package, (FEObject *)-3, ports);
                        QueueMessage(message, 0, package, (FEObject *)-5, ports);
                    }
                }
            // Falls through.
            case 5: case 6: case 9: case 10: case 11: case 12: case 13:
            case 14: case 15: case 16: case 17: case 18:
                if (pressed & bit) {
                    pressedObjects[i] = current;
                    unsigned long message = PadButtonHash[i];
                    unsigned char ports = pressedBy[i];
                    if (current && current->FindResponse(message)) {
                        QueueMessage(message, 0, package, current, ports);
                        QueueMessage(message, current, package, (FEObject *)-5, ports);
                    } else if (package->FindResponse(message)) {
                        QueueMessage(message, 0, package, (FEObject *)-3, ports);
                        QueueMessage(message, 0, package, (FEObject *)-5, ports);
                    }
                }
                break;
            }
            if (released & bit) {
                unsigned long message = PadReleasedHash[i];
                unsigned char ports = releasedBy[i];
                if (pressedObjects[i] == current && current) {
                    pressedObjects[i] = 0;
                    if (i == 4) message = 0x936a6a7f;
                    if (current->FindResponse(message)) {
                        QueueMessage(message, 0, package, current, ports);
                        QueueMessage(message, current, package, (FEObject *)-5, ports);
                    }
                }
                // The original reads the byte again here.
                ports = releasedBy[i];
                if (package->FindResponse(message)) {
                    QueueMessage(message, 0, package, (FEObject *)-3, ports);
                    QueueMessage(message, 0, package, (FEObject *)-5, ports);
                }
            }
            if (messageQueue.count) ProcessMessageQueue();
        }
    }
    pressed = 0;
    released = 0;
    for (i = 0; i < 4 && resetRequested; ++i) {
        bit = 1 << i;
        for (unsigned char pad = 0; pad < (unsigned long)joyPadCount; ++pad) {
            if (active & (1 << pad)) {
                if (joyPads[pad].WasPressed(bit)) {
                    pressed |= bit;
                    pressedBy[i] |= 1 << pad;
                }
                // The original asks for releases here too, though nothing below reads them.
                if (joyPads[pad].WasReleased(bit)) released |= bit;
                if (joyPads[pad].WasHeld(bit)) {
                    held[i] = Longer(held[i], joyPads[pad].HeldFor(bit));
                    heldBy[i] |= 1 << pad;
                }
            }
        }
    }
    for (i = 0; i < 8 && resetRequested; ++i) {
        FEObject *current = package->currentButton;
        unsigned long duration, down, ports;
        if (ImpulseDir[i].second != 255) {
            duration = held[ImpulseDir[i].second];
            if (duration > held[ImpulseDir[i].first]) duration = held[ImpulseDir[i].first];
            down = (pressed >> ImpulseDir[i].first) & (pressed >> ImpulseDir[i].second) & 1;
            ports = pressedBy[ImpulseDir[i].first] & pressedBy[ImpulseDir[i].second];
            ports |= heldBy[ImpulseDir[i].first] & heldBy[ImpulseDir[i].second];
        } else {
            duration = held[ImpulseDir[i].first];
            down = (pressed >> ImpulseDir[i].first) & 1;
            ports = pressedBy[ImpulseDir[i].first];
            ports |= heldBy[ImpulseDir[i].first];
        }
        unsigned long bit = 1 << i;
        unsigned long delay = 320;
        if (unknown_40 & bit) delay = 120;
        if (duration >= delay || (down && !duration)) {
            if (duration) unknown_44 |= bit;
            repeatAmounts[ImpulseDir[i].first] = delay;
            if (ImpulseDir[i].second != 255) repeatAmounts[ImpulseDir[i].second] = delay;
            if (ImpulseDir[i].second != 255) {
                held[ImpulseDir[i].first] = 0;
                held[ImpulseDir[i].second] = 0;
                consumedDirections |= (1 << ImpulseDir[i].first) | (1 << ImpulseDir[i].second);
            } else {
                held[ImpulseDir[i].first] = 0;
                consumedDirections |= 1 << ImpulseDir[i].first;
            }
            if (current) {
                FEObject *next = 0;
                unsigned long message = FEDirection_Message[ImpulseDir[i].direction];
                FEMessageResponse *response = current->FindResponse(message);
                if (response) {
                    QueueMessage(message, 0, package, current, ports);
                    if (!(current->flags & 0x80000) && response->FindResponse(0x104) == -1)
                        next = package->buttonMap.GetButtonFrom(current, ImpulseDir[i].direction, game, (FEButtonWrapMode)unknown_e4);
                } else {
                    if (!(current->flags & 0x80000))
                        next = package->buttonMap.GetButtonFrom(current, ImpulseDir[i].direction, game, (FEButtonWrapMode)unknown_e4);
                    QueueMessage(message, 0, package, (FEObject *)-3, ports);
                }
                QueueMessage(message, current, package, (FEObject *)-5, ports);
                if (next) {
                    for (i = 4; i < 19; ++i) {
                        if (pressedObjects[i] && current) {
                            pressedObjects[i] = 0;
                            unsigned long message = PadReleasedHash[i];
                            unsigned char ports = releasedBy[i];
                            if (i == 4) message = 0x936a6a7f;
                            if (current->FindResponse(message)) {
                                QueueMessage(message, 0, package, current, ports);
                                QueueMessage(message, current, package, (FEObject *)-5, ports);
                            }
                        }
                    }
                    package->SetCurrentButton(this, next, true);
                }
            } else {
                unsigned long message = FEDirection_Message[ImpulseDir[i].direction];
                if (package->FindResponse(message)) {
                    QueueMessage(message, 0, package, (FEObject *)-3, ports);
                    QueueMessage(message, 0, package, (FEObject *)-5, ports);
                }
            }
            break;
        } else if (!duration) {
            unknown_44 &= ~bit;
        }
        if (messageQueue.count) ProcessMessageQueue();
    }
}

// Inferred inline accessors.
static inline float MouseX(const FEMouse &mouse) { return mouse.x; }
static inline float MouseY(const FEMouse &mouse) { return mouse.y; }
static inline long MouseMoved(const FEMouse &mouse) { return mouse.moved; }
static inline FEObject *ButtonAt(const FEPackage *package, unsigned long i) { return package->buttonMap.buttons[i]; }
void FEngine::ProcessMouseForPackage(FEPackage *package) {
    if ((package->controlMask & 1) && resetRequested) {
        // The held times are kept here and never read.
        unsigned long held[2];
        memset(held, 0, sizeof(held));
        float x = MouseX(mouse), y = MouseY(mouse);
        unsigned long i;
        for (i = 0; i < 2 && resetRequested; ++i) {
            unsigned short mask = 1 << i;
            unsigned short released = 0, pressed = 0;
            if (mouse.WasPressed(mask)) pressed |= mask;
            if (mouse.WasReleased(mask)) released |= mask;
            if (mouse.WasHeld(mask)) held[i] = mouse.HeldFor(mask);
            FEObject *current = package->currentButton;
            if (pressed & mask) {
                switch (i) {
                case 0:
                    pressedObjects[4] = current;
                    if (current && current->FindResponse(0xc407210) && game->DoesPointTouchObject(x, y, current) == 1) {
                        QueueMessage(0xc407210, 0, package, package->currentButton, 1);
                        QueueMessage(0xc407210, package->currentButton, package, (FEObject *)-5, 1);
                    } else if (package->FindResponse(0x406415e3)) {
                        QueueMessage(0x406415e3, 0, package, (FEObject *)-3, 1);
                        QueueMessage(0x406415e3, 0, package, (FEObject *)-5, 1);
                    }
                    break;
                case 1:
                    if (current && current->FindResponse(0x14dd0705) && game->DoesPointTouchObject(x, y, current) == 1) {
                        QueueMessage(0x14dd0705, 0, package, current, 1);
                        QueueMessage(0x14dd0705, current, package, (FEObject *)-5, 1);
                    } else if (package->FindResponse(0x14dd0705)) {
                        QueueMessage(0x14dd0705, 0, package, (FEObject *)-3, 1);
                        QueueMessage(0x14dd0705, 0, package, (FEObject *)-5, 1);
                    }
                    break;
                }
            }
            if ((released & mask) && i == 0) {
                if (pressedObjects[4] == current && current) {
                    pressedObjects[4] = 0;
                    if (current->FindResponse(0x936a6a7f)) {
                        QueueMessage(0x936a6a7f, 0, package, current, 1);
                        QueueMessage(0x936a6a7f, current, package, (FEObject *)-5, 1);
                    }
                }
                if (package->FindResponse(0x936a6a7f)) {
                    QueueMessage(0x936a6a7f, 0, package, (FEObject *)-3, 1);
                    QueueMessage(0x936a6a7f, 0, package, (FEObject *)-5, 1);
                }
            }
            if (messageQueue.count) ProcessMessageQueue();
        }
        if (MouseMoved(mouse)) {
            FEObject *current = package->currentButton;
            FEObject *next = 0;
            if (current && game->DoesPointTouchObject(x, y, current) != 1) {
                unsigned long count = package->buttonMap.count;
                for (i = 0; i < count; ++i) {
                    FEObject *button = ButtonAt(package, i);
                    if (!(button->flags & 0x4000000) && game->DoesPointTouchObject(x, y, button)) {
                        next = button;
                        break;
                    }
                }
                if (next) {
                    for (i = 4; i < 19; ++i) {
                        if (pressedObjects[i]) {
                            pressedObjects[i] = 0;
                            unsigned long message = PadReleasedHash[i];
                            if (i == 4) message = 0x936a6a7f;
                            if (current && current->FindResponse(message)) {
                                QueueMessage(message, 0, package, current, 1);
                                QueueMessage(message, current, package, (FEObject *)-5, 1);
                            }
                        }
                    }
                    package->SetCurrentButton(this, next, true);
                }
            }
        }
    }
}

void FEngine::Render() {
    FEMatrix4 view, world;
    world.Identify();
    game->GetViewTransformation(&view);
    for (FEPackage *package = (FEPackage *)packages.head; package; package = (FEPackage *)package->next) {
        renderContextCount = 0;
        FEObjectSorter<1024> *list = &sorter;
        FEObjectListEntry *entries = sorter.entries;
        game->BeginPackageRendering(package);
        sorter.count = 0;
        for (FEObject *object = (FEObject *)package->objectList.head; object; object = (FEObject *)object->next) {
            if (object->type == 5) RenderGroup((FEGroup *)object, world, view, 0);
            else RenderObject(object, view, 0);
        }
        list->SortObjects();
        game->RenderObjectList(entries, sorter.count);
        game->EndPackageRendering(package);
    }
    unknown_5264 = executing;
}

void FEngine::RenderGroup(FEGroup *group, FEMatrix4 &parent, FEMatrix4 &viewMatrix, unsigned short parentContext) {
    FEObjData *data = (FEObjData *)group->data;
    FEMatrix4 local;
    FEMatrix4 world;
    FEMatrix4 combined;
    FEVector3 corner;
    FEVector3 offset;
    corner.x = corner.y = corner.z = 0.0f;
    offset.x = offset.y = offset.z = 0.0f;
    if (data->visible && (executing || (long)group->flags >= 0)) {
        data->rotation.GetMatrix(&local);
        const FEVector3 &pivot = data->pivot;
        offset.x = pivot.x;
        offset.y = pivot.y;
        offset.z = pivot.z;
        offset.x = -offset.x;
        offset.y = -offset.y;
        offset.z = -offset.z;
        FEMultMatrix(&corner, &local, &offset);
        local.m[3][0] = corner.x + data->pivot.x + data->position.x;
        local.m[3][1] = corner.y + data->pivot.y + data->position.y;
        local.m[3][2] = corner.z + data->pivot.z + data->position.z;
        FEMultMatrix(&world, &local, &parent);
        FEMultMatrix(&combined, &world, &viewMatrix);
        unsigned short context = ++renderContextCount;
        group->renderContext = parentContext;
        game->GenerateRenderContext(context, group);
        for (FEObject *child = (FEObject *)group->childList.head; child; child = (FEObject *)child->next) {
            if (child->type == 5) RenderGroup((FEGroup *)child, world, viewMatrix, context);
            else RenderObject(child, combined, context);
        }
    }
}

// Copy the corner through FEVector3's out-of-line assignment operator.
struct FECorner : FEVector3 {
    FECorner(const FEVector3 &other) { *(FEVector3 *)this = other; }
};

// FEMultMatrix writes the projected point into the beginning of this stack record.
// Its depth sort key has its own stack slot at +0x10. The record type is inferred.
struct FEProjection {
    FEVector3 point;
    union {
        float value;
        int bits;
    } depth __attribute__((aligned(8)));
};

void FEngine::RenderObject(FEObject *object, FEMatrix4 &view, unsigned short context) {
    FEObjData *data = (FEObjData *)object->data;
    if (data->visible) {
        FECorner corner(data->pivot);
        FEProjection projected;
        projected.point.x = projected.point.y = projected.point.z = 0.0f;
        corner += data->position;
        FEMultMatrix(&projected.point, &view, &corner);
        object->renderContext = context;
        if (!(projected.point.z <= 0.0f)) {
            projected.depth.value = projected.point.z;
            sorter.entries[sorter.count].object = object;
            sorter.entries[sorter.count].depthBits = projected.depth.bits;
            ++sorter.count;
        }
    }
}

void FEngine::QueueMessage(unsigned long message, FEObject *from, FEPackage *package, FEObject *to, unsigned long mask) {
    FEMessageNode *node = new ("source/FEngine/FEngine.cpp:1679") FEMessageNode;
    node->message = message;
    node->from = from;
    node->package = package;
    node->to = to;
    node->mask = mask;
    if (debugMessages) game->DebugMessageQueued(message, from, package, to, mask);
    messageQueue.AddTail(node);
}
void FEngine::SendMessageToGame(unsigned long message, FEObject *object, FEPackage *package, unsigned long mask) {
    game->NotificationMessage(message, object, mask, (unsigned long)package);
}
void FEngine::QueuePackageSwitch(const char *name, FEPackage *package) {
    FEPackageCommand *command = new ("source/FEngine/FEngine.cpp:1767") FEPackageCommand;
    command->package = package;
    command->mask = package->controlMask;
    command->type = 3;
    command->SetName(name);
    commandQueue.AddTail(command);
    if (package) package->controlMask = 0;
}
void FEngine::QueuePackagePush(const char *name, FEPackage *package, unsigned long mask) {
    FEPackageCommand *command = new ("source/FEngine/FEngine.cpp:1784") FEPackageCommand;
    command->package = package;
    command->mask = mask;
    command->type = 2;
    command->SetName(name);
    commandQueue.AddTail(command);
    if (package) package->controlMask &= ~mask;
}
void FEngine::QueuePackagePop(FEPackage *package) {
    FEPackageCommand *command = new ("source/FEngine/FEngine.cpp:1801") FEPackageCommand;
    command->package = package;
    command->mask = package->controlMask;
    command->type = 1;
    commandQueue.AddTail(command);
    package->controlMask = 0;
}
void FEngine::QueuePackageUserTransfer(FEPackage *package, bool give, unsigned long mask) {
    FEPackageCommand *command = new ("source/FEngine/FEngine.cpp:1819") FEPackageCommand;
    command->package = package;
    command->mask = package->controlMask & mask;
    command->type = give ? 8 : 4;
    commandQueue.AddTail(command);
}

void FEngine::ProcessMessageQueue() {
    FEMessageNode *node;
    for (node = (FEMessageNode *)messageQueue.RemHead(); node; node = (FEMessageNode *)messageQueue.RemHead()) {
        if (debugMessages) game->DebugMessageProcessed(node->message, node->to, node->from, node->package, node->mask);
        switch ((unsigned long)node->to) {
        case 0: {
            FEList *list = &packages;
            for (FEPackage *package = (FEPackage *)list->head; package; package = (FEPackage *)package->next) {
                ProcessGlobalMessage(package, node->message, node->mask);
                FEMsgTargetList *targets = package->GetMessageTargets(node->message);
                if (targets) {
                    unsigned long count = targets->count;
                    unsigned long message = node->message;
                    for (unsigned long i = 0; i < count; i++) ProcessObjectMessage(targets->targets[i], package, message, node->mask);
                }
            }
            break;
        }
        case (unsigned long)-1:
            game->NotificationMessage(node->message, node->from, node->mask, (unsigned long)node->package);
            break;
        case (unsigned long)-2: {
            FEList *list = &packages;
            for (FEPackage *package = (FEPackage *)list->head; package; package = (FEPackage *)package->next) {
                ProcessGlobalMessage(package, node->message, node->mask);
            }
            break;
        }
        case (unsigned long)-3:
            ProcessGlobalMessage(node->package, node->message, node->mask);
            break;
        case (unsigned long)-4: {
            FEList *list = &packages;
            FEPackage *package = (FEPackage *)list->head;
            while (package && package != node->package) package = (FEPackage *)package->next;
            if (package) {
                ProcessGlobalMessage(package, node->message, node->mask);
                FEMsgTargetList *targets = package->GetMessageTargets(node->message);
                if (targets) {
                    unsigned long count = targets->count;
                    unsigned long message = node->message;
                    for (unsigned long i = 0; i < count; i++) ProcessObjectMessage(targets->targets[i], package, message, node->mask);
                }
            }
            break;
        }
        case (unsigned long)-5:
            game->NotifySoundMessage(node->message, node->from, node->mask, (unsigned long)node->package);
            break;
        case (unsigned long)-6:
            switch (node->message) {
            case 0x5d4ce32d:
                resetRequested = 0;
                break;
            case 0x59bed120:
                resetRequested = 1;
                break;
            }
            break;
        default:
            ProcessObjectMessage(node->to, node->package, node->message, node->mask);
            break;
        }
        delete node;
    }
}

int FEngine::ProcessListBoxResponses(FEObject *object, FEPackage *, unsigned long message) {
    switch (message) {
    case 0xe10c4af9:
        ((FEListBox *)object)->ScrollSelection(-1, 0);
        return 1;
    case 0x030471ac:
        ((FEListBox *)object)->ScrollSelection(1, 0);
        return 1;
    case 0xfb814f13:
        ((FEListBox *)object)->ScrollSelection(0, -1);
        return 1;
    case 0xe10814a6:
        ((FEListBox *)object)->ScrollSelection(0, 1);
        return 1;
    }
    return 0;
}
int FEngine::ProcessCodeListBoxResponses(FEObject *object, FEPackage *, unsigned long message) {
    switch (message) {
    case 0xe10c4af9:
        ((FECodeListBox *)object)->ScrollSelection(-1, 0);
        return 1;
    case 0x030471ac:
        ((FECodeListBox *)object)->ScrollSelection(1, 0);
        return 1;
    case 0xfb814f13:
        ((FECodeListBox *)object)->ScrollSelection(0, -1);
        return 1;
    case 0xe10814a6:
        ((FECodeListBox *)object)->ScrollSelection(0, 1);
        return 1;
    }
    return 0;
}
void FEngine::ProcessObjectMessage(FEObject *object, FEPackage *package, unsigned long message, unsigned long mask) {
    if (object->type == 4 && ProcessListBoxResponses(object, package, message)) return;
    if (object->type == 6 && ProcessCodeListBoxResponses(object, package, message)) return;
    FEMessageResponse *response = object->FindResponse(message);
    if (response) ProcessResponses(response, object, package, mask);
}
void FEngine::ProcessGlobalMessage(FEPackage *package, unsigned long message, unsigned long mask) {
    FEMessageResponse *response = package->FindResponse(message);
    if (response) ProcessResponses(response, 0, package, mask);
}

void FEngine::ProcessResponses(FEMessageResponse *list, FEObject *object, FEPackage *package, unsigned long mask) {
    unsigned long count = list->count;
    for (unsigned long i = 0; i < count; ++i) {
        FEResponse &response = list->responses[i];
        switch (response.id) {
        case 0: {
            FEScript *script = object->FindScript((unsigned long)response.param);
            if (script) { object->SetCurrentScript(script); script->time = 0; }
            break;
        }
        case 1:
            if (response.value == -4 || response.value == -1)
                QueueMessage((unsigned long)response.param, object, package, (FEObject *)response.value, mask);
            else {
                FEObject *target = package->FindObjectByGUID(response.value);
                QueueMessage((unsigned long)response.param, object, package, target, mask);
            }
            break;
        case 2: QueueMessage((unsigned long)response.param, object, package, (FEObject *)-1, mask); break;
        case 3: QueueMessage((unsigned long)response.param, object, package, (FEObject *)-5, mask); break;
        case 0x100: {
            FEObject *target = (unsigned long)response.param ? package->FindObjectByGUID((unsigned long)response.param) : 0;
            if (target || !(unsigned long)response.param) package->SetCurrentButton(this, target, target != 0);
            break;
        }
        case 0x101: resetRequested = (unsigned long)response.param == 1; break;
        case 0x102:
            if (package->currentButton) RecordLastPackageButton(package->hash, package->currentButton->guid);
            else RecordLastPackageButton(package->hash, 0);
            break;
        case 0x103: {
            FEObject *target = 0;
            unsigned long guid = RecallLastPackageButton(package->hash);
            if (guid) target = package->FindObjectByGUID(guid);
            if (!target && (unsigned long)response.param) target = package->FindObjectByGUID((unsigned long)response.param);
            if (target || !(unsigned long)response.param) package->SetCurrentButton(this, target, target != 0);
            break;
        }
        case 0x104: break;
        case 0x105: QueuePackageUserTransfer(package, true, mask); break;
        case 0x106: QueuePackageUserTransfer(package, true, 255); break;
        case 0x107: QueuePackageUserTransfer(package, false, mask); break;
        case 0x108: QueuePackageUserTransfer(package, false, 255); break;
        case 0x200: QueuePackageSwitch(response.param, package); break;
        case 0x201: QueuePackagePush(response.param, package, package->controlMask); break;
        case 0x202:
            for (unsigned long bit = 0; bit < 8; ++bit)
                if (mask & (1 << bit)) QueuePackagePush(response.param, package, 1 << bit);
            break;
        case 0x204: QueuePackagePush(response.param, package, 0); break;
        case 0x203: QueuePackagePop(package); break;
        case 0x2c0: RecordPackageMarker(package->name); break;
        case 0x2c1: {
            char *name = RecallPackageMarker();
            if (name) QueuePackageSwitch(name, package);
            break;
        }
        case 0x2c2: ClearPackageMarkers(); break;
        case 0x300: if (object->currentScript->hash != (unsigned long)response.param) i = list->FindConditionBranchTarget(i); break;
        case 0x301: if (object->currentScript->hash == (unsigned long)response.param) i = list->FindConditionBranchTarget(i); break;
        case 0x500: i = list->FindConditionBranchTarget(i); break;
        case 0x501: break;
        }
    }
}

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

void FEngine::RecordLastPackageButton(unsigned long package, unsigned long button) {
    for (int i = 0; i < 32; i++) {
        if (lastButtons[i].package == package) lastButtons[i].package = 0;
    }
    lastButtons[lastButtonIndex].package = package;
    lastButtons[lastButtonIndex].button = button;
    lastButtonIndex = (lastButtonIndex + 1) % 32;
}
unsigned long FEngine::RecallLastPackageButton(unsigned long package) {
    for (int i = 0; i < 32; i++) {
        if (lastButtons[i].package == package) return lastButtons[i].button;
    }
    return 0;
}

int FEngine::RecordPackageMarker(const char *name) {
    if (markerCount == 16) return 0;
    FECopyName(markers[markerCount++], name);
    return 1;
}

char *FEngine::RecallPackageMarker() {
    if (markerCount == 0) return 0;
    return markers[--markerCount];
}

void FEngine::ClearPackageMarkers() {
    for (unsigned int i = 0; i < 16; i++) markers[i][0] = 0;
    markerCount = 0;
}
