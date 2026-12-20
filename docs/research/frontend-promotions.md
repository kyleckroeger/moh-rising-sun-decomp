# Frontend and movie source matches

These GR8E69 functions use their previous comparison profiles. The original
measurements in the linked research notes describe the earlier builds. The
current source units replace those comparisons in the reconstruction.

| Source unit | Functions | Code bytes | Matching detail |
| --- | ---: | ---: | --- |
| [keyboardpopup_ui](save-popups.md) | 1 | 2,132 | The localization key buffer is reused for the text conversion after the initial format call. |
| [fepackage_update_object](feng-lifecycle.md) | 1 | 1,144 | Handle positive track lengths first in both looping modes. The group case precedes the two list box cases. |
| [shell_render_simple_image](../Frontend.md#shell-resources-and-drawing) | 1 | 824 | Keeping a reference to the local sprite reproduces the argument setup before `DrawQuadNoTex`. |
| [mainloop_intro_play](../GameLoop.md#movie-comparisons) | 1 | 596 | Both legal movie cases enable playback during loading before clearing the skip flag. |
| [handler_coop_level_start](frontend-screens.md) | 1 | 476 | The settings word is addressed through the multiplayer block. |
| [fekeytrack_lookup](feng-animation-lists.md) | 3 | 460 | Walk until there is no successor or the current key reaches the requested time. Insert after existing equal-time keys. |
| [fetypenode_fields](feng-packages.md) | 4 | 408 | The existing `FEMinList::AddTail` helper preserves the list-relative tail load. |
| [shell_start_mp](frontend-screens.md) | 1 | 124 | Uses the same multiplayer block as the co-op handler. |

The two multiplayer paths load the profile pointer, add `0x3201c`, and
modify the word at offset `0x58`. They clear `0x40000000` and set
`0x08000000` in separate operations. The scoped
[view](../../include/game/MultiplayerSettingsView.h) follows the existing
`SCoreGameSettings` fields and keeps the four player slots. This establishes
the relative word address `0x32074`. Its individual bit meanings and the
historical type name remain open.

All 13 functions and their emitted constants were checked against the pinned
image. Isolated PowerPC tests compare input handling, callback order, settings
updates, animation keys, package dispatch, image drawing and movie control
flow with external services stubbed. They do not test the full game or hardware.
