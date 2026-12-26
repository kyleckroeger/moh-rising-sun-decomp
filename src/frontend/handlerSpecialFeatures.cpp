// AI-assisted GR8E69 reconstruction; see docs/research/frontend-screens.md.
#include "FEString.h"
#include "FESimpleImage.h"
#include "profile.h"
#include <map>
#include "PackageHandlers.h"

// Symbol-backed private cache storage, retained externally in the original image.
int HandlerSpecialFeatures::HandleEvent(unsigned int event, FEObject *object, unsigned long) {
    static unsigned long uSETUPMENU = FEHashUpper("Setup Menu");
    static unsigned long uPLAYCREDITS = FEHashUpper("Play Credits Movie");
    if (event == uSETUPMENU) SetProfileNameOnScreen(0);
    HandleMovieEvent(event, object); return 0;
}
