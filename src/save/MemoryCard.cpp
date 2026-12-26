// AI-assisted reconstruction from GR8E69 MemoryCard.cpp: saving, loading and scanning whatever card the platform has,
// with Medal of Honor: Frontline as a semantic reference. See docs/research/save-flow.md.
#include "FEString.h"
#include "FESimpleImage.h"
#include "profile.h"
#include <map>
#include "FEImage.h"
#include "CRC.h"
#include "MemoryCardDevice.h"
#include "MohLoader.h"
#include "Objectives.h"
#include "SaveGamePopups.h"
extern "C" {
int MEM_free(void *);
void LOCALE_create(void *, int);
void LOCALE_setstate(void *, int, int);
void THREAD_yield(int);
int TIMER_gettick();
int TIMER_getfrequency();
}
void *TLT_LoadFileNormal(const char *, int *, int);

static unsigned char g_Scratchpad[50592];
static int g_bMinimalInteraction = 0;
static void *g_pTextDatabase = 0;
void *g_pMiscTextDatabase = 0;
static unsigned int g_uGameDataSize = sizeof(g_Scratchpad) - sizeof(unsigned int) * 2;
static unsigned char *g_pScratchpad = g_Scratchpad;
static int g_bWaitingForReply = 0;
static int g_bIsBusy = 0;

// The last eight bytes of the scratchpad.
struct SaveTrailer { unsigned int crc, version; };

static void GenerateScratchpadCRC() {
    CCRC *crc = NewCRC32();
    unsigned int count = g_uGameDataSize;
    unsigned char *bytes = g_pScratchpad;
    for (; count; --count)
        *crc += *bytes++;
    SaveTrailer *trailer = (SaveTrailer *)(g_pScratchpad + g_uGameDataSize);
    unsigned int value;
    if (crc->reflect)
        value = crc->finalXor ^ crc->u4Reflect(crc->value, crc->width);
    else
        value = crc->finalXor ^ crc->value;
    trailer->crc = value;
    trailer->version = (unsigned int)SPlayerProfile::VERSION;
    delete crc;
}

CMemoryCard::CMemoryCard() {
    g_pTextDatabase = TLT_LoadFileNormal("data/SaveGame/SaveGame.loc", 0, 0);
    g_pMiscTextDatabase = TLT_LoadFileNormal("data/SaveGame/sg_misc.loc", 0, 0);
    LOCALE_create(g_pTextDatabase, 1);
    LOCALE_create(g_pMiscTextDatabase, 1);
    LOCALE_setstate(g_pTextDatabase, 0, 0);
}

CMemoryCard::~CMemoryCard() {
    MEM_free(g_pTextDatabase);
    MEM_free(g_pMiscTextDatabase);
}

int CMemoryCard::IsBusy() const {
    return g_bIsBusy;
}

static inline void SetLanguageSelected(bool value) {
    g_GameSettings.profile->profiles[g_GameSettings.profile->profileIndex[0]].languageSelected = value;
}

int CMemoryCard::OnStartup() {
    MohLoader *loader = MohLoader::Instance();
    if (g_GameSettings.skuType == 1) {
        if (loader->gameDataValid != 1) {
            CSaveGameLanguageScreen::Instance()->SelectLanguage();
            if (g_GameSettings.profile->language != 0)
                SetLanguageSelected(true);
        }
        int mainLanguage, miscLanguage;
        switch (g_GameSettings.profile->language) {
        case 2: mainLanguage = 3; miscLanguage = 1; break;
        case 3: mainLanguage = 2; miscLanguage = 2; break;
        case 6: mainLanguage = 4; miscLanguage = 3; break;
        case 7: mainLanguage = 1; miscLanguage = 4; break;
        case 0:
        default: mainLanguage = 0; miscLanguage = 0; break;
        }
        LOCALE_setstate(g_pTextDatabase, 0, mainLanguage);
        LOCALE_setstate(g_pMiscTextDatabase, 0, miscLanguage);
    }
    static int wasAlreadyHere = 0;
    if (!wasAlreadyHere) {
        g_bMinimalInteraction = MohLoader::Instance()->gameDataValid;
        CMemoryCardPopup::Instance()->Push(); IssueStart();
        int state;
        do { state = CheckStart(); Wait(); } while ((unsigned int)(state - 2) > 1);
        g_bMinimalInteraction = 0; CMemoryCardPopup::Instance()->Pop();
        g_bMinimalInteraction = 1; Device::Update(true); g_bMinimalInteraction = 0;
        if (state != 2) { CancelReplyRequest(); return 0; }
        CancelReplyRequest();
    }
    return 1;
}

void CMemoryCard::OnEnterInteractiveMode() {
}

int CMemoryCard::Save(SPlayerProfile &profile) {
    CMemoryCardPopup::Instance()->Push();
    g_bIsBusy = 1;
    if (profile.device == 0xbad) {
        profile.device = 0;
        for (unsigned int i = 0; i < (unsigned int)GetDeviceCount(); ++i) {
            if (GetDevice(i)->IsAvailable()) { profile.device = i; break; }
        }
    }
    int retry = 1;
    memcpy(g_pScratchpad, &profile, sizeof(profile));
    GenerateScratchpadCRC();
    do {
        IssueSave(profile.name, profile.device);
        bool done;
        do {
            switch (CheckSave()) {
            case 2: retry = 0; done = true; break;
            case 4: done = true; retry = 1; break;
            default: done = false; Wait(); break;
            }
        } while (!done);
    } while (retry);
    g_bIsBusy = retry;
    CMemoryCardPopup::Instance()->Pop();
    CancelReplyRequest();
    if (!SaveSuccessful())
        return !DeclinedToSave() ? -1 : -2;
    return !WasDataWritten() ? 2 : 1;
}

int CMemoryCard::Load(const char *name, unsigned int device, SPlayerProfile &profile) {
    CMemoryCardPopup::Instance()->Push();
    g_bIsBusy = 1;
    int retry = 1;
    do {
        IssueLoad(name, device);
        bool done;
        do {
            switch (CheckLoad()) {
            case 2: retry = 0; done = true; break;
            case 4: done = true; retry = 1; break;
            default: done = false; Wait(); break;
            }
        } while (!done);
    } while (retry);
    if (LoadSuccessful()) {
        int language = g_GameSettings.profile->language;
        memcpy(&profile, g_pScratchpad, sizeof(profile));
        g_GameSettings.Set_Language((ELanguages)language);
        profile.device = device;
    }
    CMemoryCardPopup::Instance()->Pop();
    g_bIsBusy = retry;
    CancelReplyRequest();
    return LoadSuccessful();
}

extern "C" { int TIMER_gettick(); int TIMER_getfrequency(); }
void CMemoryCard::ScanVisibly(ScanTask &task, int index) {
    CMemoryCardPopup::Instance()->Push();
    CMemoryCardPopup::Instance()->displayed = 0; g_bIsBusy = 1;
    unsigned int count = GetDeviceCount();
    for (unsigned int i = index < 0 ? 0 : index; i < count; ++i) {
        const Device *device = GetDevice(i);
        if (device->IsAvailable()) {
            const unsigned char *text = (const unsigned char *)g_pPopUpMessageHandler->tables[0].GetString(1139);
            if (text) {
                unsigned short buffer[128], *out = buffer;
                while (*text) {
                    if (*text == '%') {
                        text += 2;
                        const unsigned short *name = (const unsigned short *)device->GetName();
                        while (*name) *out++ = *name++;
                    } else *out++ = *text++;
                }
                *out = 0;
                CMemoryCardPopup::Instance()->Display((const wchar_t *)buffer, 0, 0, 0, 0);
            }
            IssueTRCScan(task, device);
            int start = TIMER_gettick();
            while (CheckTRCScan() != 2) Wait();
            do { Wait(); } while ((TIMER_gettick() - start) * 1000 / TIMER_getfrequency() < 1000);
        }
        if (index >= 0) break;
    }
    g_bIsBusy = 0; CMemoryCardPopup::Instance()->Pop(); CancelReplyRequest();
}

void CMemoryCard::IssueTRCScan(ScanTask &task, const Device *device) {
    IssueScan(task, device);
}

int CMemoryCard::CheckTRCScan() {
    return CheckScan();
}

void CMemoryCard::Display(const wchar_t *message, const wchar_t *a, const wchar_t *b, const wchar_t *c, const wchar_t *d) {
    CMemoryCardPopup::Instance()->Display(message, a, b, c, d);
}
void CMemoryCard::RequestReply() {
    if (g_bMinimalInteraction) ProcessReply(DefaultReply());
    else {
        CMemoryCardPopup::Instance()->RequestReply();
        g_bWaitingForReply = 1;
    }
}

void CMemoryCard::CancelReplyRequest() {
    g_bWaitingForReply = 0;
}

int CMemoryCard::WaitingForReply() const {
    return g_bWaitingForReply;
}

void CMemoryCard::Wait() {
    int minimal = g_bMinimalInteraction;
    if (minimal) THREAD_yield(1);
    else {
        if (g_bWaitingForReply && CMemoryCardPopup::Instance()->replied) {
            ProcessReply(CMemoryCardPopup::Instance()->GetReply());
            g_bWaitingForReply = minimal;
        }
        CMemoryCardPopup::Instance()->Wait();
        THREAD_yield(1);
    }
}

void *CMemoryCard::GetTextDatabase() const {
    return g_pTextDatabase;
}

void *CMemoryCard::GetMiscTextDatabase() const {
    return g_pMiscTextDatabase;
}

void *CMemoryCard::GetScratchpad() const {
    return g_pScratchpad;
}

unsigned int CMemoryCard::GetScratchpadSize() const {
    return sizeof(g_Scratchpad);
}

bool CMemoryCard::ScratchpadDataOkay() const {
    CCRC *crc = NewCRC32();
    unsigned int count = g_uGameDataSize;
    unsigned char *bytes = g_pScratchpad;
    while (count) {
        *crc += *bytes;
        ++bytes;
        --count;
    }
    SaveTrailer *trailer = (SaveTrailer *)(g_pScratchpad + g_uGameDataSize);
    unsigned int value;
    if (crc->reflect) value = crc->finalXor ^ crc->u4Reflect(crc->value, crc->width);
    else value = crc->finalXor ^ crc->value;
    delete crc;
    if (trailer->crc != value) return false;
    return trailer->version == (unsigned int)SPlayerProfile::VERSION;
}

void CMemoryCard::Free(void *p) {
    MEM_free(p);
}

int CMemoryCard::GetDeviceCount() const {
    return CMCDevice::GetCount();
}

const CMemoryCard::Device *CMemoryCard::GetDevice(unsigned int index) const {
    return CMCDevice::GetDevice(index);
}

void CMemoryCard::Cache(Device *device) {
    CMemoryCardPopup::Instance()->Push();
    CMemoryCardPopup::Instance()->displayed = 0;
    g_bIsBusy = 1;
    device->IssueCache();
    while (device->CheckCache() != 2) Wait();
    g_bIsBusy = 0;
    CMemoryCardPopup::Instance()->Pop();
    CancelReplyRequest();
}

void CMemoryCard::TellTheGamecubeToShutUp(bool) {
}

int CMemoryCard::WasDataWritten() const {
    return ((CMemoryCard *)this)->SaveSuccessful();
}
