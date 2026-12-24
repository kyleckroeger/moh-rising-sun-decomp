# Library follow-up: memory card, sound and EA partials

This batch turns 77 registered partials into linked source: 38,652 original code
bytes, from 2,065,636 to 2,104,288 (84.440649%). The functions were already
reconstructed and measured by earlier batches. The work here was finding source
forms that the recorded compiler profiles turn into the original instructions.
No compiler flags changed.

| Area | Units |
| --- | --- |
| Realmc card tasks, TRC state machines and driver | `gc_task_*`, `gc_trc_updates`, `gc_driver_*`, `gc_interface_*`, `mc_*` |
| Realmc interface, locale and messages | `interface_lifecycle`, `block_calculator_destructor`, `locale_string`, `message_options`, `device_constructors`, `mcdevice_init` |
| Sound scheduler, vehicle, vocal and dialogue events | `schedule_*`, `moh_*`, `soundman_entries`, `audio_azimuth_distance`, `sound_stream_fade` |
| Mixer busses and EA sound driver | `mix_*`, `sound_dma_post`, `sound_salloc_free`, `sound_snddrv_init`, `sound_spktplay_start` |
| Pathfinder music player, EA runtime, animation pools | `sound_path_*`, `ea_filesys_options_startup`, `real_exit_callbacks`, `eagl_anim_memory_pool_map_init` |

This batch left `mix_row`, `sound_spktplay_create` and `ipad_restore` partial.
[`mix_row`](sound-controls.md#buses-and-system-options) and
[`iPAD_restore`](card-interface-lifecycle.md) now match.

## What the instructions show

- **Constructors.** The original stores zeros to `CardID` where a declaration sits,
  then copies the whole value over them. A default constructor accounts for both.
  It also replaces hand-written clearing in `mcgc_ctor` and `mcgc_issue_start`.
- **Inline base destructors.** The derived destructors of `InterfaceImp`, `GCDriver`
  and `BlockCalculatorImp` store the base table directly. The standalone bodies of
  the three base classes lie together at `0x80295218` to `0x80295728`, away from
  their own files. Small headers with `#pragma interface` keep other units from emitting them.
- **List operations.** The sound lists use the shared `push_back` and `erase` with
  placement construction. The separate copy and erase helpers are no longer needed.
- **Compare trees.** The order of case tests reveals cases that share the default
  result or do nothing, and switches on an enumeration without negative values.
- **Volatile fields.** `tick`, the driver's `start`, `playing` and `idle`, and the
  packet player's `primary` are reread or written in source order, as the DMA
  interrupt sharing them requires.
- **C, not C++.** The three `PATH` units match only as C, which keeps a four-byte
  record in one register. None of the library's symbols is mangled.
- **Literal order.** The TRC format strings appear in the original pool in the order
  `s`, `ss`, `sss`, `ssss`, `ssdd`, `ssddsdd`. The message helpers follow it.

## Inferred

Helper, state and record names that are not in the symbol table are descriptive:
`CardInfo`, `Reset`, `Send`, `Prompt`, `Ask*`, `FindState_*`, `TrcState` values,
`GetSystemOptions`, `SetSystemOptions`, `SetGate`, `SetType` and `RemoveVehicle`.
`OpenFileDescriptor` as the base of the file descriptors follows from the order of
the constructor's stores. `Locale::GetString` copies the `__builtin_saveregs` record
through a local macro in place of the `va_start` macro, as other units already do.
The header splits are project choices, not original file boundaries.

## Checks

Every promoted unit passed the exact byte, data, symbol and dependency checks, and
the complete rebuilt image is identical. The isolated PowerPC tests now find a unit
in the verified build once it is accepted, so the existing behavior cases for these
functions still run. No gameplay or hardware test was performed.

`cosf`, `sinf` and `tanf` match separately, with `-mstrict-align` added to the
whole [libm profile](../Newlib.md#working-build-profile).

Claude assisted with the source forms, integration and documentation.
