// AI-assisted GR8E69 reconstruction. See docs/research/frontend-popup-display.md.
#include "Objectives.h"
#include "FEngObjects.h"
#include "FEColor.h"
#include <stdio.h>

void UpdateObjectBaseKeyColor(FEObject *object, FEColor &color) {
    FEColor hidden(color);
    hidden.a = 0;
    object->FindScript(FEHashUpper("Display"))->FindTrack(FEKeyTrackIndex0)->SetKeyValueAt(-1, color);
    object->FindScript(FEHashUpper("Hide"))->FindTrack(FEKeyTrackIndex0)->SetKeyValueAt(-1, hidden);
}

static inline void RunScript(FEObject *object, const char *name) {
    FEScript *script = object->FindScript(FEHashUpper(name));
    if (script) object->SetScript(script, false);
}

void CPlayerObjectives::UpdateUI(FEPackage *package) {
    char label[64];
    if (field_d0) {
        FEObject *choreo = package->FindObjectByName("Objectives choreo");
        if (choreo) {
            RunScript(choreo, "Init");
            field_d0 = 0;
        }
    }
    int row = 1;
    for (unsigned int i = 0; i < 10; ++i) {
        if (!objectives[i].shown) continue;
        FEColor color;
        if (objectives[i].bonus) {
            color.r = 32;
            color.g = 255;
            color.b = 32;
            color.a = 255;
        } else {
            color.r = 255;
            color.g = 255;
            color.b = 255;
            color.a = 255;
        }
        sprintf(label, "Objective string %d", row);
        FEStringObject *text = (FEStringObject *)package->FindObjectByName(label);
        if (text) {
            text->text = objectives[i].prompt;
            text->flags |= 0x00400000;
            UpdateObjectBaseKeyColor(text, color);
            RunScript(text, "Display");
        }
        sprintf(label, "Objective checkedbox %d", row);
        FEObject *checked = package->FindObjectByName(label);
        if (checked) {
            UpdateObjectBaseKeyColor(checked, color);
            FEScript *script;
            if (objectives[i].completed) script = checked->FindScript(FEHashUpper("Display"));
            else script = checked->FindScript(FEHashUpper("Hide"));
            if (script) checked->SetScript(script, false);
        }
        sprintf(label, "Objective clearbox %d", row);
        FEObject *clear = package->FindObjectByName(label);
        if (clear) {
            UpdateObjectBaseKeyColor(clear, color);
            FEScript *script;
            if (objectives[i].completed) script = clear->FindScript(FEHashUpper("Hide"));
            else script = clear->FindScript(FEHashUpper("Display"));
            if (script) clear->SetScript(script, false);
        }
        ++row;
    }
}
