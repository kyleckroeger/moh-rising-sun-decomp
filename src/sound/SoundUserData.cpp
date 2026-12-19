// AI-assisted reconstruction from GR8E69. See docs/research/sound-controls.md.
#include "SceneObjects.h"

struct SNDUSERDATACBINFO {
    int type;
    unsigned char *data;
    unsigned int size;
    int handle;
};
extern CSoldierObject *g_objSound;
extern int g_bDisableSound;

static void _userdata_client(SNDUSERDATACBINFO *info) {
    if (g_bDisableSound || !info->data || info->type != 1) return;
    unsigned char *start = info->data;
    unsigned char *chunk = start;
    if (*(unsigned int *)chunk == 0x5350494c) {
        g_objSound->SetFaceAnimationState(*(unsigned short *)(chunk + 4), info->handle);
        return;
    }
    while ((unsigned int)chunk - info->size < (unsigned int)start) {
        switch (*(unsigned int *)chunk) {
        // Zero takes the same exit as any other unknown tag.
        case 0: return;
        case 0x4e59534c:
            g_objSound->SetFaceAnimationState(*(unsigned short *)(chunk + 10), info->handle);
            break;
        case 0x54425553: break;
        default: return;
        }
        chunk += *(unsigned int *)(chunk + 4);
    }
}
