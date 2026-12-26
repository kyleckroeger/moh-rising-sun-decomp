// packageHandler.cpp's scripts and movie events. See packageHandler.cpp for why the file is in parts, and
// docs/research/handler-movies.md.
#include "FEString.h"
#include "FEGroup.h"
#include "FESimpleImage.h"
#include "profile.h"
#include <map>
#include "FEImage.h"
#include <string.h>
#include "FEngine.h"
#include "FEScript.h"
#include "ShellManager.h"
#include "PackageHandlers.h"

int PackageHandler::SetScript(FEPackage *package, const char *name, const char *script) {
    FEString *object = (FEString *)package->FindObjectByName(name);
    if (!object) return -1;
    FEScript *found = object->FindScript(FEHashUpper(script));
    if (!found) return -2;
    object->SetCurrentScript(found);
    object->flags |= 0x00400000;
    return 0;
}
int PackageHandler::SetScript(FEPackage *package, unsigned long hash, const char *script) {
    FEString *object = (FEString *)package->FindObjectByHash(hash);
    if (!object) return -1;
    FEScript *found = object->FindScript(FEHashUpper(script));
    if (!found) return -2;
    object->SetCurrentScript(found);
    object->flags |= 0x00400000;
    return 0;
}

// Keep the original dispatch groups. A match in levels 1 or 2 skips
// directly to level 3. Later levels are each checked independently.
int PackageHandler::HandleMovieEvent(unsigned int event, FEObject *) {
    if (event == FEHashUpper("Play L1 Letter"))
        g_Shell.PlayMovie((EMovieType)3, 1, true);
    else if (event == FEHashUpper("Play L1 Veteran"))
        g_Shell.PlayMovie((EMovieType)1, 1, true);
    else if (event == FEHashUpper("Play L1 Anim"))
        g_Shell.PlayMovie((EMovieType)2, 1, true);
    else if (event == FEHashUpper("Play L1 Historical"))
        g_Shell.PlayMovie((EMovieType)0, 1, true);
    else if (event == FEHashUpper("Play L2 Letter"))
        g_Shell.PlayMovie((EMovieType)3, 2, true);
    else if (event == FEHashUpper("Play L2 Veteran"))
        g_Shell.PlayMovie((EMovieType)1, 2, true);
    else if (event == FEHashUpper("Play L2 Anim"))
        g_Shell.PlayMovie((EMovieType)2, 2, true);
    else if (event == FEHashUpper("Play L2 Historical"))
        g_Shell.PlayMovie((EMovieType)0, 2, true);

    if (event == FEHashUpper("Play L3 Letter"))
        g_Shell.PlayMovie((EMovieType)3, 3, true);
    else if (event == FEHashUpper("Play L3 Veteran"))
        g_Shell.PlayMovie((EMovieType)1, 3, true);
    else if (event == FEHashUpper("Play L3 Anim"))
        g_Shell.PlayMovie((EMovieType)2, 3, true);
    else if (event == FEHashUpper("Play L3 Historical"))
        g_Shell.PlayMovie((EMovieType)0, 3, true);

    if (event == FEHashUpper("Play L4 Letter"))
        g_Shell.PlayMovie((EMovieType)3, 4, true);
    else if (event == FEHashUpper("Play L4 Veteran"))
        g_Shell.PlayMovie((EMovieType)1, 4, true);
    else if (event == FEHashUpper("Play L4 Anim"))
        g_Shell.PlayMovie((EMovieType)2, 4, true);
    else if (event == FEHashUpper("Play L4 Historical"))
        g_Shell.PlayMovie((EMovieType)0, 4, true);

    if (event == FEHashUpper("Play L5 Letter"))
        g_Shell.PlayMovie((EMovieType)3, 5, true);
    else if (event == FEHashUpper("Play L5 Veteran"))
        g_Shell.PlayMovie((EMovieType)1, 5, true);
    else if (event == FEHashUpper("Play L5 Anim"))
        g_Shell.PlayMovie((EMovieType)2, 5, true);
    else if (event == FEHashUpper("Play L5 Historical"))
        g_Shell.PlayMovie((EMovieType)0, 5, true);

    if (event == FEHashUpper("Play L6 Letter"))
        g_Shell.PlayMovie((EMovieType)3, 6, true);
    else if (event == FEHashUpper("Play L6 Veteran"))
        g_Shell.PlayMovie((EMovieType)1, 6, true);
    else if (event == FEHashUpper("Play L6 Anim"))
        g_Shell.PlayMovie((EMovieType)2, 6, true);
    else if (event == FEHashUpper("Play L6 Historical"))
        g_Shell.PlayMovie((EMovieType)0, 6, true);

    if (event == FEHashUpper("Play L7 Letter"))
        g_Shell.PlayMovie((EMovieType)3, 7, true);
    else if (event == FEHashUpper("Play L7 Veteran"))
        g_Shell.PlayMovie((EMovieType)1, 7, true);
    else if (event == FEHashUpper("Play L7 Anim"))
        g_Shell.PlayMovie((EMovieType)2, 7, true);
    else if (event == FEHashUpper("Play L7 Historical"))
        g_Shell.PlayMovie((EMovieType)0, 7, true);

    if (event == FEHashUpper("Play L8 Letter"))
        g_Shell.PlayMovie((EMovieType)3, 8, true);
    else if (event == FEHashUpper("Play L8 Veteran"))
        g_Shell.PlayMovie((EMovieType)1, 8, true);
    else if (event == FEHashUpper("Play L8 Anim"))
        g_Shell.PlayMovie((EMovieType)2, 8, true);
    else if (event == FEHashUpper("Play L8 Historical"))
        g_Shell.PlayMovie((EMovieType)0, 8, true);

    if (event == FEHashUpper("Play L9 Letter"))
        g_Shell.PlayMovie((EMovieType)3, 9, true);
    else if (event == FEHashUpper("Play L9 Veteran"))
        g_Shell.PlayMovie((EMovieType)1, 9, true);
    else if (event == FEHashUpper("Play L9 Anim"))
        g_Shell.PlayMovie((EMovieType)2, 9, true);
    else if (event == FEHashUpper("Play L9 Historical"))
        g_Shell.PlayMovie((EMovieType)0, 9, true);

    if (event == FEHashUpper("Play L10 Letter"))
        g_Shell.PlayMovie((EMovieType)3, 10, true);
    else if (event == FEHashUpper("Play L10 Veteran"))
        g_Shell.PlayMovie((EMovieType)1, 10, true);
    else if (event == FEHashUpper("Play L10 Anim"))
        g_Shell.PlayMovie((EMovieType)2, 10, true);
    else if (event == FEHashUpper("Play L10 Historical"))
        g_Shell.PlayMovie((EMovieType)0, 10, true);
    else if (event == FEHashUpper("Play Demo Movie")) {
        // This handler consumes the demo event without starting playback.
    } else if (event == FEHashUpper("Play Credits Movie"))
        g_Shell.PlayMovie(&g_Shell.movies.credits, true);
    return 0;
}
