// Codex-assisted adaptation from Frontline src/game/compartment.cpp (CC0).
// See docs/research/frontline-mid.md for GR8E69 evidence.
#include "Compartment.h"
#include "Toilet.h"

extern CCompartment g_GlobalCpt;
extern int g_SharedCompartmentSize;

void CCompartment::LoadShared() {
    g_GlobalCpt.primerTable = 0;
    LevelFileContentsStruct_ *header = TLT_FindNextResourceByType((TLTResourceID)5, 0);
    if (!header)
        return;
    LevelFileContentsStruct_ *db = TLT_FindNextResourceByType((TLTResourceID)4, 0);
    if (!db)
        return;
    const char *databaseName = (const char *)db->data[0]->value;
    g_GlobalCpt.primerTable = (CPTHeader *)TLT_LoadFileFromLevelBigFile(
        (const char *)header->data[0]->value, &g_SharedCompartmentSize);
    g_GlobalCpt.database = (CDB *)TLT_LoadFileFromLevelBigFile(databaseName, 0);
    g_GlobalCpt.Init(0);
    g_GlobalCpt.collisionVolume.Init(g_GlobalCpt.database);
    CSurfaceType::InitClass(g_GlobalCpt.database, *(CDB **)g_GlobalCpt.unknown_b0);
}
