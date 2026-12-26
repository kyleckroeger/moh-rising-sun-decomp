// CSkyBox's destructor, which holds the class table, and its visibility queries.
#include "SkyBox.h"

CSkyBox::~CSkyBox() {
    screen->SetClear(true);
}

int CSkyBox::IsVisible(CDrawContext &) const {
    return 1;
}

unsigned int CSkyBox::IsDrawEnabled() const {
    return enabled;
}
