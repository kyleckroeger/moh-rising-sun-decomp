#ifndef GAME_SCRIPT_BUILTINS_H
#define GAME_SCRIPT_BUILTINS_H

// Scoped view of the 16-byte GameCube runtime table, not the on-disc format.
// Names for accessed fields are reconstruction choices; unknown bytes stay opaque.
struct BuiltInFunctionStruct_ {
    void (*function)(int **, void *);
    int crc; // +4, used by BSBifuncInvalid and the table lookup.
    short field08;
    short stackAdjustment;
    short argumentCount;
    unsigned char unknown0e[2];
};

typedef BuiltInFunctionStruct_ BSBuiltinView;

class PopUpMessageHandler;

// Defined by bsbifunc.cpp, which stores them in this order.
extern BSBuiltinView *g_pBuiltInFunctions;
extern PopUpMessageHandler *g_pPopUpMessageHandler;
extern int g_CurrentHintPrompts[20];
extern int g_iCurrentBIFIndex;
extern int g_pNumBuiltInFunctions;

#endif
