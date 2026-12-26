// AI-assisted reconstruction from GR8E69 MemoryCardGC.cpp: saving, loading and scanning through the memory-card library.
// See docs/research/save-flow.md and docs/research/save-popups.md.
#include "GameSettings.h"
#include "MemoryCardGC.h"
#include "MohLoader.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern "C" {
void *MEM_allocalign(const char *, int, int, int, int);
void MEM_clear(void *, int);
void MEM_copy(void *, const void *, int);
const unsigned short *LOCALE_getstr(void *, int);
int TIMER_elapsedticks();
int TIMER_getfrequency();
void OSResetSystem(int, unsigned int, int);
wchar_t *wcsncpy(wchar_t *, const wchar_t *, unsigned int);
unsigned int wcslen(const wchar_t *);
}
bool MUSIC_Pause(bool);
void SOUND_PauseAll(bool);
void DebugMsg(const char *, ...);

const char *COMPANY_CODE = "69";
// The card's icon and banner pictures come from the game's own data and are not in the repository, so they and the three
// variables that follow them in the original are only declared here. All three start as 0.
extern char g_sIconData[2048], g_sBannerData[6144];
extern CMemoryCardGC *g_pMCInstance;
extern char comment2[1] __asm__("comment2.3246"); // A static of CMemoryCardGC::Init.
extern int g_bVerbose;
static Realmc::IconInfo g_sIconDataInfo;
static Realmc::BannerInfo g_sBannerDataInfo;
const char *GAME_CODE;

CardHandle CMemoryCard::Alloc() {
    return CardHandle(new CMemoryCardGC);
}

CMemoryCardGC::CMemoryCardGC() {
    saveSuccess = 0;
    loadSuccess = 0;
    operationActive = 0;
    scanTask = 0;
    scanDevice = 0;
    defaultReply = 1;
    g_pMCInstance = this;
    static Realmc::ConfigSettings settings;
    MEM_clear(&settings, sizeof(settings));
    settings.memAlloc = MEM_allocalign;
    settings.memFree = Free;
    interface = Realmc::Interface::CreateInstance(settings);
    CMCDevice::Init(interface);
    interface->SetTrcMessageFile(GetTextDatabase());

    g_sIconDataInfo.count = 1;
    g_sIconDataInfo.data = g_sIconData;
    g_sIconDataInfo.compact = 0;
    g_sBannerDataInfo.data = g_sBannerData;
    g_sBannerDataInfo.wide = 0;
    switch (g_GameSettings.skuType) {
    case 2: GAME_CODE = "GR8F"; break;
    case 0: GAME_CODE = "GR8E"; break;
    case 3: GAME_CODE = "GR8D"; break;
    case 1: GAME_CODE = "GR8P"; break;
    case 5: GAME_CODE = "GR8E"; break;
    case 7: GAME_CODE = "GR8E"; break;
    default: GAME_CODE = "GR8E"; break;
    }
}

CMemoryCardGC::~CMemoryCardGC() {
    interface->Release();
    g_pMCInstance = 0;
}

void CMemoryCardGC::Init() {
    static char comment1[32];
    char format[32];
    wcstombs(format, (const wchar_t *)LOCALE_getstr(GetMiscTextDatabase(), 12), 32);
    sprintf(comment1, format, -103);
    MEM_clear(&fileInfo, 48);
    fileInfo.size = GetScratchpadSize();
    fileInfo.name = Realmc::FILENAME_ALL_FILES;
    fileInfo.title = comment1; fileInfo.comment = comment2;
    fileInfo.titleLength = strlen(comment1); fileInfo.commentLength = strlen(comment2);
    fileInfo.icon = &g_sIconDataInfo; fileInfo.banner = &g_sBannerDataInfo;
    fileInfo.label = LOCALE_getstr(GetMiscTextDatabase(), 9);
    fileInfo.text24 = LOCALE_getstr(GetMiscTextDatabase(), 10);
    fileInfo.text28 = LOCALE_getstr(GetMiscTextDatabase(), 11);
    fileInfo.unknown2c = 0;
}

void CMemoryCardGC::IssueStart() {
    MohLoader::Instance()->resetEnabled = 0;
    Init();
    operationActive = 1;
    Realmc::StartGameInfo &start = startInfo;
    MEM_clear(&start, sizeof(start));
    MEM_copy(&start, &fileInfo, sizeof(fileInfo));

    startInfo.scanBoth = 0;
    startInfo.useTemporary = 0;
    startInfo.temporaryName = 0;
    Realmc::CardID card;

    Realmc::BlockCalculator *calculator = interface->GetBlockCalculator();
    calculator->Clear();
    calculator->SetFileInfo(card, fileInfo);
    int blocks = calculator->GetResult();
    startInfo.requiredBlocks = blocks;
    startInfo.temporaryBlocks = blocks;
    startInfo.requiredFiles = 1;
    interface->TrcStartGame(start);
    TIMER_elapsedticks();
}

int CMemoryCardGC::CheckStart() {
    bool done = false, success = false, reset = false;
    const Realmc::Message *m = interface->GetMessage(TIMER_elapsedticks() * 1000 / TIMER_getfrequency());
    char diagnostic[512];
    if (m) {
        switch (m->id) {
        case 24:
            DisplayTRCMessage(m);
            switch (m->details.textID) {
            case 11: case 12: case 14: case 15: case 16: case 17: defaultReply = 1; RequestReply(); break;
            case 13: defaultReply = 2; RequestReply(); break;
            case 26: case 35: RequestReply(); break;
            case 27: break;
            default: sprintf(diagnostic, "Unhandled TRC msg: %d\n", m->details.textID); break;
            }
            break;
        case 1:
            done = true;
            switch (m->result) {
            case 26: reset = true; break;
            case 0: success = true; break;
            }
            break;
        case 23: interface->SendMessage(Realmc::UserMessage_Option2, 0); break;
        default: sprintf(diagnostic, "Unhandled msg: %d\n", m->id); break;
        }
    }
    if (reset) { OSResetSystem(1, 0, 1); return 2; }
    if (WaitingForReply()) { MohLoader::Instance()->resetEnabled = 1; return 1; }
    if (!done) return 0;
    operationActive = 0;
    MohLoader::Instance()->resetEnabled = 1;
    return !success ? 3 : 2;
}
void CMemoryCardGC::IssueSave(const char *name, unsigned int index) {
    MohLoader::Instance()->resetEnabled = 0;
    MUSIC_Pause(true); SOUND_PauseAll(true);
    operationActive = 1; saveSuccess = 0; descriptor = 0;
    static Realmc::FileInfo fileInfo = this->fileInfo;
    fileInfo.name = name; fileInfo.comment = (char *)name;
    fileInfo.commentLength = strlen(name);
    CMCDevice *device = CMCDevice::GetDevice(index);
    interface->TrcSaveFile(device->card, fileInfo);
    TIMER_elapsedticks();
}

int CMemoryCardGC::CheckSave() {
    bool done = false, retry = false;
    const Realmc::Message *m = interface->GetMessage(TIMER_elapsedticks() * 1000 / TIMER_getfrequency());
    char diagnostic[512];
    if (m) {
        switch (m->id) {
        case 24:
            DisplayTRCMessage(m);
            switch (m->details.textID) {
            case 11: case 12: case 13: case 14: case 15: case 16: case 18: case 19:
            case 21: case 26: case 32: case 35: RequestReply(); break;
            case 17: case 20: case 27: break;
            default: sprintf(diagnostic, "Unhandled TRC msg: %d\n", m->details.textID); break;
            }
            break;
        case 13: descriptor = m->details.file; break;
        case 27: interface->Write(descriptor, GetScratchpad(), GetScratchpadSize()); break;
        case 19: interface->SendMessage(Realmc::UserMessage_Written, 0); saveSuccess = 1; break;
        case 5: done = true; retry = m->result == 24; break;
        }
    }
    if (WaitingForReply()) { MohLoader::Instance()->resetEnabled = 1; return 1; }
    if (done) {
        if (retry) return 4;
        operationActive = 0; MohLoader::Instance()->resetEnabled = 1;
        MUSIC_Pause(false); SOUND_PauseAll(false); return 2;
    }
    return 0;
}

void CMemoryCardGC::IssueLoad(const char *name, unsigned int index) {
    MUSIC_Pause(true); SOUND_PauseAll(true);
    fileInfo.name = name; loadSuccess = 0; operationActive = 0; descriptor = 0;
    CMCDevice *device = CMCDevice::GetDevice(index);
    interface->TrcLoadFile(device->card, fileInfo);
    TIMER_elapsedticks();
}

int CMemoryCardGC::CheckLoad() {
    bool done = false, retry = false;
    const Realmc::Message *m = interface->GetMessage(TIMER_elapsedticks() * 1000 / TIMER_getfrequency());
    char diagnostic[512];
    if (m) {
        switch (m->id) {
        case 24:
            if (m->details.textID != 23) DisplayTRCMessage(m);
            switch (m->details.textID) {
            case 23: interface->SendMessage(Realmc::UserMessage_Option1, 0); break;
            case 11: case 12: case 13: case 14: case 22: case 25: case 26:
            case 28: case 33: case 34: case 35: RequestReply(); break;
            case 24: case 27: case 29: break;
            default: sprintf(diagnostic, "Unhandled TRC msg: %d\n", m->details.textID); break;
            }
            break;
        case 13: descriptor = m->details.file; break;
        case 26: interface->Read(descriptor, GetScratchpad(), GetScratchpadSize()); break;
        case 18: interface->SendMessage(Realmc::UserMessage_Read, 0); break;
        case 28:
            if (ScratchpadDataOkay()) { interface->SendMessage(Realmc::UserMessage_DataValid, 0); loadSuccess = 1; }
            else interface->SendMessage(Realmc::UserMessage_DataInvalid, 0);
            break;
        case 4: done = true; retry = m->result == 24; break;
        }
    }
    if (WaitingForReply()) return 1;
    if (done) {
        if (retry) return 4;
        MUSIC_Pause(false); SOUND_PauseAll(false); return 2;
    }
    return 0;
}

void CMemoryCardGC::IssueScan(ScanTask &task, const Device *device) {
    scanTask = &task; scanDevice = device;
    interface->Mount(((const CMCDevice *)device)->card); TIMER_elapsedticks();
}

int CMemoryCardGC::CheckScan() {
    bool done = false;
    const Realmc::Message *m = interface->GetMessage(TIMER_elapsedticks() * 1000 / TIMER_getfrequency());
    char diagnostic[512];
    if (m) {
        switch (m->id) {
        case 21:
            if (!m->result) interface->GetCardInfo(((const CMCDevice *)scanDevice)->card);
            else interface->Unmount(((const CMCDevice *)scanDevice)->card); break;
        case 9:
            if (!m->result) interface->FindFile(((const CMCDevice *)scanDevice)->card, Realmc::ROOT_DIRECTORY_NAME, Realmc::FILENAME_ALL_FILES);
            else interface->Unmount(((const CMCDevice *)scanDevice)->card); break;
        case 25:
            if (!m->result && IsOurs(m->details.found)) scanTask->Execute(m->details.found.name, scanDevice->GetIndex());
            break;
        case 12: interface->Unmount(((const CMCDevice *)scanDevice)->card); break;
        case 22: done = true; break;
        default: sprintf(diagnostic, "Unhandled msg: %d\n", m->id); break;
        }
    }
    if (WaitingForReply()) return 1;
    if (done) { scanTask = 0; scanDevice = 0; return 2; }
    return 0;
}

void CMemoryCardGC::ProcessReply(unsigned int reply) {
    if (operationActive) MohLoader::Instance()->resetEnabled = 0;
    static const unsigned short blank[] = {32, 0};
    Display((const wchar_t *)blank, 0, 0, 0, 0);
    switch (reply) {
    case 0: interface->SendMessage(Realmc::UserMessage_Option1, 0); break;
    case 1: interface->SendMessage(Realmc::UserMessage_Option2, 0); break;
    case 2: interface->SendMessage(Realmc::UserMessage_Option3, 0); break;
    case 3: interface->SendMessage(Realmc::UserMessage_Option4, 0); break;
    default: DebugMsg("CMemoryCardGC::ProcessReply() received an unknown reply!\n"); break;
    }
}

void CMemoryCardGC::DisplayTRCMessage(const Realmc::Message *m) {
    const unsigned short *choices[4];
    // The original clears CR1 before memset, as for other variadic calls in this build.
    typedef void *(*ClearChoices)(void *, int, ...);
    ((ClearChoices)memset)(choices, 0, sizeof(choices));
    if (m->details.optionCount > 0) choices[0] = m->details.optionText[0];
    if (m->details.optionCount > 1) choices[1] = m->details.optionText[1];
    if (m->details.optionCount > 2) choices[2] = m->details.optionText[2];
    if (m->details.optionCount > 3) choices[3] = m->details.optionText[3];
    Display((const wchar_t *)m->details.text, (const wchar_t *)choices[0], (const wchar_t *)choices[1], (const wchar_t *)choices[2],
            (const wchar_t *)choices[3]);
}

bool CMemoryCardGC::IsOurs(const Realmc::Message::DetailInfo::FileInfo &info) const {
    return info.company[0] == COMPANY_CODE[0] && info.company[1] == COMPANY_CODE[1]
        && info.game[0] == GAME_CODE[0] && info.game[1] == GAME_CODE[1]
        && info.game[2] == GAME_CODE[2] && info.game[3] == GAME_CODE[3] && strlen(info.name) < 9;
}

void CMemoryCardGC::TellTheGamecubeToShutUp(bool quiet) { g_bVerbose = !quiet; }
void CMCDevice::IssueCache() {
    Realmc::Interface *client = interface;
    const wchar_t *label = client->GetCardName(card);
    if (label) {
        wcsncpy((wchar_t *)name, label, 63);
        for (unsigned int i = 0; i < wcslen((const wchar_t *)name); ++i)
            if (name[i] == 160) name[i] = 32;
    } else {
        name[1] = 0;
        name[0] = 32;
    }
    status = 0;
    interface->TrcGetCardInfo(card);
    TIMER_elapsedticks();
}

int CMCDevice::CheckCache() {
    bool done = false;
    const Realmc::Message *m = interface->GetMessage(TIMER_elapsedticks() * 1000 / TIMER_getfrequency());
    char diagnostic[512];
    if (m) {
        switch (m->id) {
        case 24: {
            int display;
            if (m->details.textID == 11) display = 0;
            else display = g_bVerbose;
            if (display) g_pMCInstance->DisplayTRCMessage(m);
            switch (m->details.textID) {
            case 14:
                status = 2;
                if (g_bVerbose) { g_pMCInstance->defaultReply = 1; g_pMCInstance->RequestReply(); }
                else interface->SendMessage(Realmc::UserMessage_Option2, 0);
                break;
            case 13:
                status = 3;
                if (g_bVerbose) { g_pMCInstance->defaultReply = 2; g_pMCInstance->RequestReply(); }
                else interface->SendMessage(Realmc::UserMessage_Option3, 0);
                break;
            case 12:
                status = 4;
                if (g_bVerbose) { g_pMCInstance->defaultReply = 1; g_pMCInstance->RequestReply(); }
                else interface->SendMessage(Realmc::UserMessage_Option2, 0);
                break;
            case 11:
                Invalidate(status != 1);
                interface->SendMessage(Realmc::UserMessage_Option2, 0); break;
            case 26: case 35: g_pMCInstance->defaultReply = 1; g_pMCInstance->RequestReply(); break;
            case 27: break;
            default: sprintf(diagnostic, "Unhandled TRC msg: %d\n", m->details.textID); break;
            }
            break;
        }
        case 3:
            freeBlocks = m->details.cardInfo.freeBlocks; totalBlocks = m->details.cardInfo.freeFiles;
            if (totalBlocks > freeBlocks) totalBlocks = freeBlocks;
            done = true; break;
        default: sprintf(diagnostic, "Unhandled message %d!\n", m->id); break;
        }
    }
    if (done) return 2;
    return 0;
}
