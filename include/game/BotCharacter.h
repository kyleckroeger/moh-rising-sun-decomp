// AI-assisted reconstruction from GR8E69: a bot's skills. See docs/Behaviors.md.
#ifndef GAME_BOT_CHARACTER_H
#define GAME_BOT_CHARACTER_H
// Embedded in the bot at +0x1ac0, with its size up to the grenade pointer; the skills are read
// by the bot's decisions, and their meanings are not established.
class CBotCharacter {
public:
    CBotCharacter();
    void Init();
    float attributes[7];   // +0x00; all set to one value by Init.
    float aimSkill; // +0x1c
    float skills[7];       // +0x20
    float field3c; // Set to 1.0 when the bot is created.
    float burstSkill;      // +0x40, used to calculate burst duration and pause.
    float field44; // Used in strafe timing and grenade awareness.
    float field48;         // +0x48
    int field4c;           // +0x4c
    int field50;           // +0x50
    float field54;         // +0x54
    float field58;         // +0x58
};
#endif
