#ifndef GAME_EAGL_DEPRECATED_H
#define GAME_EAGL_DEPRECATED_H
// The notice that EAGL's old functions print. The texts, their order and the names passed are original: they stand in the
// string pools of device.cpp and rendercontext.cpp, whose linker dropped the functions. The macro's name and the message
// level are inferred. It has to be a macro: each name stands between the texts, where an inline function would move it.
#define EAGL_DEPRECATED(old, version, replacement)                                                     \
    PrintMessage(0, "\n----------------------\n");                                                     \
    PrintMessage(0, "%s has been deprecated\n", old);                                                  \
    PrintMessage(0, "and will be removed in EAGL %s.  It has been replaced\n", version);               \
    PrintMessage(0, "by %s, so please change\n", replacement);                                         \
    PrintMessage(0, "your code over now so you won't get broken when the old function is removed.\n"); \
    PrintMessage(0, "----------------------\n\n")
#endif
