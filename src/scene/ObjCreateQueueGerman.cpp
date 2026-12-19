// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "ObjCreate.h"

void QueueCreateGerman(TriggerObject *trigger, int index, int value) {
    static int guysLostCount = 0;
    g_pGermanCreationQueue[g_iGermanCreationQueueTailIndex].trigger = trigger;
    g_pGermanCreationQueue[g_iGermanCreationQueueTailIndex].index = index;
    g_pGermanCreationQueue[g_iGermanCreationQueueTailIndex].value08 = value;
    g_pGermanCreationQueue[g_iGermanCreationQueueTailIndex].wait = 0;
    g_iNumGermansQueuedThisFrame++;
    g_iGermanCreationQueueTailIndex++;
    g_iGermanCreationQueueTailIndex = g_iGermanCreationQueueTailIndex > 14 ? 0 : g_iGermanCreationQueueTailIndex;
    if (g_iGermanCreationQueueTailIndex == g_iGermanCreationQueueHeadIndex) {
        guysLostCount++;
        g_iNumberOfEnemiesSpawned--;
        g_iGermanCreationQueueTailIndex--;
        g_iGermanCreationQueueTailIndex = g_iGermanCreationQueueTailIndex < 0 ? 14 : g_iGermanCreationQueueTailIndex;
        g_pGermanCreationQueue[g_iGermanCreationQueueTailIndex].trigger = 0;
        g_pGermanCreationQueue[g_iGermanCreationQueueTailIndex].index = -1;
        g_pGermanCreationQueue[g_iGermanCreationQueueTailIndex].value08 = 0;
        g_pGermanCreationQueue[g_iGermanCreationQueueTailIndex].wait = 0;
    } else {
        guysLostCount = 0;
    }
}
