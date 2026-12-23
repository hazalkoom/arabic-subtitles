# Contributing

Applies to humans and AI agents alike. Agents also follow `AGENTS.md`.

## First contribution

Read the [roadmap](index.md) and [build instructions](../README.md#build-and-test). For a bug, include a minimal reproduction and the expected result. For a feature, explain the user need, an example and a measurable success condition. Use the device form for hardware findings. Use [private reporting](../SECURITY.md) for security issues.

Fork the project if you do not have write access. Clone your fork (`origin`) and add the canonical repository as `upstream`:

```bash
git remote add upstream https://github.com/hazalkoom/arabic-subtitles.git
git fetch upstream
git switch -c fix/example upstream/main
```

Before submitting, rebase on current `upstream/main`, resolve conflicts, repeat the checks and push your branch to your fork. Open a PR targeting the canonical `main`. Never rewrite a shared branch. Use `--force-with-lease` only for your own rebased topic branch.

## Branches

| Branch | Purpose | Lifetime |
| --- | --- | --- |
| `main` | Integration branch. Pull requests only, green `ci-gate`, linear history, rebase merges | permanent |
| `feat/<topic>`, `fix/<topic>`, `refactor/<topic>`, `docs/<topic>`, `test/<topic>`, `ci/<topic>`, `chore/<topic>` | One piece of work | up to 3 days, deleted on merge |
| `release/<x.y>` | Created **only** when a released version needs a back-ported fix while `main` has moved on | until that line is retired |

That is the whole model: **one permanent branch**, short-lived topic branches, and release branches only on demand. There is no `develop` branch. Long-lived branches rot; if work needs more than three days, split it, and hide unfinished behaviour behind a setting that defaults to off.

## Commits

- Conventional Commits: `type(scope): imperative subject`. Types: `feat fix perf refactor test docs build ci chore revert`. Lower-case subject, no period, 72 characters or fewer.
- The body explains **why**, not what. Mention the issue (`Refs #12`).
- Commit each passing step. Keep retained commits focused, remove temporary fixups and use a Conventional Commit title for the PR.
- Use **Rebase and merge**. GitHub assigns new commit IDs while preserving the individual steps ([ADR 0010](adr/0010-trunk-based-rebase.md)).
- Breaking change: add `!` and a `BREAKING CHANGE:` paragraph in the body.

### Examples

```text
feat(core): pack speech into 28 second windows
fix(planner): use q4_0 on cpus without avx2
refactor(log): split json escaping out of write
docs(adr): record the worker-process decision
ci(workflows): pin actions by commit sha
```

## Tags and versions

- Semantic versioning: `vMAJOR.MINOR.PATCH`. Before 1.0, a MINOR bump may break things; say so in the notes.
- Release candidates: `v0.2.0-rc.1`. The draft workflow marks release candidates as prereleases.
- Sign release tags on `main` after the release PR merges and its main push CI passes. The ruleset prevents moving or deleting release tags. Verify signatures separately; the workflow checks the tag name and commit history. A mistake means a new patch version.
- Milestone markers (`m0-done`, `m1-done`) are lightweight tags on `main` for the project history; they do not trigger releases.

## Pull requests

1. Branch from up-to-date `main`. Run `bash tools/check.sh` before you push.
2. Open the PR with the template filled in. Title is a Conventional Commit.
3. **Size:** 400 changed lines or fewer, one concern. Generated files and lockfiles do not count. Bigger work is a stack of PRs.
4. **CI must be green** (`ci-gate`). Never loosen a check to get there.
5. **Tests and docs ship with the code.** A reviewer may refuse a PR for either missing.
6. Resolve every review thread before merging; the ruleset enforces it.
7. Rebase and merge. GitHub cleans up merged branches in this repository.

## Reviews

**Who reviews.** The maintainer reviews the final diff after CI. `.github/CODEOWNERS` routes eligible contributions. Anyone can offer feedback. Record independent review findings in the PR and verify fixes. Automated reviews are advisory. While the maintainer works alone, zero formal approvals are required. When a second trusted reviewer can cover maintainer PRs, raise the required approvals to one in the ruleset and apply it.

**What a reviewer checks, in order:**

1. **Tests first.** Do the tests describe the behaviour? Would they fail without the change?
2. **Evidence.** Is there real command output in the PR description?
3. **Boundaries.** Does `core` stay pure? Is the C interface unchanged or versioned?
4. **Size and names.** Are functions short and named for what they do? Do comments explain why?
5. **Failure paths.** What happens on bad input, no memory, a crashed worker?
6. **Security and logging.** Untrusted input validated? Nothing private logged?
7. **Docs and licences.** Docs updated? New dependency has an ADR and a `THIRD_PARTY.md` row?

**Reviewing AI-written code.** Treat it as plausible but unverified. Run it. Read the tests before the code. Look for invented API names, silently weakened tests, and comments that describe what the code was meant to do rather than what it does.

**Turnaround.** Aim to review within one working day. Aim to keep active work under three days; time spent waiting for review does not count.

## Issues and triage

Labels: `bug`, `enhancement`, `question`, `good first issue`, `device-report` (weak-hardware findings are valuable). Use synthetic examples and redact names, paths, transcripts and identifiers from diagnostics.

## Local setup

See `README.md`. Install the hooks once: `pip install pre-commit && pre-commit install --install-hooks && pre-commit install --hook-type commit-msg`.
