// Adapted from Frontline src/ea/sfilter.c (CC0) with Codex. See docs/research/frontline-audio.md.
struct SFILTER {
    char field0[8];
    SFILTER* in[2];
    SFILTER* out[2];
    unsigned short priority;
    unsigned char connected;
};

extern "C" void SFILTER_remove(SFILTER** list, SFILTER* filter) {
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
