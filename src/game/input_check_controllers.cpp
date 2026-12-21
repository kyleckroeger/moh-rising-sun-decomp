// AI-assisted partial reconstruction from GR8E69. See docs/research/gameplay-linking.md.
#if defined(DECOMP_COMPARE)
#include "Shell.h"
#include "ShellManager.h"

int CInputManager::CheckControllers(bool changedOnly) {
    if (changedOnly && !stateChanged)
        return GetNumDevices();
    if (controllerChecksEnabled) {
        int count = 0;
        unsigned char ports = GetNumPorts();
        for (int i = 0; count < 4 && i < ports; ++i) {
            if (IsActive(i)) {
                SetController(count, i);
                ++count;
            }
        }
        for (int i = count; i < 4; ++i)
            SetController(i, -1);
        g_Shell.SetNumberJoyPads(GetNumDevices());
    }
    return GetNumDevices();
}
#endif
