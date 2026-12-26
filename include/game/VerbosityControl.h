#ifndef GAME_VERBOSITY_CONTROL_H
#define GAME_VERBOSITY_CONTROL_H
// The EAGL classes' message levels. Each class has a static sVerbosityControl, and some have a DEFAULT_BASE_VERBOSITY;
// both names are original. The type's name and its members are inferred: startup stores the class's level twice, then a
// one, and nothing in the game reads them.
namespace EAGL {
struct VerbosityControl {
    int first, second, enabled;
    VerbosityControl(int level) {
        first = level;
        second = level;
        enabled = 1;
    }
};
}
#endif
