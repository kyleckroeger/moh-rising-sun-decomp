// AI-assisted reconstruction from GR8E69. No function that uses these strings survives in the executable. They are
// in the string pool of every file that includes the character headers, between EAGL's and the volumes', so an
// ordinary inline that was never called held them. The function and its parameter are inferred.
#ifndef GAME_MORPH_NAMES_H
#define GAME_MORPH_NAMES_H

inline const char *MorphOperationName(int operation) {
    switch (operation) {
    case 0:
        return "PreMorph";
    case 1:
        return "Morph";
    case 2:
        return "ClearMorph";
    }
    return 0;
}

#endif
