# Frontend and movie source matches

These GR8E69 functions use their previous comparison profiles. The original
measurements in the linked research notes describe the earlier builds. The
current source units replace those comparisons in the reconstruction.

| Source unit | Functions | Code bytes | Matching detail |
| --- | ---: | ---: | --- |
| [frontend_SaveGameKeyboardPopup](save-popups.md) | 1 | 2,132 | The localization key buffer is reused for the text conversion after the initial format call. |
| [frontend_FEPackage](feng-lifecycle.md) | 1 | 1,144 | Handle positive track lengths first in both looping modes. The group case precedes the two list box cases. |
| [frontend_shellManager](../Frontend.md#shell-resources-and-drawing) | 1 | 824 | Keeping a reference to the local sprite reproduces the argument setup before `DrawQuadNoTex`. |
| [mainloop_intro_play](../GameLoop.md#movie-comparisons) | 1 | 596 | Both legal movie cases enable playback during loading before clearing the skip flag. |
| [frontend_packageHandlerEvents](frontend-screens.md) | 1 | 476 | The settings word is addressed through the multiplayer block. |
| [frontend_FEKeyTrack](feng-animation-lists.md) | 3 | 460 | Walk until there is no successor or the current key reaches the requested time. Insert after existing equal-time keys. |
| [fetypenode_fields](feng-packages.md) | 4 | 408 | The existing `FEMinList::AddTail` helper preserves the list-relative tail load. |
| [frontend_shellManagerScreens](frontend-screens.md) | 1 | 124 | Uses the same multiplayer block as the co-op handler. |

The two multiplayer paths load the profile pointer, add `0x3201c`, and
modify the word at offset `0x58`. They clear `0x40000000` and set
`0x08000000` in separate operations. The existing
[`MPSetup()` view](../../include/game/GameSettingsViews.h) addresses the same
block inside `SCoreGameSettings`. This establishes
the relative word address `0x32074`. Its individual bit meanings and the
historical type name remain open.

All 13 functions and their emitted constants were checked against the pinned
image. Isolated PowerPC tests compare input handling, callback order, settings
updates, animation keys, package dispatch, image drawing and movie control
flow with external services stubbed. They do not test the full game or hardware.
