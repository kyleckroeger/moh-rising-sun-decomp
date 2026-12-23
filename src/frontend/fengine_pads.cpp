// AI-assisted GR8E69 reconstruction; see docs/research/feng-lifecycle.md.
#include "FEngine.h"
#include "FEJoyPad.h"
#include "FEMessageResponse.h"
#include "FEngMemory.h"
extern unsigned long PadButtonHash[], PadReleasedHash[], PadButtonHeldHash[], FEDirection_Message[];
// Four-byte records observed in the private ImpulseDir table.
struct FEImpulseDirection { unsigned char first, second; unsigned short direction; };
extern FEImpulseDirection ImpulseDir[];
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
