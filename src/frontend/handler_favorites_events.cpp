// AI-assisted GR8E69 reconstruction. See docs/research/frontend-online-menus.md.
#include "PackageHandlers.h"
#include "ShellListBox.h"
#include "GameSettings.h"

#include "handlers/FavoriteLabels.h"
static const FavoriteLabel<20> editLabel __attribute__((section(".rodata.editLabel"))) = {"FAV_BUTTON_EDIT_S"};

extern unsigned long sREMOVEBUTTON asm("sREMOVEBUTTON.3324");
extern int sREMOVEBUTTONGuard asm("_.tmp_0.3325");
extern unsigned long sEDITBUTTON asm("sEDITBUTTON.3326");
extern int sEDITBUTTONGuard asm("_.tmp_1.3327");
extern unsigned long sADDBUTTON asm("sADDBUTTON.3328");
extern int sADDBUTTONGuard asm("_.tmp_2.3329");

int HandlerOnlineFavorites::HandleEvent(unsigned int event, FEObject *, unsigned long) {
    if (!sREMOVEBUTTONGuard) {
        sREMOVEBUTTON = FEHashUpper(removeLabel.name);
        sREMOVEBUTTONGuard = 1;
    }
    if (!sEDITBUTTONGuard) {
        sEDITBUTTON = FEHashUpper(editLabel.name);
        sEDITBUTTONGuard = 1;
    }
    if (!sADDBUTTONGuard) {
        sADDBUTTON = FEHashUpper(addLabel.name);
        sADDBUTTONGuard = 1;
    }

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
