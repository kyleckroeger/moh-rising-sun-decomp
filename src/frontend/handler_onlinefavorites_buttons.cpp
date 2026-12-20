// AI-assisted GR8E69 reconstruction. See docs/research/frontend-online-menus.md.
#include "PackageHandlers.h"
#include "handlers/FavoriteLabels.h"

extern unsigned long sADDBUTTON asm("sADDBUTTON.3348");
extern int sADDBUTTONGuard asm("_.tmp_3.3349");
extern unsigned long sREMOVEBUTTON asm("sREMOVEBUTTON.3350");
extern int sREMOVEBUTTONGuard asm("_.tmp_4.3351");

void HandlerOnlineFavorites::ToggleAddButton(bool enable, bool select) {
    if (!sADDBUTTONGuard) {
        unsigned long id = FEHashUpper(addLabel.name);
        sADDBUTTON = id;
        sADDBUTTONGuard = 1;
    }
    if (!sREMOVEBUTTONGuard) {
        sREMOVEBUTTON = FEHashUpper(removeLabel.name);
        sREMOVEBUTTONGuard = 1;
    }
    if (enable) {
        unsigned long add = sADDBUTTON;
        SetScript(package, add, "Idle");
        EnableButton(package, add);
        if (select) {
            FEObject *button = package->FindObjectByHash(add);
            if (button) package->SetCurrentButton(engine, button, true);
        }
    } else {
        if (select) {
            FEObject *button = package->FindObjectByHash(sREMOVEBUTTON);
            if (button) package->SetCurrentButton(engine, button, true);
        }
        unsigned long add = sADDBUTTON;
        SetScript(package, add, "Disabled");
        DisableButton(package, add);
    }
}

void HandlerOnlineFavorites::ToggleButton(unsigned long button, bool enable) {
    if (enable) {
        SetScript(package, button, "Idle");
        EnableButton(package, button);
    } else {
        SetScript(package, button, "Disabled");
        DisableButton(package, button);
    }
}
void HandlerOnlineFavorites::SetButton(unsigned long button) {
    FEObject *object = package->FindObjectByHash(button);
    if (object) {
        package->SetCurrentButton(engine, object, true);
    }
}
