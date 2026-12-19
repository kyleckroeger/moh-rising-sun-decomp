// Codex-assisted adaptation from Frontline src/game/UserInterface.cpp (CC0).
// See docs/research/frontline-mid.md for GR8E69 evidence.
#include "Font.h"
#include "Screen.h"
#include "GameSettings.h"
#include "SoundPlaybackInit.h"
#include <string.h>

extern int g_bCoopMultiplayer;
unsigned int GetStringCRC(const char *);

struct XFilesState {
    char landmark[64];            // +0x000
    char timestamp[64];           // +0x040
    char landmarkDisplayText[64]; // +0x080
    char timestampDisplayText[64]; // +0x0c0
    float alpha;                  // +0x100
    float frame;                  // +0x104
    int landmarkMarker;           // +0x108
    int timestampMarker;          // +0x10c
    int displayLandmark;          // +0x110
    int displayTimestamp;         // +0x114
    int doneParsingLandmark;      // +0x118
    int doneParsingTimestamp;     // +0x11c
    int doneFading;               // +0x120
    int doneShowing;              // +0x124
};
extern XFilesState XFiles;
extern CFont *timestampFont;

static inline void SetAlias(SoundAliasEvent &event, const char *name) { event.alias = GetStringCRC(name); }

void DisplayLandmarkStamp(float dt) {
    static float frame = 0.0f;
    float x = 40.0f;
    float y = 296.0f * CScreen::m_sHeightScale;
    if (g_bCoopMultiplayer && (g_GameSettings.profile->field_32074 & 0x10000000)) {
        x += -10.0f;
        y += -20.0f;
    }
    if (!XFiles.landmark[0]) {
        XFiles.displayTimestamp = 1;
        XFiles.doneParsingLandmark = 1;
        return;
    }
    timestampFont->DrawText(x, y, XFiles.landmarkDisplayText);
    if (!XFiles.doneParsingLandmark) {
        if (!(frame <= 0.028f)) {
            int length = strlen(XFiles.landmark);
            if (XFiles.landmarkMarker > length) {
                XFiles.landmarkMarker = length;
                XFiles.displayTimestamp = 1;
                XFiles.doneParsingLandmark = 1;
            }
            memcpy(XFiles.landmarkDisplayText, XFiles.landmark, XFiles.landmarkMarker);
            frame = 0.0f;
            ++XFiles.landmarkMarker;
            if ((unsigned int)XFiles.timestampMarker % 2 == 0) {
                SoundAliasEvent event;
                SetAlias(event, "Typewriter");
                event.SendEvent();
            }
        } else {
            frame += 0.016683351f * dt;
        }
    }
}

void DisplayTimeStamp(float dt) {
    static float frame = 0.0f;
    float x = 40.0f;
    float y = 316.0f * CScreen::m_sHeightScale;
    if (g_bCoopMultiplayer && (g_GameSettings.profile->field_32074 & 0x10000000)) {
        x += -10.0f;
        y += -20.0f;
    }
    if (!XFiles.timestamp[0]) {
        XFiles.doneParsingTimestamp = 1;
        return;
    }
    timestampFont->DrawText(x, y, XFiles.timestampDisplayText);
    if (!XFiles.doneParsingTimestamp) {
        if (!(frame <= 0.028f)) {
            int length = strlen(XFiles.timestamp);
            if (XFiles.timestampMarker > length) {
                XFiles.timestampMarker = length;
                XFiles.doneParsingTimestamp = 1;
            }
            memcpy(XFiles.timestampDisplayText, XFiles.timestamp, XFiles.timestampMarker);
            frame = 0.0f;
            ++XFiles.timestampMarker;
            if ((unsigned int)XFiles.timestampMarker % 2 == 0) {
                SoundAliasEvent event;
                SetAlias(event, "Typewriter");
                event.SendEvent();
            }
        } else {
            frame += 0.016683351f * dt;
        }
    }
}
