// AI-assisted GR8E69 reconstruction. See docs/research/frontend-online-menus.md.
// AI-assisted reconstruction from GR8E69; see docs/research/frontend-popup-list.md.
#include "FEString.h"
#include "FESimpleImage.h"
#include "profile.h"
#include <map>
#include "PackageHandlers.h"
#include "Shell.h"
#include <string.h>
#include "ShellListBox.h"
#include "GameSettings.h"

HandlerOnlineFavorites::HandlerOnlineFavorites() {
    listBox = 0;
    unknown_54 = 0;
}
HandlerOnlineFavorites::~HandlerOnlineFavorites() {
    if (listBox) {
        delete listBox;
        listBox = 0;
    }
}

int HandlerOnlineFavorites::HandleEvent(unsigned int event, FEObject *, unsigned long) {
    static unsigned long sREMOVEBUTTON = FEHashUpper("FAV_BUTTON_REM_S");
    static unsigned long sEDITBUTTON = FEHashUpper("FAV_BUTTON_EDIT_S");
    static unsigned long sADDBUTTON = FEHashUpper("FAV_BUTTON_ADD");

    if (event == FEHashUpper("InitListBoxes")) {
        if (!listBox) listBox = new ListBox(engine);
        listBox->Clear();
        for (int i = 0; i < 16; ++i) {
            if (strlen(g_GameSettings.GetProfile(0)->names[i + 1])) {
                ListBox::Row *row = listBox->GetRowByIndex(i);
                if (!row) {
                    ListBox *list = listBox;
                    row = new ListBox::Row(1, i);
                    list->AddRow(row);
                }
                row->SetField(0, g_GameSettings.GetProfile(0)->names[i + 1]);
            }
        }
        if (listBox->GetNumRows() >= 16) {
            ToggleAddButton(false, true);
        } else {
            ToggleAddButton(true, true);
            if (listBox->GetNumRows() <= 0) {
                ToggleButton(sREMOVEBUTTON, false);
                ToggleButton(sEDITBUTTON, false);
            } else {
                ToggleButton(sREMOVEBUTTON, true);
                ToggleButton(sEDITBUTTON, true);
            }
        }
        listBox->SelectVisible(0);
    }
    if (event == FEHashUpper("UpdateList")) UpdateFavListBox();
    if (event == FEHashUpper("Scroll Down")) {
        listBox->ScrollDown();
        UpdateFavListBox();
    }
    if (event == FEHashUpper("Scroll Up")) {
        listBox->ScrollUp();
        UpdateFavListBox();
    }
    if (event == FEHashUpper("Apply String")) {
        if (unknown_54) {
            ListBox::Row *row = listBox->GetSelectedRow();
            if (row) {
                ShellManager *manager = &g_Shell;
                row->SetField(0, manager->keyboardString);
            }
            RemoveDuplicates();
            unknown_54 = 0;
        } else {
            char name[17];
            ShellManager *manager = &g_Shell;
            strncpy(name, manager->keyboardString, 17);
            if (strlen(name) && listBox->GetNumRows() < 16) {
                int id = listBox->GetNumRows() + 1;
                ListBox::Row *row = listBox->GetRowByIndex(id);
                if (!row) {
                    row = new ListBox::Row(1, id);
                    row->SetField(0, name);
                    if (listBox->AddRow(row)) listBox->SetSelectedRowById(id);
                } else {
                    row->SetField(0, name);
                    listBox->SetSelectedRowById(id);
                }
            }
            if (listBox->GetNumRows() > 0) {
                ToggleButton(sEDITBUTTON, true);
                ToggleButton(sREMOVEBUTTON, true);
            } else {
                ToggleButton(sEDITBUTTON, false);
                ToggleButton(sREMOVEBUTTON, false);
            }
            if (listBox->GetNumRows() >= 16) ToggleAddButton(false, true);
        }
    }
    if (event == FEHashUpper("Add Fav")) {
        g_Shell.SetKeyboardString("");
        g_Shell.keyboardAllowsEmpty = 1;
    }
    if (event == FEHashUpper("Remove Fav") && listBox->GetNumRows()) {
        ListBox::Row *row = listBox->GetSelectedRow();
        listBox->RemoveRow(row);
        delete row;
        ToggleAddButton(true, false);
        if (listBox->GetNumRows() <= 0) {
            ToggleButton(sREMOVEBUTTON, false);
            ToggleButton(sEDITBUTTON, false);
            SetButton(sADDBUTTON);
        }
    }
    if (event == FEHashUpper("Edit Fav")) {
        ListBox::Row *row = listBox->GetSelectedRow();
        if (row) g_Shell.SetKeyboardString(row->Field(0));
        g_Shell.keyboardAllowsEmpty = 1;
        unknown_54 = 1;
    }
    if (event == FEHashUpper("Exit Fav Screen")) {
        for (int i = 0; i < 16; ++i) {
            SPlayerProfile *profile = g_GameSettings.GetProfile(0);
            profile->favorites[i][0] = 0;
        }
        for (int i = 0; i < listBox->GetNumRows(); ++i) {
            ListBox::Row *row = listBox->GetRowByIndex(i);
            if (row) SetFavorite(row->Field(0));
        }
    }
    return 0;
}

void HandlerOnlineFavorites::UpdateFavListBox() {
    if (listBox) {
        listBox->Update();
    }
}
void HandlerOnlineFavorites::SetFavorite(const char *name) {
    for (int i = 0; i < 16; i++) {
        if (strcmp(g_GameSettings.GetProfile(0)->names[i + 1], name) == 0) {
            return;
        }
        if (strlen(g_GameSettings.GetProfile(0)->names[i + 1]) == 0) {
            strcpy(g_GameSettings.GetProfile(0)->names[i + 1], name);
            return;
        }
    }
}

void HandlerOnlineFavorites::RemoveDuplicates() {
    for (int i = 0; i < listBox->GetNumRows(); ++i) {
        ListBox::Row *row = listBox->GetRowByIndex(i);
        if (!row) continue;
        for (int j = i + 1; j < listBox->GetNumRows(); ++j) {
            ListBox::Row *other = listBox->GetRowByIndex(j);
            if (other && !strcmp(row->Field(0), other->Field(0))) {
                listBox->RemoveRow(other);
                delete other;
                --j;
            }
        }
    }
}

void HandlerOnlineFavorites::ToggleAddButton(bool enable, bool select) {
    static unsigned long sADDBUTTON = FEHashUpper("FAV_BUTTON_ADD");
    static unsigned long sREMOVEBUTTON = FEHashUpper("FAV_BUTTON_REM_S");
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
