// AI-assisted GR8E69 reconstruction. See docs/research/handler-movies.md.
#include "ShellManager.h"
#include "QuickMemcardScan.h"
#include "Shell.h"

#include "CardHandle.h"
extern CardHandle g_hMemoryCard;

int PackageHandler::HandleFEngQueries(unsigned int event, FEObject *) {
    if (event == FEHashUpper("Query Game Profiles Exist")) {
        QuickMemcardScan scan;
        g_Shell.profilesFound = 0;
        g_hMemoryCard->ScanVisibly(scan, -1);
        if (g_Shell.profilesFound)
            engine->QueueMessage(FEHashUpper("Game Profiles Exist"), 0, package, (FEObject *)-3, 0);
        else
            engine->QueueMessage(FEHashUpper("Game No Profiles"), 0, package, (FEObject *)-3, 0);
    } else if (event == FEHashUpper("Query Game Online Capable"))
        engine->QueueMessage(FEHashUpper("Game Not Online Capable"), 0, package, (FEObject *)-3, 0);
    else if (event == FEHashUpper("Query Special Features Exist"))
        engine->QueueMessage(FEHashUpper("Game No Special Features"), 0, package, (FEObject *)-3, 0);
    else if (event == FEHashUpper("Game Query Console Type"))
        engine->QueueMessage(FEHashUpper("Game GC"), 0, package, (FEObject *)-3, 0);
    return 0;
}
