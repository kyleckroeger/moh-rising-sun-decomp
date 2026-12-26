# Package and virtual keyboard sound events

The two methods were reconstructed with AI assistance from GR8E69 using
the handler interfaces from [PR 64](https://github.com/lifewillbeokay/moh-rising-sun/pull/64)
and [PR 65](https://github.com/lifewillbeokay/moh-rising-sun/pull/65).
They call [ShellManager::PlayShellSound](../../src/frontend/shell_play_sound.cpp)
with numeric sound IDs. A request can still be ignored in that callee.

| Handler | Text address | Bytes | String pool | Cached hashes |
| --- | --- | ---: | --- | ---: |
| [PackageHandler](../../src/frontend/handler_package_sound.cpp) | `0x801870ac` | 1,520 | `0x802b07ac` | 21 |
| [HandlerVirtualKeyboard](../../src/frontend/handlerVirtualKeyboard.cpp) | `0x80196b30` | 1,388 | `0x802b4544` | 19 |

The original files have independent cache words and four-byte guards. Each
declaration label names an existing private symbol in the corresponding file,
checked by the unit manifest. The guards are initialized on first use. The
original storage remains external. Both complete string pools match.

Both handlers send sound 10 for `DrumMvmt` and `Button_Highlight`. The
package handler also sends 9 for `Pad_Back` and 11 for `DrumSelect`,
`Button_Pressed` and `Button_Accept`. The keyboard omits the `Pad_Back`
and `Button_Pressed` hashes, and explicitly consumes `DrumSelect` and
`Button_Accept` without playing a sound. Its local symbol named
`sButtonPressed` actually caches `Button_Accept`.

[Isolated tests](../../tests/test_handler_sounds.py) exercise both methods on
the original and source-built PowerPC code. They verify the initial hash order,
cache reuse, every event routing decision, unknown input and the return value.
They stub the hash and sound callbacks and do not verify in-game audio.
