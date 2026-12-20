// AI-assisted GR8E69 reconstruction. See docs/research/frontend-mp-options.md.
#include "ShellManager.h"
#include "GameSettings.h"
#include "PackageHandlers.h"

// The menu compares precomputed FE identifiers, including two runs of numbered cheats.
int ShellManager::CheckIfValidPassword(char *input) {
    int recognized = 1;
    unsigned long id = FEHashUpper(input);
    if (id == 0xcbd17f55UL) g_GameSettings.ActivateCheatNamed_All();
    else if (id == 0x5029cc54UL) g_GameSettings.ActivateCheatNamed_Unlock();
    else if (id == 0x896b7366UL) g_GameSettings.ActivateCheatNamed_BeatTheLevel();
    else if (id == 0x56fc368aUL) g_GameSettings.AddCheat(1);
    else if (id == 0x03368d06UL) g_GameSettings.AddCheat(0);
    else if (id == 0x037d5af2UL) g_GameSettings.AddCheat(2);
    else if (id == 0x2b9cc6f3UL) g_GameSettings.AddCheat(3);
    else if (id == 0x00197b3cUL) g_GameSettings.AddCheat(4);
    else if (id == 0x03c227ffUL) g_GameSettings.AddCheat(5);
    else if (id == 0x9482b86fUL) g_GameSettings.AddCheat(6);
    else if (id == 0xe869d98fUL) g_GameSettings.AddCheat(7);
    else if (id == 0x042e6e73UL) g_GameSettings.AddCheat(8);
    else if (id == 0x0281e98eUL) g_GameSettings.AddCheat(9);
    else if (id == 0x5206d3c8UL) g_GameSettings.AddCheat(10);
    else if (id == 0x027a32c7UL) g_GameSettings.AddCheat(12);
    else if (id == 0x027a32c8UL) g_GameSettings.AddCheat(13);
    else if (id == 0x027a32c9UL) g_GameSettings.AddCheat(14);
    else if (id == 0x027a32caUL) g_GameSettings.AddCheat(15);
    else if (id == 0x027a32cbUL) g_GameSettings.AddCheat(16);
    else if (id == 0x027a32ccUL) g_GameSettings.AddCheat(17);
    else if (id == 0x027a32cdUL) g_GameSettings.AddCheat(18);
    else if (id == 0x027a32ceUL) g_GameSettings.AddCheat(19);
    else if (id == 0x027a32cfUL) g_GameSettings.AddCheat(20);
    else if (id == 0x51c08bd7UL) g_GameSettings.AddCheat(21);
    else if (id == 0x51c08bd8UL) g_GameSettings.AddCheat(22);
    else if (id == 0x51c08bd9UL) g_GameSettings.AddCheat(23);
    else if (id == 0x51c08bdaUL) g_GameSettings.AddCheat(24);
    else if (id == 0x51c08bdbUL) g_GameSettings.AddCheat(25);
    else if (id == 0x51c08bdcUL) g_GameSettings.AddCheat(26);
    else if (id == 0x51c08bddUL) g_GameSettings.AddCheat(27);
    else if (id == 0x51c08bdeUL) g_GameSettings.AddCheat(28);
    else if (id == 0x51c08bdfUL) g_GameSettings.AddCheat(29);
    else if (id == 0x02df9e54UL) g_GameSettings.ActivateCheatNamed_HugeArms();
    else if (id == 0x51c08bf8UL) g_GameSettings.AddCheat(31);
    else recognized = 0;
    return recognized;
}
