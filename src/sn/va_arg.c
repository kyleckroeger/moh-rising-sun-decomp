// AI-assisted adaptation of PrimeDecomp/prime, extern/sdk/runtime/__va_arg.c.
// See src/dolphin/LICENSE.PrimeDecomp and docs/research/sn-runtime-layout.md.
#include <stdarg.h>

typedef enum {
  ARGPOINTER,
  WORD,
  DOUBLEWORD,
  REAL,
  ALIGNED16,
} _va_arg_type;

#define ALIGN(addr, amount) (((unsigned int)(addr) + ((amount)-1)) & ~((amount)-1))

void* __va_arg(va_list ap, unsigned char type) {
  char* addr;
  char* curGprPtr = &(ap->gpr);
  int curGpr = ap->gpr;
  int max = 8;
  int size = 4;
  int inc = 1;
  int even = 0;
  int fprOffset = 0;
  int regSize = 4;

  if (type == ALIGNED16) {
    addr = (char*)ALIGN(ap->input_arg_area, 16);
    ap->input_arg_area = addr + 16;
    return addr;
  }
  if (type == REAL) {
    curGprPtr = &(ap->fpr);
    curGpr = ap->fpr;
    size = 8;
    fprOffset = 8 * 4;
    regSize = 8;
  }
  if (type == DOUBLEWORD) {
    size = 8;
    max = max - 1;
    if (curGpr & 1)
      even = 1;
    inc = 2;
  }
  if (curGpr < max) {
    curGpr += even;
    addr = ap->reg_save_area + fprOffset + (curGpr * regSize);
    *curGprPtr = curGpr + inc;
  } else {
    *curGprPtr = 8;
    addr = ap->input_arg_area;
    addr = (char*)ALIGN(addr, size);
    ap->input_arg_area = addr + size;
  }
  if (type == ARGPOINTER)
    addr = *((char**)addr);

  return addr;
}
