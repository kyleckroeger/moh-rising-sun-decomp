// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#include "StaticInitialization.h"
#include "PlacementNew.h"
#include "FEHash.h"

extern unsigned int g_uSlotLabels[20];

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        unsigned int *label = g_uSlotLabels;
        new (label) unsigned int(FEHashUpper("Label0"));
        ++label;
        new (label) unsigned int(FEHashUpper("Label1"));
        ++label;
        new (label) unsigned int(FEHashUpper("Label2"));
        ++label;
        new (label) unsigned int(FEHashUpper("Label3"));
        ++label;
        new (label) unsigned int(FEHashUpper("Label4"));
        ++label;
        new (label) unsigned int(FEHashUpper("Label5"));
        ++label;
        new (label) unsigned int(FEHashUpper("Label6"));
        ++label;
        new (label) unsigned int(FEHashUpper("Label7"));
        ++label;
        new (label) unsigned int(FEHashUpper("Label8"));
        ++label;
        new (label) unsigned int(FEHashUpper("Label9"));
        ++label;
        new (label) unsigned int(FEHashUpper("Label10"));
        ++label;
        new (label) unsigned int(FEHashUpper("Label11"));
        ++label;
        new (label) unsigned int(FEHashUpper("Label12"));
        ++label;
        new (label) unsigned int(FEHashUpper("Label13"));
        ++label;
        new (label) unsigned int(FEHashUpper("Label14"));
        ++label;
        new (label) unsigned int(FEHashUpper("Label15"));
        ++label;
        new (label) unsigned int(FEHashUpper("Label16"));
        ++label;
        new (label) unsigned int(FEHashUpper("Label17"));
        ++label;
        new (label) unsigned int(FEHashUpper("Label18"));
        ++label;
        new (label) unsigned int(FEHashUpper("Label19"));
    }
}

GAME_STARTUP("Instance__14CSaveSlotPopup");
