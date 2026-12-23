// AI-assisted GR8E69 reconstruction; see docs/research/frontend-screens.md.
#include "PackageHandlers.h"
int HandlerCoopGameOptions::GetNextEntryInSequence(int *sequence, unsigned int count, int direction, int current) {
    if (!count || !sequence) return current;
    int last = count - 1;
    int index = last, first = 0, step = -1;
    if (direction < 0) {
        index = 0;
        first = last;
        step = 1;
    }
    int result = sequence[first];
    while (index >= 0 && index <= last) {
        int value = sequence[index];
        if (current == value) break;
        result = value;
        index += step;
    }
    return result;
}
