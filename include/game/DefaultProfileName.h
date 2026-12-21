#ifndef GAME_DEFAULT_PROFILE_NAME_H
#define GAME_DEFAULT_PROFILE_NAME_H
// Shared by the two reset paths in GameSettings.cpp.
static const char defaultProfileName[] __attribute__((section(".rodata.default"))) = "DEFAULT";
#endif
