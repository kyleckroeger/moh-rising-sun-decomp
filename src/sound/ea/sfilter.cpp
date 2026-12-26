// Mixer filter chains (sfilter.c): insert a stage by priority, remove one, and connect two stages' ports.
// Adapted from the Frontline decompilation's src/ea/sfilter.c (CC0); see docs/research/frontline-audio.md.
#include "SNDFilter.h"

extern "C" {

void SFILTER_add(SFILTER** list, SFILTER* filter) {
    SFILTER* prev = 0;
    SFILTER* cur;

    for (cur = *list; cur && cur->priority < filter->priority; cur = cur->in[0])
        prev = cur;
    filter->in[0] = cur;
    if (cur)
        cur->out[0] = filter;
    if (!prev) {
        *list = filter;
    } else {
        prev->in[0] = filter;
        filter->out[0] = prev;
    }
}

void SFILTER_remove(SFILTER** list, SFILTER* filter) {
    SFILTER* prev = *list;

    if (filter == prev) {
        *list = prev->in[0];
        return;
    }

    // Keep the initial link check and each cursor advance as single passes.
    // The original tests the loaded input and the cursor separately.
    SFILTER* cur;
    SFILTER* input;
    bool end;
    do {
        SFILTER* first = prev->in[0];
        end = !first;
        cur = first;
    } while (false);
    if (end)
        return;
    if (cur != filter) {
        do {
            prev = cur;
            do {
                input = prev->in[0];
                if (!input)
                    return;
                cur = input;
            } while (false);
        } while (input != filter);
    }
    if (!cur)
        return;
    if (cur == filter) {
        filter = filter->in[0];
        if (filter)
            filter->out[0] = prev;
        input = prev->in[0]->in[0];
        prev->in[0] = input;
    }
}

int SFILTER_connect(SFILTER* source, SFILTER* dest, int output, int input) {
    if (output == 1 && input == 1 && !dest->in[0]) {
        source->out[0] = dest;
        dest->in[0] = source;
        dest->port = 1;
        return 0;
    }
    if (output == 1 && input == 2 && !dest->in[1]) {
        source->out[0] = dest;
        dest->in[1] = source;
        dest->port = 1;
        return 0;
    }
    if (output == 2 && input == 1 && !dest->in[0]) {
        source->out[1] = dest;
        dest->in[0] = source;
        dest->port = 2;
        return 0;
    }
    if (output == 2 && input == 2 && !dest->in[1]) {
        source->out[1] = dest;
        dest->in[1] = source;
        dest->port = 2;
        return 0;
    }
    return -1;
}
}
