// shellFactory.cpp: ShellFactory, which builds the handler for a package name. See docs/Frontend.md and
// docs/research/frontend-shell-state.md.
#include "FEString.h"
#include "profile.h"
#include <map>
#include "FESimpleImage.h"
#include "PackageHandlers.h"
#include "GameSettings.h"

ShellFactory::ShellFactory() {}
ShellFactory::~ShellFactory() {}
int ShellFactory::Startup() { return 0; }
void ShellFactory::Process() {}

extern "C" int strcasecmp(const char *, const char *);
void DebugMsg(const char *, ...);
// Handlers come from DWI with an alignment of 1024, labeled with the original source line.
inline void *operator new(unsigned int size, const char *label) { return DWI_alloc(label, size, 1024); }
#define SHELL_HANDLER(line, file, type)                                              \
    if (!strcasecmp(file, name)) {                                                   \
        handler = new ("source/UserInterface/shellFactory.cpp:" #line) type;         \
        DebugMsg("**SHELLFACTORY: Creating handler for package %s\n", name);         \
    }

PackageHandler *ShellFactory::CreatePackageHandler(const char *name) {
    PackageHandler *handler = 0;
    if (!name) return 0;
    SHELL_HANDLER(97, "Single_Multiplayer_selection.fng", PackageHandlerMain)
    SHELL_HANDLER(98, "Shell.fng", PackageHandlerMain)
    SHELL_HANDLER(99, "Option_overlay.fng", HandlerGameOptions)
    SHELL_HANDLER(100, "ProfileSelect.fng", HandlerProfileSelect)
    SHELL_HANDLER(101, "NumberOfPlayers.fng", HandlerNumPlayers)
    SHELL_HANDLER(102, "ProfileNameEntry.fng", HandlerNameEntry)
    SHELL_HANDLER(103, "Difficulty.fng", HandlerDifficulty)
    SHELL_HANDLER(104, "ControllerOptions.fng", HandlerControllerOptions)
    SHELL_HANDLER(105, "MPControllerOptions.fng", HandlerControllerOptions)
    SHELL_HANDLER(106, "Audio_overlay.fng", HandlerAudioConfig)
    SHELL_HANDLER(107, "CustomController.fng", HandlerCustomController)
    SHELL_HANDLER(108, "4WaySplit.fng", HandlerSplitScreen)
    SHELL_HANDLER(109, "SelectProfile.fng", HandlerMPProfile)
    SHELL_HANDLER(110, "MPSelectProfile.fng", HandlerMPProfile)
    SHELL_HANDLER(111, "MPGameOptions.fng", HandlerMPGameOptions)
    SHELL_HANDLER(112, "MPGameGlobalOptions.fng", HandlerMPGameGlobalOptions)
    SHELL_HANDLER(113, "MPJoin.fng", HandlerMPJoin)
    SHELL_HANDLER(114, "MPWaiting.fng", HandlerMPWaiting)
    SHELL_HANDLER(115, "MPWaitingLoad.fng", HandlerMPWaiting)
    SHELL_HANDLER(116, "MPWaitingCreate.fng", HandlerMPWaiting)
    SHELL_HANDLER(117, "MPWaitingEdit.fng", HandlerMPWaiting)
    SHELL_HANDLER(118, "MPWaitingJoin.fng", HandlerMPWaiting)
    SHELL_HANDLER(119, "MPBots.fng", HandlerMPBots)
    SHELL_HANDLER(120, "MPBotArrows.fng", HandlerMPBotChild)
    SHELL_HANDLER(121, "MPProfileNameEntry.fng", HandlerNameEntry)
    SHELL_HANDLER(122, "Level01.fng", HandlerLevelMenu)
    SHELL_HANDLER(123, "Level02.fng", HandlerLevelMenu)
    SHELL_HANDLER(124, "Level03.fng", HandlerLevelMenu)
    SHELL_HANDLER(125, "Level04.fng", HandlerLevelMenu)
    SHELL_HANDLER(126, "Level05.fng", HandlerLevelMenu)
    SHELL_HANDLER(127, "Level06.fng", HandlerLevelMenu)
    SHELL_HANDLER(128, "Level07.fng", HandlerLevelMenu)
    SHELL_HANDLER(129, "Level08.fng", HandlerLevelMenu)
    SHELL_HANDLER(130, "Level09.fng", HandlerLevelMenu)
    SHELL_HANDLER(131, "Level10.fng", HandlerLevelMenu)
    SHELL_HANDLER(132, "Level11.fng", HandlerLevelMenu)
    SHELL_HANDLER(133, "MainMenu.fng", HandlerMainMenu)
    SHELL_HANDLER(134, "SaveProfileKeyboard.fng", HandlerNameEntry)
    SHELL_HANDLER(135, "ControllerBackground.fng", HandlerControllerLayout)
    SHELL_HANDLER(136, "MPControllerBackground.fng", HandlerControllerLayout)
    SHELL_HANDLER(137, "MPControllerLayout.fng", HandlerControllerLayout)
    SHELL_HANDLER(138, "CoopTempLaunch.fng", HandlerCoopTempLaunch)
    SHELL_HANDLER(139, "SpecialFeatures.fng", HandlerSpecialFeatures)
    SHELL_HANDLER(140, "LettersFromHome.fng", HandlerMovieMenu)
    SHELL_HANDLER(141, "Animatics.fng", HandlerMovieMenu)
    SHELL_HANDLER(142, "HistoricalMovies.fng", HandlerMovieMenu)
    SHELL_HANDLER(143, "VeteranInterviews.fng", HandlerMovieMenu)
    SHELL_HANDLER(144, "Coop4WaySplit.fng", HandlerCoop4WaySplit)
    SHELL_HANDLER(145, "CoopSelectProfile.fng", HandlerCoopProfile)
    SHELL_HANDLER(146, "CoopGameOptions.fng", HandlerCoopGameOptions)
    SHELL_HANDLER(147, "LoadGameOverlay.fng", HandlerLoadGame)
    SHELL_HANDLER(148, "MPLoadGameOverlay.fng", HandlerLoadGame)
    SHELL_HANDLER(149, "Bonus_overlay.fng", HandlerBonusOptions)
    SHELL_HANDLER(150, "StatsScreen.fng", HandlerStatsScreen)
    SHELL_HANDLER(151, "CoopStatsScreen.fng", HandlerStatsScreen)
    SHELL_HANDLER(152, "Map_overlay.fng", HandlerMapOverlay)
    SHELL_HANDLER(153, "CoopMapOverlay.fng", HandlerMapOverlay)
    SHELL_HANDLER(154, "Medals_overlay.fng", HandlerMedalsOverlay)
    SHELL_HANDLER(155, "VirtualKeyboard.fng", HandlerPasswordEntry)
    SHELL_HANDLER(156, "LanguageSelection.fng", HandlerLanguageMenu)
    SHELL_HANDLER(157, "LanguageSelectionPS2.fng", HandlerLanguageMenu)
    SHELL_HANDLER(158, "Online_overlay.fng", HandlerOnlineOptions)
    SHELL_HANDLER(159, "SaveProfile.fng", HandlerSaveProfile)
    SHELL_HANDLER(160, "SaveNewProfile.fng", HandlerSaveProfile)
    SHELL_HANDLER(161, "SaveOptionsProfile.fng", HandlerSaveProfile)
    SHELL_HANDLER(162, "SaveConfirmProfile.fng", HandlerSaveProfile)
    SHELL_HANDLER(163, "OnlineVirtualKeyboard.fng", HandlerOnlineKeyboard)
    SHELL_HANDLER(164, "FavoritesScreen.fng", HandlerOnlineFavorites)
    SHELL_HANDLER(165, "MainMenuWarning.fng", PackageHandlerMain)
    SHELL_HANDLER(166, "CoopMainMenuWarning.fng", PackageHandlerMain)
    SHELL_HANDLER(167, "OnlineConfWarning.fng", HandlerOnlineNetConfWarning)
    SHELL_HANDLER(168, "OnlineLauncher.fng", HandlerOnlineNetConfWarning)
    SHELL_HANDLER(169, "InvalidLoad.fng", HandlerSaveSlotBase)
    SHELL_HANDLER(171, "CustomController2.fng", HandlerCustomController)
    SHELL_HANDLER(172, "MPCustomControllerOverlay.fng", HandlerCustomController)
    SHELL_HANDLER(173, "ScoreOverlay.fng", HandlerStatsScreen)
    SHELL_HANDLER(174, "MPScoreOverlay.fng", HandlerStatsScreen)
    SHELL_HANDLER(175, "Audio.fng", HandlerAudioConfig)
    SHELL_HANDLER(176, "MPAudio.fng", HandlerAudioConfig)
    SHELL_HANDLER(177, "HUD.fng", HandlerHUDPreferences)
    SHELL_HANDLER(178, "MPHUD.fng", HandlerHUDPreferences)
    SHELL_HANDLER(179, "Preferences.fng", HandlerPausePreferences)
    SHELL_HANDLER(180, "MPPreferences.fng", HandlerPausePreferences)
    SHELL_HANDLER(181, "ObjectivesOverlay.fng", HandlerPausePreferences)
    SHELL_HANDLER(182, "LoadRestart.fng", HandlerPausePreferences)
    SHELL_HANDLER(183, "MPLoadRestart.fng", HandlerPausePreferences)
    SHELL_HANDLER(184, "ConfirmRestart.fng", HandlerPausePreferences)
    SHELL_HANDLER(185, "MPConfirmRestart.fng", HandlerPausePreferences)
    SHELL_HANDLER(186, "ConfirmQuit.fng", HandlerPausePreferences)
    SHELL_HANDLER(187, "MPConfirmQuit.fng", HandlerPausePreferences)
    SHELL_HANDLER(188, "Notes.fng", HandlerPausePreferences)
    SHELL_HANDLER(189, "MPOutroExit.fng", HandlerPauseOutro)
    SHELL_HANDLER(190, "MPConfirmToSetup.fng", HandlerPausePreferences)
    SHELL_HANDLER(191, "OutroSaveMenu.fng", HandlerPauseOutro)
    SHELL_HANDLER(192, "OutroSaveMenuCoop.fng", HandlerPauseOutroCoop)
    SHELL_HANDLER(193, "OutroBlank.fng", HandlerPauseOutro)
    SHELL_HANDLER(194, "EndOfLevelSummary.fng", HandlerStatsScreen)
    SHELL_HANDLER(195, "BriefingOverlay.fng", HandlerPauseBriefingOverlay)
    SHELL_HANDLER(196, "MPBriefingOverlay.fng", HandlerPauseBriefingOverlay)
    SHELL_HANDLER(197, "HistoryOverlay.fng", HandlerPauseBriefingOverlay)
    SHELL_HANDLER(198, "SaveSlotSelect.fng", HandlerSaveSlotSelect)
    SHELL_HANDLER(199, "ConfirmOverwriteSlot.fng", HandlerSaveSlotSelect)
    SHELL_HANDLER(200, "LoadSlotSelect.fng", HandlerLoadSlotSelect)
    SHELL_HANDLER(201, "CoopProfileNameEntry.fng", HandlerNameEntry)
    SHELL_HANDLER(202, "MPLeaderboardOverlay.fng", HandlerLeaderboard)
    SHELL_HANDLER(203, "MPLeaderboardOverlayTeam.fng", HandlerLeaderboard)
    SHELL_HANDLER(204, "MPLeaderboard.fng", HandlerLeaderboard)
    SHELL_HANDLER(205, "MPOutroLeaderBoard.fng", HandlerLeaderboard)
    SHELL_HANDLER(206, "ConfirmLoad.fng", HandlerLoadSlotSelect)
    SHELL_HANDLER(210, "CoopLevel01.fng", HandlerLevelMenu)
    SHELL_HANDLER(211, "CoopLevel02.fng", HandlerLevelMenu)
    SHELL_HANDLER(212, "CoopLevel03.fng", HandlerLevelMenu)
    SHELL_HANDLER(213, "CoopLevel04.fng", HandlerLevelMenu)
    SHELL_HANDLER(214, "CoopLevel05.fng", HandlerLevelMenu)
    SHELL_HANDLER(215, "CoopLevel06.fng", HandlerLevelMenu)
    SHELL_HANDLER(216, "CoopLevel07.fng", HandlerLevelMenu)
    SHELL_HANDLER(217, "CoopLevel08.fng", HandlerLevelMenu)
    SHELL_HANDLER(218, "CoopLevel09.fng", HandlerLevelMenu)
    SHELL_HANDLER(219, "CoopLevel10.fng", HandlerLevelMenu)
    SHELL_HANDLER(220, "CoopLevel11.fng", HandlerLevelMenu)
    SHELL_HANDLER(221, "CoopTwoPlayerCampaign.fng", Handler_2P_Menu)
    if (!strcasecmp("CoopMapOverlay.fng", name)) {
        handler = new ("source/UserInterface/shellFactory.cpp:222") HandlerMapOverlay;
        DebugMsg("**SHELLFACTORY: Creating handler for package %s\n", name);
    } else {
        DebugMsg("**SHELLFACTORY: Coudln't find handler for package %s.\n", name);
    }
    return handler;
}

void ShellFactory::DestroyPackageHandler(PackageHandler *handler) {
    delete handler;
}
