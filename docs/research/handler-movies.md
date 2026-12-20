# Package movie and query events

These methods were reconstructed with AI assistance from GR8E69.
The handler and shell interfaces come from the frontend work in
[PR 64](https://github.com/lifewillbeokay/moh-rising-sun/pull/64) and
[PR 65](https://github.com/lifewillbeokay/moh-rising-sun/pull/65).

| Method | Text address | Code bytes |
| --- | --- | ---: |
| [PackageHandler::HandleMovieEvent](../../src/frontend/handler_movie_event.cpp) | `0x80187e44` | 1,656 |
| [PackageHandler::HandleFEngQueries](../../src/frontend/handler_queries.cpp) | `0x80188698` | 404 |
| [QuickMemcardScan::Execute](../../src/frontend/handler_query_scan.cpp) | `0x80188c7c` | 16 |
| [QuickMemcardScan destructor](../../src/frontend/handler_query_scan_dtor.cpp) | `0x8028de00` | 52 |

The movie handler dispatches four categories for each of ten levels.
It checks letter, veteran, animation and historical events in that order
and passes movie types 3, 1, 2 and 0. The first two levels share one
conditional chain. Levels 3 through 10 each begin another chain. Preserving
these groups keeps the order of the hash calls after a match. The final
chain consumes the demo event silently and sends the credits event to the
path overload with `g_Shell.movies.credits` at `+0x3b08`.

The query handler answers the online, special feature and console queries
with fixed messages. The profiles query resets the word at `g_Shell+0x20`,
then scans all devices using `-1`. The [scan task](../../include/game/QuickMemcardScan.h)
sets that word to 1 when a file is reported. The inferred field name
`profilesFound` describes this callback. The compiler emits the implicit
destructor and complete 32-byte table at `0x802eb128`. The destructor
restores the base task table and honors the delete bit.

[Isolated PowerPC tests](../../tests/test_handler_movies.py) compare the
hash order and movie arguments, both profile scan results, all fixed
responses, ignored events, the scan callback and all four low-bit destructor
flag combinations. Playback, storage and queue services are stubbed.
