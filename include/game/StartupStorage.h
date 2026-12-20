// AI-assisted reconstruction. See docs/Startup.md.
#ifndef GAME_STARTUP_STORAGE_H
#define GAME_STARTUP_STORAGE_H

// Placement construction on an existing object slot. Unlike general allocation,
// a reference to the file's named storage always supplies a valid address.
struct StartupStorage {
    void *address;

    template <class T> explicit StartupStorage(T &object) : address(&object) {}
};

inline void *operator new(unsigned int, StartupStorage slot) { return slot.address; }

#endif
