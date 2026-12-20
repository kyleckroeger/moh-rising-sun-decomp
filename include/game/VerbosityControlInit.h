// AI-assisted GR8E69 startup view of EAGL sVerbosityControl.
// Only the three initialized words are known. Field names are descriptive.
#ifndef GAME_VERBOSITY_CONTROL_INIT_H
#define GAME_VERBOSITY_CONTROL_INIT_H
struct VerbosityControlView {
    int first, second, enabled;

    void initialize(int level) {
        first = level;
        second = level;
        enabled = 1;
    }
};
#endif
