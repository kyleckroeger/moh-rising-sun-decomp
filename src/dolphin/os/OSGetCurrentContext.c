// AI-assisted adaptation of Frontline v1.0, dolsdk2001/os/OSContext.c.
// Attribution and GR8E69 changes in docs/research/frontline-library.md.
#include <dolphin.h>
#include <dolphin/os.h>
#include "__os.h"
volatile OSContext* __OSCurrentContext AT_ADDRESS(OS_BASE_CACHED | 0x00D4);

OSContext* OSGetCurrentContext(void) {
  return (OSContext*)__OSCurrentContext;
}
