// AI-assisted reconstruction from GR8E69 drivecheck.cpp: asking for the other game disc. The function and the enum's name
// come from the symbol; the enumerators are inferred from Moh3.cpp's two calls.
#ifndef GAME_SWAP_DISCS_H
#define GAME_SWAP_DISCS_H
enum GcSwapDiscsMode { SwapInitial, SwapNext };
int SwapDiscs(GcSwapDiscsMode);
#endif
