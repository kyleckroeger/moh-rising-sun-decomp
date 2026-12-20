// Included through PackageHandlers.h. See docs/research/menu-destructors.md.
#pragma interface
class HandlerMovieMenu : public PackageHandler {
  public:
    HandlerMovieMenu();
    int HandleEvent(unsigned int, FEObject *, unsigned long);
    EMovieType movieType; // +0x50
    union {
        struct {
            int available[9]; // +0x54
            unsigned long buttonHashes[11]; // +0x78
        };
        // The ten-button display pass also tests the first hash word.
        int displayFlags[10];
    };
};
