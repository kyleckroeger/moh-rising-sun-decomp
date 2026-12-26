// AI-assisted reconstruction; the header name is a project choice. The one definition
// of global placement new, so that a file can include any headers that need it.
#ifndef GAME_PLACEMENTNEW_H
#define GAME_PLACEMENTNEW_H
// The compiler's <new>, when a unit using containers has already included it, defines its own.
#ifndef __NEW__
inline void *operator new(unsigned int, void *p) { return p; }
#endif

// Placement new for the values in list nodes. The original doesn't check the address there, as compilers do for the
// operator above. The type is inferred.
namespace dwi {
struct Place {
    void *address;
    Place(void *p) : address(p) {}
};
}
inline void *operator new(unsigned int, dwi::Place place) { return place.address; }
#endif
