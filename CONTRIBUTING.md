# Contributing to Shift Engine

Thank you for contributing. Please follow the independent-implementation and asset-hygiene rules below for every pull request.

## Independent implementation & asset-hygiene policy

Shift Engine is an independently written C++20 engine. Contributors and AI agents may inspect local discs, run recompilation oracles, and use reverse-engineering tools (including Ghidra) in the **same session** as writing engine code, provided every commit obeys these boundaries:

- **Never commit or redistribute retail game data:** no disc images, `.xex`/`.xexp`, extracted assets, textures, audio, databases, shader microcode, constant tables copied from executables, encryption/save keys, or `.shiftbake` files.
- **Never commit generated or transcribed code:** no disassembly listings, copy-pasted decompiler output, or generated recompilation translation code/macros (`ctx.r*`, `REX_LOAD_*`, `PPC_FUNC`, `__imp__sub_*`) in engine source files (`libs/`, `apps/`, `tests/`).
- **Specs & RE workbench tools live here:** multi-title format/behavior specifications (`docs/specs/`, `docs/formats/`) and offline RE workbench tools (`tools/re/`) live directly in `shift-engine` and may include technical RE notes and addresses where useful. Recomp-specific runtime hooks stay in their respective oracle repositories.
- **Keep retail captures out of git:** do not commit retail screenshots or logs (`.gitignore` excludes `*.png` and `*.log`).
- **Synthetic CI tests:** unit tests under `tests/` that run in CI (`ctest -LE corpus`) must operate strictly on synthetic bytes generated in code. Tests that inspect a local disc must be labelled `corpus`, read paths only from `SHIFT_GAME_ROOT*` / `SHIFT_STATE_ROOT`, and exit with CTest skip code `77` when those environment variables are unset.

Run the provenance check before every commit (and `tools/check-binary-content.py` on release packages):

```sh
python tools/check-provenance.py
```

## Development workflow

### Build and test

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build -LE corpus --output-on-failure
```

On Windows PowerShell:

```powershell
.\tools\build-windows.ps1
ctest --test-dir build -LE corpus --output-on-failure
```

Run tool and site checks when touching tooling, packaging, or documentation:

```sh
python tools/check-provenance.py
python tools/benchmark.py --self-test
python tools/android-apk.py --validate-only
python site/build.py
```

### Shaders

If you modify any GLSL shader under `apps/carview/shaders/`, recompile and commit the matching prebuilt SPIR-V binaries in `apps/carview/shaders/prebuilt/` so contributors and CI runners without a GLSL compiler still build cleanly:

```sh
python tools/regenerate-shaders.py [--compiler /path/to/glslc]
```

### Documentation site

When a change affects supported platforms, player-facing features, settings, build steps, modding, or measured performance numbers, update the corresponding pages in `site/pages/` and `site/features.toml` in the same pull request, then verify:

```sh
python site/build.py
```

`site/build.py` validates every internal page link and `#anchor` in `site/_build/` and fails on broken references.

## Commit messages

Use [Conventional Commits](https://www.conventionalcommits.org/):

```text
<type>(optional-scope): <imperative summary>
```

- Types: `feat`, `fix`, `perf`, `refactor`, `test`, `docs`, `build`, `ci`, `chore`.
- Lowercase, imperative summary, no trailing period, at most 72 characters.
- Keep each commit focused on one logical change.
- Explain *why* in the commit body when not obvious, wrapped at 72 characters, and include a `Tests:` line listing the validation run.
- Do not include hardcoded local user paths, private machine names, or personal credentials anywhere in code, tests, or commit messages.

## Licence

By submitting a contribution, you agree that your work is independently authored and licensed under the project's [GNU General Public License v3.0 or later](LICENSE).
