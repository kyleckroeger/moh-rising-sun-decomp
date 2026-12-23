// AI-assisted exit-callback registration; see docs/research/card-interface-lifecycle.md.
extern void (*exitfunctions[64])();
extern "C" void REAL_addexit(void (*callback)()) {
    int i;
    for (i = 0; i < 64; i++) {
        if (exitfunctions[i] == callback)
            return;
    }
    for (i = 0; i < 64; i++) {
        if (exitfunctions[i] == 0) {
            exitfunctions[i] = callback;
            break;
        }
    }
}

extern "C" void REAL_removeexit(void (*callback)()) {
    for (int i = 0; i < 64; i++) {
        if (exitfunctions[i] == callback) {
            exitfunctions[i] = 0;
            break;
        }
    }
}
