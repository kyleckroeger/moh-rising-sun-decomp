# Movie playback and subtitles

AI-assisted reconstruction from GR8E69 symbols, calls and data references. All
four entries below compile and link byte-for-byte with their respective game
and RCMP library profiles. Member names are inferred from access patterns.

| Address | Entry | Observations |
| --- | --- | --- |
| `0x801a1808` | `CMoviePlayer::SetupSubtitle()` | Requires the text, font and index files in that order. Loads the index through the RCMP heap and uses the language column to initialize the locale. |
| `0x801a19d8` | `CMoviePlayer::GetSubtitle()` | No array returns null. Video mode 1 multiplies the stored time by the original single-precision factor just below 1.2 before unsigned truncation. |
| `0x801a1a68` | `CMoviePlayer::Play` | Creates a private viewport, centers the video using the smaller scale, handles video mode 1 and calls the poll callback once per iteration. |
| `0x801b3900` | `RCMP::VD_SUBTITLE::Draw` | Handles shaped backgrounds, optional text wrapping, wide or narrow text, justification and font restoration. |

The [player view](../../include/game/MoviePlayer.h) is shared with the existing
heap and tail fragments. The subtitle and video allocations pass the same
empty debug name at `0x802b616c`. Each fragment emits this literal natively
and the movie loop declares the original pool owner. The display's shape
path expects a valid hotspot chunk. Two points define the text box relative
to the signed shape origin. The four-vertex strip uses the leading components
of the original `Coord` helper's return value.

The game reports success after file existence checks even when an individual
load fails. It frees the temporary index only on the path with both text and
index data. A false callback ends playback after servicing the current
iteration. On exit the frame nesting is restored. The font restoration writes
the saved horizontal scale to both axes, including when the old scales differed.

[Isolated PowerPC tests](../../tests/test_movie_shell.py) cover missing files,
heap and language calls, subtitle time conversion, skip handling, view nesting,
font restoration and text coordinates. External services are stubbed. Video
decoding, real fonts and rendering still require in-game checks.
