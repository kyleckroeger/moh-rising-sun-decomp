// AI-assisted GR8E69 reconstruction; see docs/research/feng-lifecycle.md.
#include "FEngine.h"
#include "FEMessageResponse.h"
#include "ShellManager.h"
#include <string.h>
extern unsigned long PadReleasedHash[];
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
