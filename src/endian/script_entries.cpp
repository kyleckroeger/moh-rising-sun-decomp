// AI-assisted reconstruction from GR8E69. See docs/BPD.md.
#include "change_endian_impl.h"

struct BSCode_StateTableEntry_struct;
struct BSCode_EventHandlerEntry_struct;
struct BSCode_MessageHandlerEntry_struct;

template void ChangeEndian<char **>(char **&);
template void ChangeEndian<char *>(char *&);
template void ChangeEndian<BSCode_StateTableEntry_struct *>(BSCode_StateTableEntry_struct *&);
template void ChangeEndian<BSCode_EventHandlerEntry_struct *>(BSCode_EventHandlerEntry_struct *&);
template void ChangeEndian<BSCode_MessageHandlerEntry_struct *>(BSCode_MessageHandlerEntry_struct *&);
