# Medal of Honor: Rising Sun

<p align="center">
  <a href="docs/Build.md#check-the-input"><img alt="Nintendo GameCube · GR8E69" src="https://img.shields.io/badge/GameCube-GR8E69-0A84FF"></a>
  <a href="docs/initial-audit.md#disc-comparison"><img alt="Both discs of the US release, revision 0" src="https://img.shields.io/badge/US%20rev.%200-both%20discs-5E5CE6"></a>
  <a href="https://decomp.dev/lifewillbeokay/moh-rising-sun"><img alt="Decompiled code on decomp.dev" src="https://decomp.dev/lifewillbeokay/moh-rising-sun/GR8E69.svg?mode=shield&amp;label=decompiled&amp;measure=matched_code_percent&amp;color=FF9F0A"></a>
  <a href="docs/Progress.md#counting-rules"><img alt="Fully linked code on decomp.dev" src="https://decomp.dev/lifewillbeokay/moh-rising-sun/GR8E69.svg?mode=shield&amp;label=fully%20linked&amp;measure=complete_code_percent&amp;color=FFD60A"></a>
  <a href="docs/Licensing.md"><img alt="Game assets not included" src="https://img.shields.io/badge/game%20assets-not%20included-FF453A"></a>
</p>

**A matching decompilation of the US GameCube release of Medal of Honor: Rising Sun.**
> **About this copy.** This is an independent continuation of
> [lifewillbeokay/moh-rising-sun](https://github.com/lifewillbeokay/moh-rising-sun),
> where the decompilation was completed. All credit for that belongs to its
> maintainer and contributors. Here the finished source is reorganized for a native
> port: [split files are merged back into whole ones](docs/WholeFiles.md) under their original names, and the
> game's types have shared definitions. It still rebuilds the identical executable. The copy starts at
> the tag `fork-point-2026-12-26`. Progress badges and reports below are the original project's.

Both discs share [the same executable](docs/initial-audit.md#disc-comparison),
`MOH3RDVD.ELF`. We’ve reconstructed its code in C, C++ and PowerPC assembly.

[Local setup](#local-setup) · [OpenDecomp](https://opendecomp.com/lifewillbeokay/moh-rising-sun) · [Documentation](docs/README.md) · [Contributing](#contributing)

## Local setup

You’ll need **Python 3.9+** on macOS (Apple silicon with Rosetta) or Linux
(x86-64, including WSL2) and your own **US GameCube Disc 1** image
(`GR8E69`, revision 0). Use an [uncompressed NKit v01 image](docs/Build.md#check-the-input).

Clone the repository and replace the example path with your Disc 1 image.

```sh
git clone https://github.com/kyleckroeger/moh-rising-sun-decomp.git
cd moh-rising-sun-decomp
python3 tools/import_disc.py "/path/to/Medal of Honor - Rising Sun (USA) (Disc 1).nkit.iso"
python3 tools/baseline.py
python3 tools/reconstruct.py
python3 tools/comparisons.py
python3 -m unittest discover -s tests -v
```

The importer leaves your image untouched and verifies the four
[expected executables](config/GR8E69/target.json). The scripts download and
verify the build tools automatically. Look for **Complete image identical**
after reconstruction. The [build guide](docs/Build.md) covers output files,
optional tests and verification.

## Progress

**All 9,849 identified functions match and link.** We also verified the
instructions outside those functions, including the [skin matrix](docs/Progress.md#skin-matrix-assembly)
and [SN runtime](docs/Progress.md#sn-runtime-assembly) routines. The
[OpenDecomp report](https://opendecomp.com/lifewillbeokay/moh-rising-sun) tracks
reconstructed game code and restored libraries separately.

| Measure | What it counts |
| --- | --- |
| **Decompiled** | Instructions that match byte for byte, including exact matches awaiting integration. |
| **Fully linked** | Matching instructions included in the verified executable. |
| **Similarity** | Instruction matches weighted by original size, including partial matches. |

[![Verified progress snapshot](https://github.com/lifewillbeokay/moh-rising-sun/actions/workflows/progress.yml/badge.svg)](https://github.com/lifewillbeokay/moh-rising-sun/actions/workflows/progress.yml)

We [verify the rebuilt image locally](docs/Progress.md#verification-boundary)
byte for byte against a reference derived from the original ELF. GitHub
Actions checks the [snapshot](progress/GR8E69.snapshot.json) and publishes
the same report to [decomp.dev](https://decomp.dev/lifewillbeokay/moh-rising-sun)
and [decmp.dev](https://decmp.dev/lifewillbeokay/moh-rising-sun) on `main`.
Gameplay and disc swapping remain untested.

## Frequently asked questions

**Why do I still need Disc 1 if the code is 100% matched?**

Code progress measures instructions. The build still reads some
[initialized data](docs/InitializedData.md) from the original ELF and
uses it as the verification reference. It also verifies [56 bytes of
embedded data and alignment](docs/Progress.md#executable-section-accounting)
separately. Disc-specific levels and game assets are outside the code totals.

**Can I check progress without a disc?**

Yes. Run `python3 tools/progress_report.py` from the repository root to
validate the committed snapshot and generate `build/progress/report.json`.

**How do I build the Mac version?**

[Rising Sun Enhanced](https://github.com/lifewillbeokay/moh-rising-sun-mac-enhanced#readme)
is a separate project for Apple silicon Macs. Its build guide explains
how to create the app from your own GameCube discs.

## Contributing

**AI-assisted and pseudonymous contributions are welcome.** Read the
[contribution guide](CONTRIBUTING.md) and [open an issue](https://github.com/lifewillbeokay/moh-rising-sun/issues/new)
to coordinate. You can help with documentation, research and tooling
without a disc image.

[Choose a function](docs/README.md#find-a-function-to-work-on) to improve
names and types, document data dependencies or add behavior tests.
For example, [kyleckroeger’s PS2 research](docs/research/README.md) helped
us reconstruct the [GameCube script interpreter](docs/Script.md).

Preserve existing matches and the complete image check. Include your
evidence, checks, open questions and any AI assistance in the pull request.
Keep disc images, game assets, binaries and full debug dumps out of commits,
issues and pull requests.

## License

Original contributions use [CC0 1.0 Universal](LICENSE) to the extent contributors
hold the relevant rights. Third-party code and adaptations retain their existing
terms. The dedication grants no rights to the game or its assets.
See [licensing and third-party notices](docs/Licensing.md).
