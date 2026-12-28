### [BitSerializer](../../README.md) / Workflow

### Commit message convention

Use the format: `[Component] Short description (#issue)`

Use imperative mood ("Add feature", not "Added feature"). If the commit relates to a GitHub issue, add the issue number in parentheses at the end. Omit if there's no related issue.

Write the subject in plain English: one statement per sentence, a concrete verb with a direct object (`Skip`, `Report`, `Reject`) instead of idioms (`take into account`, `deal with`). Keep new commit, PR and review text in ASCII: no em dashes, curly quotes or arrows.

Components:
- `[Core]` — Core serialization framework
- `[Json]` — Built-in JSON archive
- `[CSV]` — CSV archive
- `[MsgPack]` — MsgPack archive
- `[RapidJson]` — RapidJSON-based archive
- `[Convert]` — String conversion submodule
- `[Tests]` — Tests
- `[CI]` — CI/CD pipeline
- `[Docs]` — Documentation

The list covers the main areas. For a change outside them, use a short obvious tag of your own, for example `[Bazel]` or `[Packaging]`, and keep the same tag for the commits that touch the same area.

Examples:
```
[Json] Add support for reading surrogate pairs
[CSV] Optimize deserialization performance (+22% reading from memory)
[Convert] Improve float-to-string precision
[RapidJson, PugiXml, RapidYaml] Fix loading optional object and array from `Null` (e.g. "myValue": null) (#11)
```

Keep the subject to a **single line with only the main point** — don't enumerate minor details (refactors, renames, doc tweaks, …) that happen to be part of the same change.

### Working-branch commits

On a feature branch, commit only meaningful changes. When a commit still needs fixes or refinements (review feedback, CI failures, static-analysis errors, etc.), fold them into that commit with `git commit --amend` (or `git rebase -i` to squash a follow-up) — do **not** create separate "fix" commits. This keeps history clean; the PR ends up with one commit per logical change. Only make a new commit for a genuinely new piece of work. If the branch is already pushed, force-push after amending (`git push --force-with-lease`) — but only push when the user explicitly asks.

### Pull Request workflow

- **Rebase on latest `master`** before opening a PR. If new commits appear on `master` while your PR is open, rebase again.
- Keep PR history clean — squash or amend commits locally before pushing when it makes sense.
- The project prefers a **linear history** (no merge commits). PRs are merged via rebase.
- Review comments focus on the change, not on the author's English. Do not reject a contribution for imperfect English; suggest a wording instead.
- If AI-assisted tools were used (code generation, refactoring, analysis), please include a note `AI-assisted, manually verified & adapted` in the PR description indicating that the output was reviewed and adjusted by a human.

### Release notes and History.md

The release entry in `History.md` is written before tagging and becomes the source for the GitHub release description.

- Keep one logical change per bullet and do not repeat the same change in several sections; there is no `Highlights` section, and a short summary belongs in the GitHub release text instead.
- Keep a bullet at or below 150 characters of rendered text for entries from 0.90 onward. Count the rendered text, not the raw Markdown: a link counts by its label.
- Do not rewrite historical entries only to meet the limit.
- Use the section layout `New features`, `Changes`, `Breaking changes`, `Deprecations`, `Bug fixes`, `Build and packaging`.
- Order bullets within each section by significance, with the most important change first instead of appending new entries at the end.
- Keep heading levels consistent: release headings at the same level, sections one level below the release they belong to.
- Describe library changes only. Package-manager PR states and internal process notes do not belong in the history file.

### CI Pipeline

The project uses Azure DevOps for CI. The pipeline runs automatically on all pushes and PRs.

#### What CI checks

1. **Preflight** — Valgrind memory checks and the GCC Debug build that publishes test results and code coverage (runs first)
2. **Build and test** — the build-and-test matrix across Windows, Linux, macOS, ARM and Bazel
3. **Quality** — clang-tidy for the pushed changes and their affected translation units; the full analysis runs on the nightly schedule, release tags and manual runs (`fullStaticAnalysis`)

The CI matrix covers:
- Windows: MSVC (x86/x64, static/dynamic), Clang-cl (x64, Release and Debug)
- Linux: GCC 9, GCC 14 (C++23, C++26), Clang 11, Clang 18, Clang with libc++
- macOS: Clang 14 (C++17, C++20)
- ARM: arm32, arm64, arm64be (cross-compiled, tested with QEMU)
