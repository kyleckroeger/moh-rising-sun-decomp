// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#ifndef GAME_OBJ_CREATE_FIELDS_H
#define GAME_OBJ_CREATE_FIELDS_H
// The original objcreate.cpp shared these word-aligned strings. Taking a
// char pointer at the call site keeps ProDG from folding them into local pools.
static const char hitPoints[12] __attribute__((section(".rodata.hit_points"), aligned(4))) = "HitPoints";
static const char weapon1[12] __attribute__((section(".rodata.weapon_slots"), aligned(4))) = "WeaponSlot1";
static const char weapon2[12] __attribute__((section(".rodata.weapon_slots"), aligned(4))) = "WeaponSlot2";
static const char weapon3[12] __attribute__((section(".rodata.weapon_slots"), aligned(4))) = "WeaponSlot3";
static const char missingChild[84] __attribute__((section(".rodata.mechanic"), aligned(4))) =
    "SOON TO BE ERROR! Mechanic at x: %d  y: %d  z: %d  has no child script.  Thats bad\n";
static const char repeatMissingChild[96] __attribute__((section(".rodata.mechanic"), aligned(4))) =
    "(repeated for importance)! Mechanic at x: %d  y: %d  z: %d  has no child script.  Thats bad\n";

#endif
