// The shell's package handlers; scoped views, see docs/Frontend.md.
#ifndef GAME_PACKAGE_HANDLERS_H
#define GAME_PACKAGE_HANDLERS_H
#pragma interface
#include "FEngObjects.h"
#include "FELocalizer.h"
#include "CardScanTask.h"
#include "VolumeKnobs.h"
#include "PauseMenu.h"
#include "FEngStrings.h"
class ShellFactory {
  public:
    ShellFactory();
    ~ShellFactory();
    int Startup();
    void Process();
    PackageHandler *CreatePackageHandler(const char *);
    void DestroyPackageHandler(PackageHandler *);
};
// One file a card scan reports. Name inferred; the handlers fill and read a table of these.
struct SProfileScanEntry {
    char name[9];       // +0x0; eight characters and a terminator.
    unsigned int size;  // +0xc
};
class HandlerVirtualKeyboard : public PackageHandler {
  public:
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    int HandleSoundEvent(unsigned int, FEObject *);
    virtual char *GetMyString();
    virtual int GetStringLength();
    void ClearStringField();
    void AddLetterToString(char *, char);
    void RemovePreviousLetter(char *);
};
class HandlerSaveSlotBase : public PackageHandler {
  public:
    HandlerSaveSlotBase();
    ~HandlerSaveSlotBase();
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    int HandleSoundEvent(unsigned int, FEObject *);
    virtual void OnCancel();
    virtual void OnAccept();
    virtual void OnPush();
    virtual void OnPop();
    void Refresh();
    int GetSelection() const;
    int IsValidLoadGameType(int);
    static void Push(const char *);
    static void Swap(const char *, FEPackage *);
    void Pop();
};
#include "handlers/HandlerControllerOptions.h"
class HandlerAudioConfig : public PackageHandler {
  public:
    HandlerAudioConfig() { confirmed = 1; }
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    void Revert();
    float savedSfxVolume;   // +0x50
    float savedMusicVolume; // +0x54
    int soundFormat;        // +0x58
    int subtitles;          // +0x5c
    CVolumeKnobs knobs;     // +0x60
    int confirmed;          // +0xa0; when clear, setting the screen up reverts it.
};
class HandlerCoopProfile : public PackageHandler, public CMemoryCard::ScanTask {
  public:
    ~HandlerCoopProfile();
    void HandleTick();
    int Init(const char *);
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    void Execute(const char *, unsigned int);
    static int m_player1_profile_index;
    static int m_player2_profile_index;
    static int m_create_player1;
    static int m_create_player2;
    static unsigned int m_numProfiles;
    static SProfileScanEntry m_profiles[];
    int selection;   // +0x54; Init sets it to -1. Name inferred.
    int controlMask; // +0x58; the package's mask on Init. Name inferred.
};
class HandlerProfileSelect : public PackageHandler, public CMemoryCard::ScanTask {
  public:
    HandlerProfileSelect();
    static void InSelection();
    void HandleTick();
    static void InKeyboard();
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    void Execute(const char *, unsigned int);
    int profileCount;                // +0x54; the entries Execute has filled.
    int unknown_58;                  // +0x58; the constructor clears it.
    SProfileScanEntry profiles[256]; // +0x5c
    unsigned long groupHashes[6];    // +0x105c; "Profile Group %d".
};
class HandlerMPProfile : public PackageHandler, public CMemoryCard::ScanTask {
  public:
    HandlerMPProfile();
    ~HandlerMPProfile();
    int Init(const char *);
    static void InSelection();
    void HandleTick();
    static void InKeyboard();
    static int m_lastProfile;
    static SProfileScanEntry m_profiles[];
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    void Execute(const char *, unsigned int);
    int unknown_54;               // +0x54; Init clears it.
    int unknown_58;               // +0x58; Init clears it.
    unsigned long groupHashes[2]; // +0x5c; "Profile Group %d".
};
class HandlerQuadrantGroup : public PackageHandler {
  public:
    int Init(const char *);
};
#include "handlers/PackageHandlerMain.h"
#include "handlers/HandlerNumPlayers.h"
#include "handlers/HandlerGameOptions.h"
#include "handlers/HandlerNameEntry.h"
#include "handlers/HandlerDifficulty.h"
enum EShellButtonType { EShellButtonDigital = 0, EShellButtonAnalog = 1, EShellButtonStick = 2 };
// One assignable game function; the type name is from AreButtonsEqual's symbol, the member names are inferred.
struct SFunctionNames {
    int button;            // +0x00; index into the screen's button table.
    int keyIndex;          // +0x04
    const char *name;      // +0x08
    const char *keyGroup;  // +0x0c; lookup for the key display.
    const char *indicator; // +0x10; both branches set the Show script.
    EShellButtonType type; // +0x14
};
// A key table entry. Name inferred.
struct SKeyName {
    short key;        // +0x0
    const char *name; // +0x4
};
extern SFunctionNames controllerFunctionNames[];
extern SKeyName controllerKeyNames[];
extern SKeyName analogKeyNames[];
extern SKeyName analogStickNames[];
// Pairs of an analog key and the digital key that counts as the same. Name from its symbol; the member names are inferred.
struct SAnalogEquivalence {
    short analog;  // +0x0
    short digital; // +0x2
};
extern SAnalogEquivalence analogEquivalence[];
#include "handlers/HandlerCustomController.h"
class HandlerSplitScreen : public PackageHandler {
  public:
    ~HandlerSplitScreen();
    int Init(const char *);
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    virtual void GotoNextScreen();
    unsigned char unknown_50[0x5c - 0x50];
    int pendingPlayerMask; // +0x5c
};
#include "handlers/HandlerMPGameOptions.h"
#include "handlers/HandlerMPGameGlobalOptions.h"
#include "handlers/HandlerMPJoin.h"
#include "handlers/HandlerMPWaiting.h"
#include "handlers/HandlerMPBots.h"
#include "handlers/HandlerMPBotChild.h"
#include "handlers/HandlerLevelMenu.h"
#include "handlers/HandlerMainMenu.h"
#include "handlers/HandlerControllerLayout.h"
#include "handlers/HandlerCoopTempLaunch.h"
#include "handlers/HandlerSpecialFeatures.h"
#include "handlers/HandlerMovieMenu.h"
class HandlerCoop4WaySplit : public PackageHandler {
  public:
    int Init(const char *);
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    virtual void GotoNextScreen();
    int playerCount; // +0x50
    unsigned char unknown_54[96 - 0x54];
};
#include "handlers/HandlerCoopGameOptions.h"
class HandlerLoadGame : public HandlerSaveSlotBase {
  public:
    HandlerLoadGame();
    ~HandlerLoadGame();
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    void OnAccept();
};
#include "handlers/HandlerBonusOptions.h"

#include "handlers/HandlerStatsScreen.h"
#include "handlers/HandlerMapOverlay.h"
#include "handlers/HandlerMedalsOverlay.h"
class HandlerPasswordEntry : public HandlerVirtualKeyboard {
  public:
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    char *GetMyString();
    int GetStringLength();
    int cursor;    // +0x50
    char text[20]; // +0x54
};
class HandlerLanguageMenu : public PackageHandler {
  public:
    HandlerLanguageMenu();
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    int selected;     // +0x50; 1-based, as SetObjectListIndex takes it.
    int languages[6]; // +0x54; [0] is unused, the constructor fills 1 to 5 and HandleEvent reads from 1.
};
class HandlerOnlineOptions : public PackageHandler {
  public:
    HandlerOnlineOptions();
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    int IsSkinUnlocked(int);
    char FindNextUnlockedSkin(char, char, char, char);
    char primary;   // +0x50, selected skin indices.
    char alternate; // +0x51
    unsigned long americanHashes[15]; // +0x54; "AmericanA%d".
    unsigned long japaneseHashes[15]; // +0x90; "JapaneseA%d".
};
class HandlerSaveProfile : public PackageHandler {
  public:
    HandlerSaveProfile();
    ~HandlerSaveProfile();
    void SetDeviceText(unsigned int);
    void HandleTick();
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    int unknown_50;                        // +0x50; the constructor sets it to 1.
    bool unknown_54;                       // +0x54; forces a device update.
    unsigned char unknown_58[92 - 0x58];
};
class HandlerOnlineKeyboard : public HandlerVirtualKeyboard {
  public:
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    char *GetMyString();
    int GetStringLength();
    int cursor;    // +0x50
    char text[20]; // +0x54
};
class ListBox;
class HandlerOnlineFavorites : public PackageHandler {
  public:
    HandlerOnlineFavorites();
    ~HandlerOnlineFavorites();
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    void UpdateFavListBox();
    void RemoveDuplicates();
    void ToggleAddButton(bool, bool);
    void SetFavorite(const char *);
    void ToggleButton(unsigned long, bool);
    void SetButton(unsigned long);
    ListBox *listBox; // +0x50; a scrolling list of favorites. Name inferred.
    int unknown_54;   // +0x54; the constructor clears it.
};
class HandlerOnlineNetConfWarning : public PackageHandler {
  public:
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    void LaunchNetConfigUtility();
};
#include "handlers/HandlerHUDPreferences.h"
#include "handlers/HandlerPausePreferences.h"
class FEString;
class CFengInterface;
class CSprite;
class CSaveGamePopup : public CUIObject {
  public:
    static int IsBackgroundEnabled();
    static void EnableBackground();
    static void DisableBackground();
    CSaveGamePopup(const char *);
    virtual ~CSaveGamePopup();
    void Update(float);
    void Draw();
    void ProcessUIEvent(unsigned int, unsigned int, FEObject *, FEPackage *);
    void ProcessSoundEvent(unsigned int, unsigned int, FEObject *, FEPackage *);
    virtual void OnUIEvent(unsigned int, FEObject *);
    virtual void OnSoundEvent(unsigned int, FEObject *);
    virtual void OnPush();
    void Push();
    void Pop();
    void Wait();
    // PCUw is a 16-bit wide-character ABI; original source spelling is unknown.
    void SetString(FEString *, const unsigned short *, bool) asm("SetString__14CSaveGamePopupP8FEStringPCUwb");
    FEngine *engine;     // +0x04
    CFengInterface *interface; // +0x08
    FEPackage *package;  // +0x0c
    CSprite *sprite;      // +0x10
    int unknown_14;      // +0x14; cleared by construction and Push.
    int displayed;       // +0x18; Display sets it, OnPush clears it.
    unsigned char unknown_1c[4];
};
class HandlerPauseOutro : public PackageHandler {
  public:
    int HandleEvent(unsigned int, FEObject *, unsigned long);
};
class HandlerPauseOutroCoop : public HandlerPauseOutro {
  public:
    int HandleEvent(unsigned int, FEObject *, unsigned long);
};
class HandlerPauseBriefingOverlay : public PackageHandler {
  public:
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    int isHistory; // +0x50; which of the two screens is showing.
};
class HandlerSaveSlotSelect : public HandlerSaveSlotBase {
  public:
    HandlerSaveSlotSelect();
    ~HandlerSaveSlotSelect();
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    static void Push();
    void OnCancel();
    void OnAccept();
    void OnPop();
};
class HandlerLoadSlotSelect : public HandlerSaveSlotBase {
  public:
    HandlerLoadSlotSelect();
    ~HandlerLoadSlotSelect();
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    void OnCancel();
    void OnAccept();
};
class HandlerLeaderboard : public PackageHandler {
  public:
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    void fillNumString(const char *, int, bool);
    void fillNumGroupString(FEGroup *, const char *, int, bool);
    struct Player {
        char name[12];
        int deaths;
        int frags;
        int unknown_14;
        int side;
        int teamKills;
    };
    void drawPlayerData(int, const Player *);
    void drawTeamTotals(int, int, const Player *);
    int mode; // +0x50, 0 individual or 1/2 team modes.
};
#include "handlers/Handler_2P_Menu.h"
#endif
