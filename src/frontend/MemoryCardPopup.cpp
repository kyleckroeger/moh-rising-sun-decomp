// MemoryCardPopup.cpp: the memory card message box and its reply. See docs/Frontend.md, docs/research/save-popups.md and
// docs/research/frontend-popup-list.md.
#include "FEString.h"
#include "FESimpleImage.h"
#include "profile.h"
#include <map>
#include "FEImage.h"
#include "CRC.h"
#include "SaveGamePopups.h"
#include <assert.h>

CMemoryCardPopup *CMemoryCardPopup::s_pInstance = 0;

void CMemoryCardPopup::InitClass() {
    s_pInstance = new ("source/SaveGame/MemoryCardPopup.cpp:31") CMemoryCardPopup;
}
void CMemoryCardPopup::ShutdownClass() {
    if (s_pInstance) {
        delete s_pInstance;
    }
    s_pInstance = 0;
}
CMemoryCardPopup *CMemoryCardPopup::Instance() { return s_pInstance; }
CMemoryCardPopup::CMemoryCardPopup() : CSaveGamePopup("MemoryCardPopup.fng") {
    waitingForReply = 0;
    replied = 0;
    reply = 0;
    FEString *object = (FEString *)engine->FindObject("Message", 0);
    message = object;
    object->text = "";
    object->flags |= 0x00400000;
    for (unsigned int i = 0; i < 4; i++) {
        char name[16];
        sprintf(name, "Label%d", i);
        FEString *label = (FEString *)engine->FindObject(name, 0);
        labels[i] = label;
        if (label) {
            label->text = "";
            label->flags |= 0x00400000;
        }
        selectable[i] = 0;
    }
    HideSelections();
}
CMemoryCardPopup::~CMemoryCardPopup() {}

void CMemoryCardPopup::OnUIEvent(unsigned int event, FEObject *) {
    static const unsigned long uOptionEvents[4] = { FEHashUpper("Pad_Button0"), FEHashUpper("Pad_Button1"), FEHashUpper("Pad_Button2"), FEHashUpper("Pad_Button3") };
    for (unsigned int i = 0; i < 4; ++i)
        if (event == uOptionEvents[i]) { replied = 1; reply = i; }
}

inline SoundEvent::SoundEvent() : emitter(0), listener(0), field_08(0), field_1c(0) {
    int i = 3;
    int zero = 0;
    int *p = field_10;
    for (; i != 0; --i)
        *p++ = zero;
    field_0c = 0.0f;
}
inline SoundAliasEvent::SoundAliasEvent() : SoundEvent(), alias(0) {}
static inline void SetAlias(SoundAliasEvent &event, const char *name) { event.alias = GetStringCRC(name); }
void CMemoryCardPopup::OnSoundEvent(unsigned int event, FEObject *) {
    SoundAliasEvent sound;
    if (event == FEHashUpper("Button_Highlight")) {
        if (!g_GameFlow.levelIsShell) {
            SetAlias(sound, "MenuSelect");
        } else {
            SetAlias(sound, "DrumMvmt");
        }
        sound.SendEvent();
    } else if (event == FEHashUpper("Button_Pressed")) {
        if (!g_GameFlow.levelIsShell) {
            SetAlias(sound, "Pause");
        } else {
            SetAlias(sound, "DrumSelect");
        }
        sound.SendEvent();
    }
}

void CMemoryCardPopup::OnPush() {
    FEString *string;
    string = message;
    if (string) { string->text = ""; string->flags |= 0x400000; }
    string = labels[0];
    if (string) { string->text = ""; string->flags |= 0x400000; }
    string = labels[1];
    if (string) { string->text = ""; string->flags |= 0x400000; }
    string = labels[2];
    if (string) { string->text = ""; string->flags |= 0x400000; }
    string = labels[3];
    if (string) { string->text = ""; string->flags |= 0x400000; }
    waitingForReply = 0; replied = 0; reply = 0; displayed = 0;
}

// Inferred label contract. The retail code retains the four text checks
// across the SetString calls. The original diagnostic is unknown.
static inline void AssertOptionLabel(bool valid) {
#ifdef DEBUG
    assert(valid);
#endif
}

void CMemoryCardPopup::Display(const wchar_t *text, const wchar_t *a,
                               const wchar_t *b, const wchar_t *c,
                               const wchar_t *d) {
    displayed = 1;
    SetString(message, text, true);
    selectable[0] = 0;
    selectable[1] = 0;
    selectable[2] = 0;
    selectable[3] = 0;

    AssertOptionLabel(!a || labels[0]);
    AssertOptionLabel(!b || labels[1]);
    AssertOptionLabel(!c || labels[2]);
    AssertOptionLabel(!d || labels[3]);

    if (labels[0])
        SetString(labels[0], a, false);
    if (labels[1])
        SetString(labels[1], b, false);
    if (labels[2])
        SetString(labels[2], c, false);
    if (labels[3])
        SetString(labels[3], d, false);

    selectable[0] = a != 0;
    selectable[1] = b != 0;
    selectable[2] = c != 0;
    selectable[3] = d != 0;
    if (!waitingForReply)
        HideSelections();
}

void CMemoryCardPopup::RequestReply() {
    waitingForReply = 1;
    unsigned long mask = g_Shell.GetCombinedJoyPadActiveMask();
    if (mask) {
        engine->activeMask = mask;
    }
    ShowSelections();
}
int CMemoryCardPopup::GetReply() {
    waitingForReply = 0;
    replied = 0;
    return reply;
}

void CMemoryCardPopup::ShowSelections() {
    static unsigned long events[4] = {
        FEHashUpper("Enable Option 0"), FEHashUpper("Enable Option 1"), FEHashUpper("Enable Option 2"),
        FEHashUpper("Enable Option 3"),
    };
    for (unsigned int i = 0; i < 4; ++i)
        if (selectable[i]) engine->QueueMessage(events[i], 0, 0, 0, 0);
    static unsigned long event = FEHashUpper("Enable_All_Inputs");
    engine->QueueMessage(event, 0, 0, 0, 0);
    if (selectable[0] && !selectable[1] && !selectable[2] && !selectable[3]) {
        static unsigned long event = FEHashUpper("Label0");
        engine->QueueMessage(event, 0, 0, 0, 0);
    }
}
void CMemoryCardPopup::HideSelections() {
    static unsigned long event = FEHashUpper("Disable_All_Inputs");
    engine->QueueMessage(event, 0, 0, 0, 0);
}
