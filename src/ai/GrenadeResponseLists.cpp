// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "GrenadeResponseLists.h"

static inline RespondingAIs::iterator FindResponse(RespondingAIs::iterator first, RespondingAIs::iterator last,
                                                  CGrenadeResponseBehavior *const &response) {
    RespondingAIs::iterator it = first;
    while (it != last) {
        if (*it == response)
            break;
        ++it;
    }
    return it;
}

void RemoveActiveResponse(CGrenadeResponseBehavior *response) {
    RespondingAIs::iterator it(0);
    it = FindResponse(g_RespondingAIs.begin(), g_RespondingAIs.end(), response);
    // The caller must have registered the response. There is no end check here.
    g_RespondingAIs.erase(it);
}

void CGrenadeResponseBehavior::Initialize() {
    g_ActiveGrenades.reserve(20);
    g_ActiveGrenades.clear();
    g_RespondingAIs.reserve(15);
    g_RespondingAIs.clear();
}

void CGrenadeResponseBehavior::Shutdown() {
    dwi::ResetList(g_ActiveGrenades);
    dwi::ResetList(g_RespondingAIs);
}
