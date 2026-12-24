# Medal of Honor: Rising Sun

[![Verified progress snapshot](https://github.com/lifewillbeokay/moh-rising-sun/actions/workflows/progress.yml/badge.svg)](https://github.com/lifewillbeokay/moh-rising-sun/actions/workflows/progress.yml)

A matching decompilation of *Medal of Honor: Rising Sun* for Nintendo GameCube.
We're reconstructing `MOH3RDVD.ELF` in C, C++ and PowerPC assembly.
The decompilation covers **both discs** of the US release (`GR8E69`,
revision 0) because they share
[the same main executable](docs/initial-audit.md#disc-comparison).

**[Explore progress on decomp.dev](https://decomp.dev/lifewillbeokay/moh-rising-sun)** · [Documentation](docs/README.md) · [Contributing](CONTRIBUTING.md)

## Progress

**The shared executable's code is 100% matched and linked.** All 9,849
identified functions and the reviewed instruction ranges without function
sizes match byte for byte. The build also reproduces the [56 bytes of
embedded data and linker alignment](docs/Progress.md#executable-section-accounting)
in `.init` and `.text`. These bytes are verified separately from code progress.

The report counts the shared executable once and tracks reconstructed game
code and restored libraries separately. Disc-specific levels and assets
fall outside these percentages.

- **Matched** includes byte-exact functions, even if they haven't been linked
  yet, and verified instructions in the [skin matrix](docs/Progress.md#skin-matrix-assembly)
  and [SN runtime](docs/Progress.md#sn-runtime-assembly) assembly sections.
- **Fully linked** includes only matches integrated into the verified build.
- **Similarity** scores how closely the instructions match, weighted by the
  original function size. It includes partial matches.

Work continues on [initialized data](docs/InitializedData.md), including
audio tables and runtime records. A clean build still reads some data
from the original ELF and uses it as the verification reference. We
[verify it locally](docs/Progress.md#verification-boundary) byte for byte
against a reference derived from the ELF. Gameplay and disc swapping remain
untested. GitHub Actions checks the [snapshot](progress/GR8E69.snapshot.json)
and publishes the report.

## Contributing

AI-assisted and pseudonymous contributions are welcome. You can help with
documentation, research, and tooling without a disc image.

You can also [choose a function](docs/README.md#find-a-function-to-work-on)
to improve names and types, document its data dependencies or add behavior
tests. [Open an issue](https://github.com/lifewillbeokay/moh-rising-sun/issues/new)
to coordinate. Preserve the existing matches and the complete image check.
Include your evidence, checks, open questions, and any AI assistance in the pull request.

For an example, see how [kyleckroeger's PS2 research](docs/research/README.md)
helped us reconstruct the [GameCube script interpreter](docs/Script.md).

Keep disc images, game assets, binaries, and full debug dumps out of commits,
issues, and pull requests.

## Local setup

Use Python 3.9+ on macOS (Apple silicon with Rosetta) or Linux (x86-64, including
WSL2). **Only Disc 1 is needed for the build.** The importer checks the disc
number and verifies the four [expected executables](config/GR8E69/target.json).
Run these commands from the repository root with your own uncompressed Disc 1
image. The importer leaves it untouched.

```sh
python3 tools/import_disc.py "/path/to/Medal of Honor - Rising Sun (USA) (Disc 1).nkit.iso"
python3 tools/baseline.py
python3 tools/reconstruct.py
python3 tools/comparisons.py
python3 -m unittest discover -s tests -v
```

The scripts download and verify the build tools automatically. See the
[build guide](docs/Build.md) for expected results, optional tests, and output files.

## License

Original contributions use [CC0 1.0 Universal](LICENSE) to the extent contributors
hold the relevant rights. Third-party code and adaptations retain their existing
terms. The dedication grants no rights to the game or its assets.
See [licensing and third-party notices](docs/Licensing.md).
