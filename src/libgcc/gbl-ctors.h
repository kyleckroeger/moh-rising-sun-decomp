/* AI-assisted GR8E69 target glue for the L__main variant. See docs/Libgcc.md. */
#ifndef GAME_GBL_CTORS_H
#define GAME_GBL_CTORS_H
typedef void (*func_ptr)(void);
extern func_ptr __CTOR_LIST__[];

/* An explicit count or a sentinel precedes the list. The last entry runs first. */
static inline void RunConstructors(void)
{
    unsigned int count = (unsigned int)__CTOR_LIST__[0];
    unsigned int i;
    if (count == (unsigned int)-1) {
        for (count = 0; __CTOR_LIST__[count + 1]; ++count) {}
    }
    for (i = count; i > 0; --i)
        __CTOR_LIST__[i]();
}

#define DO_GLOBAL_CTORS_BODY RunConstructors()
#endif
