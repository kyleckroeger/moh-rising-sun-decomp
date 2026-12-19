# Medal of Honor: Rising Sun

[![Verified progress snapshot](https://github.com/lifewillbeokay/moh-rising-sun/actions/workflows/progress.yml/badge.svg)](https://github.com/lifewillbeokay/moh-rising-sun/actions/workflows/progress.yml)

A matching decompilation of *Medal of Honor: Rising Sun* for Nintendo GameCube.
We're reconstructing the game in C and C++, starting with `MOH3RDVD.ELF` from
the US release (`GR8E69`, Disc 1, revision 0).

**[Explore progress on decomp.dev](https://decomp.dev/lifewillbeokay/moh-rising-sun)** · [Documentation](docs/README.md) · [Contributing](CONTRIBUTING.md)

## Progress

The percentages are based on executable bytes in `MOH3RDVD.ELF`. The report
tracks reconstructed game code and restored libraries separately.

- **Matched** includes whole functions that compile to the original bytes, even
  if they haven't been linked yet.
- **Fully linked** includes only matches integrated into the verified build.
- **Similarity** scores how closely the instructions match, weighted by the
  original function size. It includes partial matches.

The build produces an analysis image that keeps the original bytes for unfinished
functions. We [verify it locally](docs/Progress.md#verification-boundary) byte
for byte against a reference derived from the ELF. Gameplay remains untested.
GitHub Actions checks the [snapshot](progress/GR8E69.snapshot.json) and
publishes the report.

## Contributing

AI-assisted and pseudonymous contributions are welcome. You can help with
documentation, research, and tooling without a disc image.

To work on game code, [choose a function](docs/README.md#find-a-function-to-work-on)
and [open an issue](https://github.com/lifewillbeokay/moh-rising-sun/issues/new)
to coordinate. We accept [measured partial matches](docs/Progress.md#partial-source-workflow).
Include your evidence, checks, open questions, and any AI assistance in the pull request.

For an example, see how [kyleckroeger's PS2 research](docs/research/README.md)
helped us reconstruct the [GameCube script interpreter](docs/Script.md).

Keep disc images, game assets, binaries, and full debug dumps out of commits,
issues, and pull requests.

## Local setup

Use Python 3.9+ on macOS (Apple silicon with Rosetta) or Linux (x86-64, including
WSL2). Run these commands from the repository root with the path to your own
uncompressed Disc 1 image. The importer leaves it untouched and verifies the four
[expected executables](config/GR8E69/target.json).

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
