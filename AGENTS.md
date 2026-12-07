# Shift Engine — Repository Agent & Contributor Rules

All contributors and AI agents working in `shift-engine` MUST follow these rules.

## 1. Hard C++20 Code Quality Ceilings

Enforced mechanically by `tools/check-code-quality.py` (in-turn hook, pre-commit, pre-push, and CI):

- **Implementation files (`.cpp`, `.mm`)**: `<= 750 LOC` (`<= 800 LOC` in `tests/`); soft warning at `600 LOC`.
- **Header files (`.h`, `.hpp`, `.inl`)**: `<= 400 LOC` (exempts `generated_files` carrying `// Auto-generated`).
- **Functions & methods**: `<= 120 LOC` from signature start to closing `}`.
- **Capture-all lambdas (`[&]` / `[=]`)**: `<= 30 LOC`; extract larger closures into named structs/methods.
- **Control-flow nesting depth**: `<= 5` nested `if`/`for`/`while`/`switch`/`try`/`catch` blocks; use early returns.
- **Header includes & layering**: `<= 15` `#include`s per header; no `../` relative includes; no `<SDL3/*>`, `<vulkan/*>`, `<volk.h>`, `<d3d12.h>`, or `<windows.h>` in `libs/*/include/**` (except `libs/rhi`).
- **Header guards**: `#pragma once` required on all headers (except C99 ABI headers in `c_abi_headers`).
- **Memory, errors & tags**: `0` new raw `new`/`delete` (use RAII/`std::unique_ptr`; placement `new (...)` is allowed), `0` uncommented empty `catch (...) {}`, and `0` bare `TODO`/`FIXME`/`HACK`/`XXX` (require `TODO(ISSUE-ID): explanation`).

## 2. Monolith Zero-Growth Rule & Baseline Anti-Tamper

- Existing oversized files are frozen at their exact current ceilings in `config/code-quality-baseline.json` with **+0 lines tolerance**.
- **Never add +1 line** to any baselined monolith (`sfx_engine.cpp`, `launcher_core.cpp`, `drive_*.cpp`, etc.). Extract new features into a focused `<750 LOC` translation unit under `apps/carview/{render,audio,fmv,ui,screens,runtime,titles}/` and register it in `CMakeLists.txt` (`Q015` enforces title-agnostic shared engine subdirs; `Q017` blocks new flat files in `apps/carview/`).
- Put title-specific gameplay/UI logic under `games/<title>/`, not `apps/carview/`.
- **Never edit `config/code-quality-baseline.json` upward** or add files to it — `--verify-baseline` rejects any increase. When a refactor shrinks a baselined file, run `python tools/check-code-quality.py --tighten` and commit the tightened baseline.

## 3. Shared Tier-0 Utilities (`libs/core`)

- Do not write file-local clones of ASCII string or file-reading helpers (`Q013` blocks new duplicates).
- Reuse `shift/core/string_utils.h` (`lower_ascii`, `upper_ascii`, `trim_ascii`, `iequals_ascii`, `istarts_with_ascii`, `iends_with_ascii`, `icontains_ascii`, `json_escape`, `strip_xml_comments`) and `shift/core/io_utils.h` (`read_binary_file`, `read_text_file`).

## 4. Formatting, Hooks & Static Analysis

- Activate local hooks once per clone: `python tools/install-hooks.py`.
- Match `.clang-format` (Google C++20, 120 columns, 2-space indent, left-aligned pointers) on all new files and modified lines:
  ```sh
  python tools/check-code-quality.py --ci
  python tools/check-clang-format.py --staged
  python tools/run-clang-tidy-diff.py --build-dir build --base HEAD~1
  ```

## 5. Clean-Room Provenance & SPVA Parity Workflow

- Engine code under `libs/`, `apps/`, `games/`, and `tests/` must be independently written — never paste decompiler output, guest symbols (`sub_82...`), or retail assets (`python tools/check-provenance.py`).
- For retail parity work across FH1, FH2, FM3, and FM4, follow the **SPVA** loop (**S**pec -> **P**lan -> **V**erify -> **A**udit): ground changes in documented format/behavior specs, verify with synthetic `ctest --test-dir build -LE corpus --output-on-failure` and parity checks under `tools/parity/` and `parity/`, and preserve multi-title compatibility.

## 6. Commit Messages

Use Conventional Commits: `<type>(optional-scope): <imperative lowercase summary <= 72 chars>` (`feat`, `fix`, `perf`, `refactor`, `test`, `docs`, `build`, `ci`, `chore`; no trailing period). Include a `Tests: <commands/result>` line in the body when validation ran. Never include `Co-Authored-By`, "Generated with", or any AI assistant attribution in commits, PRs, or release notes.
