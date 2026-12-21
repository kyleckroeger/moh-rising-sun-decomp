// AI-assisted reconstruction from GR8E69 Screen.cpp. See docs/Rendering.md.
#include "LoopScreen.h"
#include "EAGLMaterial.h"

void *EAGL_new(unsigned int, const char *);
void EAGL_delete(void *, unsigned int);

void CScreenEAGL::MemInit() {
    EAGL::Device::SetNewOverride(EAGL_new);
    EAGL::Device::SetDeleteOverride(EAGL_delete);
}

extern int framecount asm("framecount.3030");

void MohGcVSyncCallback(unsigned long) {
    ++framecount;
    EAGL::Device::Get()->GetCurrentRenderContext();
    if (EAGLInternal::RenderContextPrivate::gDrawsDone && framecount > 1) {
        EAGL::Device::Get()->GetCurrentRenderContext()->privateMembers.ProcessEndFrame();
        framecount = 0;
    }
}
